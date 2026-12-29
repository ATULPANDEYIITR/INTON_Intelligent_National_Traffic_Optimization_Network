"""Deterministic quality checks and descriptive profiles for INTON road CSV files.

The existing ``main.validate_roads_csv`` function remains the source of truth for
schema validation. This module adds review-oriented checks without changing the
C++ routing engine or treating heuristic thresholds as universal traffic rules.
"""

from __future__ import annotations

import argparse
import csv
import json
import math
import sys
from collections import defaultdict
from dataclasses import asdict, dataclass
from pathlib import Path
from typing import Any, Iterable, Optional, Union

from main import ValidationError, validate_roads_csv

NUMERIC_COLUMNS = (
    "distance_km",
    "speed_kmh",
    "capacity_vehicles_per_hour",
    "volume_vehicles_per_hour",
    "signal_delay_seconds",
    "volume_capacity_ratio",
    "estimated_travel_time_minutes",
)
IDENTIFIER_COLUMNS = ("id", "from", "to")
NUMERIC_CSV_COLUMNS = (
    "distance_km",
    "speed_kmh",
    "capacity_vehicles_per_hour",
    "volume_vehicles_per_hour",
    "signal_delay_seconds",
)
SEVERITY_ORDER = {"error": 0, "warning": 1, "info": 2}


@dataclass(frozen=True)
class Finding:
    """One aggregated data-quality finding."""

    severity: str
    code: str
    message: str
    count: int
    road_ids: tuple[str, ...] = ()

    def to_dict(self) -> dict[str, Any]:
        result = asdict(self)
        result["road_ids"] = list(self.road_ids)
        return result


@dataclass(frozen=True)
class AuditReport:
    """A stable, JSON-serializable summary of one road-network snapshot."""

    source: str
    road_count: int
    intersection_count: int
    directed_corridor_count: int
    thresholds: dict[str, float]
    profiles: dict[str, dict[str, Union[float, int]]]
    findings: tuple[Finding, ...]

    @property
    def warning_count(self) -> int:
        return sum(finding.count for finding in self.findings if finding.severity == "warning")

    @property
    def error_count(self) -> int:
        return sum(finding.count for finding in self.findings if finding.severity == "error")

    def to_dict(self) -> dict[str, Any]:
        return {
            "source": self.source,
            "road_count": self.road_count,
            "intersection_count": self.intersection_count,
            "directed_corridor_count": self.directed_corridor_count,
            "thresholds": dict(sorted(self.thresholds.items())),
            "profiles": {name: self.profiles[name] for name in sorted(self.profiles)},
            "findings": [finding.to_dict() for finding in self.findings],
            "finding_counts": {
                "errors": self.error_count,
                "warnings": self.warning_count,
                "informational_groups": sum(
                    1 for finding in self.findings if finding.severity == "info"
                ),
            },
        }


def _validate_thresholds(
    vc_warning_threshold: float,
    signal_delay_share_warning_threshold: float,
    reference_speed_kmh: float,
    reference_delay_seconds: float,
) -> None:
    positive_values = {
        "V/C warning threshold": vc_warning_threshold,
        "reference speed": reference_speed_kmh,
        "reference signal delay": reference_delay_seconds,
    }
    for name, value in positive_values.items():
        if not math.isfinite(value) or value <= 0.0:
            raise ValueError("{} must be finite and greater than zero".format(name))
    if (
        not math.isfinite(signal_delay_share_warning_threshold)
        or not 0.0 < signal_delay_share_warning_threshold <= 1.0
    ):
        raise ValueError("signal-delay share threshold must be in the interval (0, 1]")


def _linear_percentile(sorted_values: list[float], percentile: float) -> float:
    """Return a linearly interpolated percentile for an already sorted sequence."""
    if len(sorted_values) == 1:
        return sorted_values[0]
    position = (len(sorted_values) - 1) * percentile
    lower_index = math.floor(position)
    upper_index = math.ceil(position)
    fraction = position - lower_index
    lower = sorted_values[lower_index]
    upper = sorted_values[upper_index]
    return lower + (upper - lower) * fraction


def _median(sorted_values: list[float]) -> float:
    middle = len(sorted_values) // 2
    if len(sorted_values) % 2:
        return sorted_values[middle]
    return sorted_values[middle - 1] / 2.0 + sorted_values[middle] / 2.0


