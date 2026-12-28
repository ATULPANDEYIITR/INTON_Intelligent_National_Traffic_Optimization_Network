# INTON architecture

## Current runtime boundary

INTON is a dependency-free C++17 command-line application with a Python standard-library CSV validator. The primary executable is inton; the public domain interfaces are under include/inton. CMake builds the core library, CLI, and test executables.

There is no HTTP service, frontend, database, authentication layer, live traffic provider, map geometry, signal-controller connection, or hosted runtime in the current repository. The application analyzes a caller-supplied static road snapshot. This boundary is intentional until real data contracts, deployment requirements, and safety controls are defined.

## Components

| Component | Responsibility |
|---|---|
| Network | Owns directed road segments and adjacency; validates road attributes; provides summary, congestion listing, and shortest-route operations. |
| CSV road loader | Parses and validates the road CSV schema before inserting road records. |
| TrafficScenario | Stores one named set of per-road adjustments without mutating a base network. |
| Scenario loader | Parses a scenario CSV and validates boolean fields, numeric multipliers, duplicates, and the exact schema. |
| compareScenario | Builds an adjusted network snapshot, checks reachability, computes a new route, and compares it with the baseline. |
| analyzeNetwork | Calculates V/C distribution, segment travel-time statistics, and deterministic bottleneck rankings. |
| CLI | Exposes demo, validate, analyze, route, compare, and insights commands. |
| Python validator | Provides a lightweight standard-library road CSV validation path. |
| CMake/CTest and GitHub Actions | Build and test C++ and Python code on Ubuntu and Windows. |

## Data flow

1. A user supplies a road CSV. loadNetworkCsv validates the schema and every road before returning a Network.
2. The route and summary commands read the network without modifying it.
3. For a scenario comparison, the scenario CSV is validated and converted into TrafficScenario adjustments.
4. compareScenario validates road references, constructs a separate adjusted Network, and checks origin-to-destination reachability.
5. Dijkstra routing runs against the adjusted network only when a directed path remains.
6. Analytics calculate metrics over all road segments and return an aggregate report plus a ranked top-N list.
7. The CLI renders the report. The current implementation does not persist results or call external services.

## Scenario semantics

A RoadAdjustment has four fields:

- closed: remove the segment from the scenario network when true.
- volume_multiplier: multiply the source volume; must be finite and non-negative.
- speed_multiplier: multiply the source speed; must be finite and greater than zero.
- additional_delay_seconds: add to the source signal delay; must be finite and non-negative.

An unmentioned road retains its original attributes. The original network is never edited. A scenario that disconnects the requested destination returns an unavailable scenario route and no numerical travel-time deltas. Unknown road IDs and invalid multipliers are errors.

## Analytics semantics

The current congestion bands are transparent reporting heuristics:

- free-flow: V/C below 0.60.
- moderate: V/C from 0.60 to below 0.85.
- congested: V/C from 0.85 to below 1.00.
- oversaturated: V/C at or above 1.00.

The report includes average V/C, median segment travel time, nearest-rank p95 segment travel time, and the sum of estimated segment travel times. The last value is a sum across edges, not a vehicle route duration. Segment percentiles are not trip-time percentiles.

Bottlenecks are ordered by descending V/C, then descending estimated segment travel time, then ascending road ID. This tie-break order makes outputs reproducible.

## Algorithms and complexity

- Baseline route selection uses Dijkstra with a priority queue. Expected complexity is approximately O((V + E) log V) for the adjacency representation and non-negative edge costs.
- Scenario reachability uses breadth-first search over the adjusted directed graph: O(V + E).
- Scenario comparison currently rebuilds an adjusted network from the base network: O(V + E) construction plus one route calculation.
- Analytics compute per-edge metrics and sort segment travel times and bottleneck candidates: O(E log E) time and O(E) additional memory.

## Validation and failure behavior

Road and scenario values must be finite and satisfy their positive/non-negative constraints. IDs must be non-empty; duplicate road IDs and duplicate scenario adjustments are rejected. Scenario adjustments must reference a road present in the base network. CLI errors are written to standard error with a non-zero exit status.

## Future design constraints

Before introducing live feeds, storage, HTTP APIs, authentication, geographic ingestion, or signal-control integrations, define versioned input contracts, source provenance, timestamps and time zones, missing-data policy, replayable integration tests, credential handling, observability, failure isolation, and operational safety boundaries.
