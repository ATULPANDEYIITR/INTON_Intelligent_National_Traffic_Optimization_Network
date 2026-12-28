#!/usr/bin/env python3
"""Validate INTON road-network CSV files using only the Python standard library."""

import argparse
import csv
import math
import sys
from pathlib import Path
from typing import Dict, Iterable

EXPECTED_COLUMNS = [
    "id",
    "from",
    "to",
    "distance_km",
    "speed_kmh",
    "capacity_vehicles_per_hour",
    "volume_vehicles_per_hour",
    "signal_delay_seconds",
]
POSITIVE_COLUMNS = {
    "distance_km",
    "speed_kmh",
    "capacity_vehicles_per_hour",
}
NON_NEGATIVE_COLUMNS = {"volume_vehicles_per_hour", "signal_delay_seconds"}


class ValidationError(ValueError):
    """Raised when a road-network CSV row violates the INTON schema."""


def _parse_number(row: Dict[str, str], column: str, line_number: int) -> float:
    raw_value = row.get(column)
    try:
        value = float(raw_value)
    except (TypeError, ValueError) as exc:
        raise ValidationError(
            "line {}: '{}' must contain a finite number".format(line_number, column)
        ) from exc
    if not math.isfinite(value):
        raise ValidationError(
            "line {}: '{}' must contain a finite number".format(line_number, column)
        )
    if column in POSITIVE_COLUMNS and value <= 0:
        raise ValidationError(
            "line {}: '{}' must be greater than zero".format(line_number, column)
        )
    if column in NON_NEGATIVE_COLUMNS and value < 0:
        raise ValidationError(
            "line {}: '{}' must not be negative".format(line_number, column)
        )
    return value


def validate_roads_csv(path: str) -> int:
    """Validate a roads CSV and return the number of valid road records."""
    source = Path(path)
    try:
        handle = source.open("r", encoding="utf-8-sig", newline="")
    except OSError as exc:
        raise ValidationError("cannot open CSV file '{}': {}".format(source, exc)) from exc

    with handle:
        reader = csv.DictReader(handle, strict=True)
        if reader.fieldnames != EXPECTED_COLUMNS:
            raise ValidationError(
                "CSV header must be exactly: {}".format(",".join(EXPECTED_COLUMNS))
            )

        seen_ids = set()
        record_count = 0
        for row in reader:
            line_number = reader.line_num
            if None in row or any(row.get(column) is None for column in EXPECTED_COLUMNS):
                raise ValidationError(
                    "line {}: row does not contain exactly {} columns".format(
                        line_number, len(EXPECTED_COLUMNS)
                    )
                )
            road_id = row["id"].strip()
            origin = row["from"].strip()
            destination = row["to"].strip()
            if not road_id or not origin or not destination:
                raise ValidationError(
                    "line {}: road id and endpoint identifiers must not be empty".format(
                        line_number
                    )
                )
            if origin == destination:
                raise ValidationError(
                    "line {}: a road cannot connect an intersection to itself".format(
                        line_number
                    )
                )
            if road_id in seen_ids:
                raise ValidationError(
                    "line {}: duplicate road id '{}'".format(line_number, road_id)
                )
            seen_ids.add(road_id)
            for column in POSITIVE_COLUMNS | NON_NEGATIVE_COLUMNS:
                _parse_number(row, column, line_number)
            record_count += 1

        if record_count == 0:
            raise ValidationError("CSV file contains no road records")
        return record_count


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Validate an INTON directed road-network CSV file."
    )
    subparsers = parser.add_subparsers(dest="command", required=True)
    validate_parser = subparsers.add_parser("validate", help="validate a roads CSV")
    validate_parser.add_argument("csv_file", help="path to the roads CSV file")
    return parser


def main(argv: Iterable[str] = None) -> int:
    args = build_parser().parse_args(argv)
    try:
        count = validate_roads_csv(args.csv_file)
    except (OSError, UnicodeError, csv.Error, ValidationError) as exc:
        print("error: {}".format(exc), file=sys.stderr)
        return 2
    print("VALID: {} road segments in {}".format(count, args.csv_file))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