def _profile(values: list[float]) -> dict[str, Union[float, int]]:
    ordered = sorted(values)
    count = len(ordered)
    q1 = _linear_percentile(ordered, 0.25)
    q3 = _linear_percentile(ordered, 0.75)
    interquartile_range = q3 - q1
    lower_fence = q1 - (1.5 * interquartile_range)
    upper_fence = q3 + (1.5 * interquartile_range)
    # Dividing before summing avoids overflowing the accumulator when values
    # are individually finite and close to the maximum representable float.
    mean = math.fsum(value / count for value in ordered)
    p95_index = max(0, math.ceil(0.95 * count) - 1)
    return {
        "count": count,
        "minimum": ordered[0],
        "maximum": ordered[-1],
        "mean": mean,
        "median": _median(ordered),
        "p95_nearest_rank": ordered[p95_index],
        "iqr_outlier_count": sum(
            1 for value in ordered if value < lower_fence or value > upper_fence
        ),
    }


def _sample_ids(rows: list[dict[str, Any]], limit: int = 10) -> tuple[str, ...]:
    return tuple(str(row["id"]) for row in rows[:limit])


def _load_validated_rows(source: Path) -> list[dict[str, Any]]:
    """Load a previously schema-validated CSV, retaining raw IDs for review."""
    rows: list[dict[str, Any]] = []
    with source.open("r", encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle, strict=True)
        for raw in reader:
            row: dict[str, Any] = {
                column: raw[column].strip() for column in IDENTIFIER_COLUMNS
            }
            row["raw_identifiers"] = {
                column: raw[column] for column in IDENTIFIER_COLUMNS
            }
            row["raw_fields"] = dict(raw)
            for column in NUMERIC_CSV_COLUMNS:
                row[column] = float(raw[column])
            rows.append(row)
    return rows


