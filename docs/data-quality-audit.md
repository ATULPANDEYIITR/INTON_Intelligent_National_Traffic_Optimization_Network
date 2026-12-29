# INTON offline data-quality audit

The optional `inton_quality` package audits a supplied road-network CSV snapshot. It reuses `main.validate_roads_csv` as the schema authority and adds descriptive profiles and review findings without changing the C++ routing engine.

## Run

From the repository root, using Python 3.9 or newer:

```bash
python -m inton_quality examples/roads.csv
python -m inton_quality examples/roads.csv --format json
```

The tool uses only the Python standard library. It does not access a traffic provider, database, network service, or external API.

## Output

For each numeric field, the audit reports count, minimum, maximum, mean, median, nearest-rank p95, and an IQR-based outlier count. It also reports road-record, intersection, and unique directed endpoint-pair counts.

Findings are aggregated by code and severity:

| Finding | Default behavior | Meaning |
|---|---|---|
| `parallel_directed_segments` | Informational | More than one road record shares the same directed endpoints. These may be legitimate parallel roads. |
| `padded_identifiers` | Warning | Road/intersection IDs contain leading or trailing whitespace. |
| `multiline_csv_fields` | Error | A quoted field spans physical lines, which the current C++ line-oriented parser cannot load safely. |
| `cpp_numeric_literal_mismatch` | Error | A numeric literal uses underscore separators accepted by Python's `float()` but not by the C++ full-field `std::stod` parser. |
| `non_finite_estimated_travel_time` | Error | Individually finite input values overflow the derived C++-compatible travel-time calculation. |
| `high_volume_capacity_ratio` | Warning | V/C is at or above the configured review threshold. |
| `dominant_signal_delay_share` | Warning | Fixed signal delay is a large share of the estimated segment time. |
| `large_signal_delay_value` | Informational | Signal delay exceeds a configurable review reference. |
| `high_reference_speed` | Informational | Speed exceeds a configurable review reference. |

The default review thresholds are V/C `1.5`, signal-delay share `0.50`, reference speed `130 km/h`, and reference signal delay `180 seconds`. These are configurable prompts for review, not legal limits or universal traffic-engineering standards. No composite quality score is generated.

## Exit codes

- `0`: schema is valid and no error finding occurred; warnings do not fail the command by default.
- `2`: schema/input error or a finding that indicates the C++ loader cannot safely consume the record.
- `3`: `--fail-on-warning` was supplied and at least one warning was reported.

## Options

```text
--format {text,json}
--vc-warning-threshold FLOAT
--signal-delay-share-warning-threshold FLOAT
--reference-speed-kmh FLOAT
--reference-delay-seconds FLOAT
--fail-on-warning
```

Thresholds must be finite and positive. Signal-delay share must be in the interval `(0, 1]`.

## Interpretation and limits

- Audit findings are prompts for data review, not proof that a road or traffic measurement is wrong.
- Duplicate directed endpoint pairs can represent valid parallel links; inspect source IDs and geometry before removing them.
- A high V/C ratio can describe real oversaturation. Verify volume and capacity units and provenance before changing values.
- Signal delay and speed reference thresholds depend on local context and can be overridden.
- Profiles describe the supplied snapshot only. They do not imply time-series trends, forecast accuracy, vehicle counts, or network-wide demand.
- The existing validator and this audit read the input as a local CSV file; keep the source stable during an audit run.
- The audit does not replace C++ parsing, CTest, model calibration, or operational engineering review.
