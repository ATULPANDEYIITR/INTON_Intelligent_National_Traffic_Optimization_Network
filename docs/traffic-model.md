# Traffic model and analytical assumptions

## Road attributes

Each CSV row represents one directed road segment. The required attributes are road ID, origin intersection, destination intersection, distance, assumed speed, capacity, supplied traffic volume, and fixed signal delay.

Identifiers must be non-empty. Road IDs are unique. Self-loops are rejected. Distance, speed, and capacity must be finite and positive. Volume and signal delay must be finite and non-negative.

## Static travel-time estimate

For a road segment, INTON calculates:

`t = (d / s) * 60 * (1 + 0.15 * (V/C)^4) + delay_seconds / 60`

where:
- `d` is distance in kilometres;
- `s` is assumed speed in kilometres per hour;
- `V` is supplied segment volume in vehicles per hour;
- `C` is supplied segment capacity in vehicles per hour;
- `delay_seconds` is the fixed signal delay.

The V/C value used in the fourth-power term is capped at 1,000,000 for numeric boundedness. The formula is a simplified BPR-style estimate. It is not a calibrated prediction and does not represent observed travel time unless the input data and parameters have been calibrated against observations.

The route engine minimizes the sum of these segment estimates with Dijkstra's algorithm.

## Single-road outage analysis

The resilience command first calculates the baseline route. It then removes each road independently and attempts to recalculate the origin/destination route.

An outage is marked disconnected if no route remains. Otherwise the result reports additional estimated minutes and the percentage change from the baseline. This is a topology and static cost sensitivity measure.

Limitations:
- Only one road is removed in each scenario.
- Volumes on surviving links are unchanged.
- No rerouting demand, queue growth, spillback, or capacity transfer is simulated.
- Failure probabilities and repair times are not estimated.

## Traffic-volume sensitivity

The scenario command multiplies every supplied road volume by the same scalar. A multiplier of 1.0 preserves input values, 1.5 increases all values by 50%, and 0.0 sets all scenario volumes to zero.

The analysis holds distance, assumed speed, capacity, fixed signal delay, and network topology constant. It recomputes travel time and the fastest route. Negative, NaN, and infinite multipliers are rejected. Scaled volumes outside the supported floating-point range are rejected.

This is sensitivity analysis, not demand forecasting. A single multiplier cannot represent spatially varying demand, time-of-day peaks, new trips, or traffic assignment between links.

## Data provenance and calibration

The sample file in `examples/roads.csv` is synthetic. It is suitable for repeatable tests only. Before using external data, record:
- source/provider and data license;
- collection timestamp and timezone;
- road-network version and direction conventions;
- units, aggregation window, and missing-value treatment;
- measurement quality and sensor coverage;
- calibration dataset and held-out validation period.

Do not use synthetic examples or uncalibrated estimates for live traffic control, emergency response, or public navigation decisions.


## Topology metrics

Topology diagnostics are independent of the travel-time model. Weak components ignore road direction when determining whether intersections are connected by any sequence of roads. Strong components require a directed path in each direction between every pair of intersections in the component.

Source intersections have zero incoming degree. Sink intersections have zero outgoing degree. The current road-record data model only materializes nodes that appear as an endpoint, so isolated nodes with no road records are not representable.