def audit_roads_csv(
    path: Union[str, Path],
    *,
    vc_warning_threshold: float = 1.5,
    signal_delay_share_warning_threshold: float = 0.50,
    reference_speed_kmh: float = 130.0,
    reference_delay_seconds: float = 180.0,
) -> AuditReport:
    """Validate and profile one INTON CSV, returning review findings.

    Thresholds are configurable review heuristics. They do not define legal road
    limits, calibrated capacity, or a universal standard for signal timing.
    Existing schema errors are raised as ``ValidationError``.
    """
    _validate_thresholds(
        vc_warning_threshold,
        signal_delay_share_warning_threshold,
        reference_speed_kmh,
        reference_delay_seconds,
    )
    source = Path(path)
    validate_roads_csv(str(source))
    rows = _load_validated_rows(source)
    if not rows:
        raise ValidationError("CSV file contains no road records")

    findings: list[Finding] = []
    numeric_values: dict[str, list[float]] = {
        name: [] for name in NUMERIC_COLUMNS
    }
    intersections: set[str] = set()
    corridors: dict[tuple[str, str], list[dict[str, Any]]] = defaultdict(list)
    high_vc: list[tuple[float, dict[str, Any]]] = []
    high_delay_share: list[tuple[float, dict[str, Any]]] = []
    long_signal_delay: list[dict[str, Any]] = []
    high_speed: list[dict[str, Any]] = []
    padded_identifiers: list[dict[str, Any]] = []
    multiline_fields: list[dict[str, Any]] = []
    non_cpp_numeric_literals: list[dict[str, Any]] = []
    non_finite_travel_time: list[dict[str, Any]] = []

    for row in rows:
        intersections.update((row["from"], row["to"]))
        corridors[(row["from"], row["to"])].append(row)
        row_has_padded_identifier = False
        for column in IDENTIFIER_COLUMNS:
            raw_value = row["raw_identifiers"][column]
            row_has_padded_identifier = (
                row_has_padded_identifier or raw_value != raw_value.strip()
            )
        if row_has_padded_identifier:
            padded_identifiers.append(row)
        if any(
            "\n" in str(value) or "\r" in str(value)
            for value in row["raw_fields"].values()
        ):
            multiline_fields.append(row)
        if any("_" in row["raw_fields"][column] for column in NUMERIC_CSV_COLUMNS):
            non_cpp_numeric_literals.append(row)

        distance = row["distance_km"]
        speed = row["speed_kmh"]
        capacity = row["capacity_vehicles_per_hour"]
        volume = row["volume_vehicles_per_hour"]
        signal_delay = row["signal_delay_seconds"]
        ratio = volume / capacity
        if not math.isfinite(ratio):
            ratio = sys.float_info.max
        ratio_for_model = min(ratio, 1.0e6)
        free_flow_minutes = (distance / speed) * 60.0
        congestion_factor = 1.0 + (0.15 * (ratio_for_model ** 4))
        estimated_time = (
            free_flow_minutes * congestion_factor + (signal_delay / 60.0)
        )

        row["volume_capacity_ratio"] = ratio
        row["estimated_travel_time_minutes"] = estimated_time
        for name in (
            "distance_km",
            "speed_kmh",
            "capacity_vehicles_per_hour",
            "volume_vehicles_per_hour",
            "signal_delay_seconds",
            "volume_capacity_ratio",
        ):
            numeric_values[name].append(float(row[name]))

        if not math.isfinite(estimated_time):
            non_finite_travel_time.append(row)
        else:
            numeric_values["estimated_travel_time_minutes"].append(estimated_time)
            delay_minutes = signal_delay / 60.0
            delay_share = delay_minutes / estimated_time if estimated_time > 0 else 0.0
            if delay_share >= signal_delay_share_warning_threshold:
                high_delay_share.append((delay_share, row))

        if ratio >= vc_warning_threshold:
            high_vc.append((ratio, row))
        if signal_delay > reference_delay_seconds:
            long_signal_delay.append(row)
        if speed > reference_speed_kmh:
            high_speed.append(row)

    duplicate_groups = [
        group for group in corridors.values() if len(group) > 1
    ]
    if duplicate_groups:
        duplicate_rows = [row for group in duplicate_groups for row in group]
        findings.append(
            Finding(
                severity="info",
                code="parallel_directed_segments",
                message=(
                    "Multiple road records share a directed endpoint pair. They may "
                    "be valid parallel links, but confirm they are not duplicate imports."
                ),
                count=len(duplicate_groups),
                road_ids=_sample_ids(duplicate_rows),
            )
        )

    if padded_identifiers:
        findings.append(
            Finding(
                severity="warning",
                code="padded_identifiers",
                message=(
                    "Road or intersection identifiers contain leading/trailing "
                    "whitespace; normalize source identifiers before joining datasets."
                ),
                count=len(padded_identifiers),
                road_ids=_sample_ids(padded_identifiers),
            )
        )

    if multiline_fields:
        findings.append(
            Finding(
                severity="error",
                code="multiline_csv_fields",
                message=(
                    "A CSV field spans multiple physical lines. The current C++ loader "
                    "parses one physical line per road record and cannot safely load it."
                ),
                count=len(multiline_fields),
                road_ids=_sample_ids(multiline_fields),
            )
        )

    if non_cpp_numeric_literals:
        findings.append(
            Finding(
                severity="error",
                code="cpp_numeric_literal_mismatch",
                message=(
                    "A numeric value uses underscore separators accepted by Python "
                    "float() but not by the C++ std::stod full-field parser. Normalize "
                    "the numeric literals before using the C++ application."
                ),
                count=len(non_cpp_numeric_literals),
                road_ids=_sample_ids(non_cpp_numeric_literals),
            )
        )

    if non_finite_travel_time:
        findings.append(
            Finding(
                severity="error",
                code="non_finite_estimated_travel_time",
                message=(
                    "The supplied finite values produce a non-finite estimated travel "
                    "time; the C++ network model rejects this road record."
                ),
                count=len(non_finite_travel_time),
                road_ids=_sample_ids(non_finite_travel_time),
            )
        )

    if high_vc:
        high_vc.sort(key=lambda item: (-item[0], item[1]["id"]))
        findings.append(
            Finding(
                severity="warning",
                code="high_volume_capacity_ratio",
                message=(
                    "Road segments exceed the configured V/C review threshold of "
                    "{:.3f}; check observed volume, capacity assumptions, and units."
                ).format(vc_warning_threshold),
                count=len(high_vc),
                road_ids=tuple(item[1]["id"] for item in high_vc[:10]),
            )
        )

    if high_delay_share:
        high_delay_share.sort(key=lambda item: (-item[0], item[1]["id"]))
        findings.append(
            Finding(
                severity="warning",
                code="dominant_signal_delay_share",
                message=(
                    "Fixed signal delay contributes at least {:.0%} of estimated "
                    "segment travel time on the listed roads; review delay inputs."
                ).format(signal_delay_share_warning_threshold),
                count=len(high_delay_share),
                road_ids=tuple(item[1]["id"] for item in high_delay_share[:10]),
            )
        )

    if long_signal_delay:
        long_signal_delay.sort(
            key=lambda row: (-row["signal_delay_seconds"], row["id"])
        )
        findings.append(
            Finding(
                severity="info",
                code="large_signal_delay_value",
                message=(
                    "Signal delay exceeds the configured {:.0f}-second review "
                    "reference; this is a review prompt, not a validity limit."
                ).format(reference_delay_seconds),
                count=len(long_signal_delay),
                road_ids=_sample_ids(long_signal_delay),
            )
        )

    if high_speed:
        high_speed.sort(key=lambda row: (-row["speed_kmh"], row["id"]))
        findings.append(
            Finding(
                severity="info",
                code="high_reference_speed",
                message=(
                    "Speed exceeds the configured {:.1f} km/h review reference; "
                    "confirm units and road-class assumptions."
                ).format(reference_speed_kmh),
                count=len(high_speed),
                road_ids=_sample_ids(high_speed),
            )
        )

    findings.sort(key=lambda finding: (SEVERITY_ORDER[finding.severity], finding.code))
    profiles = {
        name: _profile(values)
        for name, values in numeric_values.items()
        if values
    }
    return AuditReport(
        source=str(source),
        road_count=len(rows),
        intersection_count=len(intersections),
        directed_corridor_count=len(corridors),
        thresholds={
            "vc_warning_threshold": vc_warning_threshold,
            "signal_delay_share_warning_threshold": signal_delay_share_warning_threshold,
            "reference_speed_kmh": reference_speed_kmh,
            "reference_delay_seconds": reference_delay_seconds,
        },
        profiles=profiles,
        findings=tuple(findings),
    )


def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Validate and profile an INTON road CSV. Heuristic findings are review "
            "prompts, not universal traffic-engineering limits."
        )
    )
    parser.add_argument("roads_csv", help="path to an INTON roads CSV file")
    parser.add_argument(
        "--format", choices=("text", "json"), default="text",
        help="output format (default: text)",
    )
    parser.add_argument(
        "--vc-warning-threshold", type=float, default=1.5,
        help="warn when V/C is at or above this value (default: 1.5)",
    )
    parser.add_argument(
        "--signal-delay-share-warning-threshold", type=float, default=0.50,
        help="warn when fixed signal delay share reaches this fraction (default: 0.5)",
    )
    parser.add_argument(
        "--reference-speed-kmh", type=float, default=130.0,
        help="informational speed review reference in km/h (default: 130)",
    )
    parser.add_argument(
        "--reference-delay-seconds", type=float, default=180.0,
        help="informational signal-delay review reference in seconds (default: 180)",
    )
    parser.add_argument(
        "--fail-on-warning", action="store_true",
        help="return status 3 when warnings exist; errors always return status 2",
    )
    return parser


def _render_text(report: AuditReport) -> str:
    lines = [
        "INTON Data Quality Audit",
        "Source: {}".format(report.source),
        "Road segments: {}".format(report.road_count),
        "Intersections: {}".format(report.intersection_count),
        "Directed endpoint pairs: {}".format(report.directed_corridor_count),
        "",
        "Numeric profiles:",
    ]
    for name in sorted(report.profiles):
        profile = report.profiles[name]
        lines.append(
            "  {name}: min={minimum:.4g}, median={median:.4g}, "
            "p95={p95_nearest_rank:.4g}, max={maximum:.4g}, "
            "IQR-outliers={iqr_outlier_count}".format(name=name, **profile)
        )
    lines.append("")
    lines.append("Findings:")
    if not report.findings:
        lines.append("  No findings were triggered by the configured review checks.")
    else:
        for finding in report.findings:
            sample = ", ".join(finding.road_ids) or "none"
            lines.append(
                "  [{severity}] {code} ({count}): {message} Sample road IDs: {sample}".format(
                    severity=finding.severity.upper(),
                    code=finding.code,
                    count=finding.count,
                    message=finding.message,
                    sample=sample,
                )
            )
    lines.extend(
        [
            "",
            "Finding counts: {} error(s), {} warning(s).".format(
                report.error_count, report.warning_count
            ),
        ]
    )
    return "\n".join(lines)


def main(argv: Optional[Iterable[str]] = None) -> int:
    args = _build_parser().parse_args(argv)
    try:
        report = audit_roads_csv(
            args.roads_csv,
            vc_warning_threshold=args.vc_warning_threshold,
            signal_delay_share_warning_threshold=args.signal_delay_share_warning_threshold,
            reference_speed_kmh=args.reference_speed_kmh,
            reference_delay_seconds=args.reference_delay_seconds,
        )
    except (OSError, UnicodeError, csv.Error, ValidationError, ValueError) as exc:
        print("error: {}".format(exc), file=sys.stderr)
        return 2

    if args.format == "json":
        print(json.dumps(report.to_dict(), indent=2, sort_keys=True, allow_nan=False))
    else:
        print(_render_text(report))

    if report.error_count:
        return 2
    if args.fail_on_warning and report.warning_count:
        return 3
    return 0
