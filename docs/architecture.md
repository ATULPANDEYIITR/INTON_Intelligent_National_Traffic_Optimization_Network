# INTON architecture

## Runtime shape

INTON is a local C++17 command-line program. It reads a directed road network from a CSV file, validates the records, constructs an in-memory graph, and runs deterministic analytics. The Python program is an independent standard-library CSV validator; it does not implement routing.

```text
roads.csv
   |
   v
CSV loader and road validation
   |
   v
Network graph (roads + outgoing adjacency)
   |
   +--> Dijkstra shortest route
   |
   +--> Network summary and congestion ranking
   |
   +--> Single-road outage analysis
   |
   +--> Traffic-volume sensitivity scenario
   |
   +--> Directed topology diagnostics
   |
   v
CLI output
```

## Module responsibilities

| Module | Responsibility |
|---|---|
| `include/inton/network.hpp` | Public road, route, summary, and graph interfaces |
| `src/network.cpp` | Road validation, CSV parsing, congestion metrics, static travel-time model, and Dijkstra routing |
| `include/inton/resilience.hpp` | Outage impact and report data structures |
| `src/resilience.cpp` | Remove one road at a time, recompute route, record disconnection/delay, and rank results |
| `include/inton/scenario.hpp` | Traffic scenario result contract |
| `src/scenario.cpp` | Scale supplied traffic volumes, rebuild a scenario graph, and compare route and summary metrics |
| `include/inton/topology.hpp` | Topology report and connectivity analysis interface |
| `src/topology.cpp` | Weak components, Kosaraju strongly connected components, source/sink degree counts |
| `src/main.cpp` | CLI argument handling and human-readable output |
| `main.py` | Strict CSV validation using Python's standard library |

## Graph and routing

Roads are directed edges. The graph maintains a road vector and an outgoing-edge index keyed by intersection ID. Dijkstra's algorithm uses non-negative estimated travel time as its edge cost. The route result contains intersection IDs, road IDs, total distance, and estimated travel time.

The graph is currently held in memory. A new scenario reconstructs the network from validated road records; no mutable shared/global scenario state is used.

## Resilience analysis

For a baseline origin/destination route, the resilience service iterates over all road segments. For each segment it constructs a graph without that segment and performs another shortest-route query.

Results are ordered with disconnected cases first, followed by descending added travel time, then road ID for deterministic ties. The worst-case cost is approximately one graph rebuild and shortest-path calculation per road, so this mode is intended for small and medium analysis networks until benchmark results justify a more efficient incremental algorithm.

Each outage is independent. It does not remove multiple roads simultaneously or redistribute traffic volume to surviving roads.

## Traffic-volume sensitivity

The sensitivity service validates a finite, non-negative multiplier, copies the supplied road records, scales every volume, and builds a separate network. It returns baseline and scenario routes, scenario network summary, and travel-time change.

The scenario holds road capacity, free-flow speed, signal delay, and topology constant. It is a controlled sensitivity calculation, not a trip-assignment or traffic prediction engine.

## Topology diagnostics

Topology analysis derives the node set from road endpoints. It reports:
- weakly connected components, treating every directed edge as an undirected connection;
- strongly connected components, respecting road direction using an iterative Kosaraju traversal;
- the size of each component, largest first;
- source intersections (zero in-degree) and sink intersections (zero out-degree).

Traversal is iterative to avoid recursion-depth failures on large networks. Component sizes are sorted deterministically. The current road model cannot represent a node with no incident edge, so an isolated intersection that is not present in any road record cannot appear in the report.

## Extension boundaries

Potential future adapters should preserve the core model boundary:

- Input adapters convert a documented source schema to validated road records.
- Output adapters serialize existing result structures without changing model semantics.
- A future HTTP service should be a separate application layer with authentication, rate limiting, schema validation, observability, and an explicit threat model.
- GIS extensions must define coordinate reference systems and geometry validation.
- Live traffic ingestion requires source provenance, timestamps, missing-data policy, freshness limits, and calibration before values are used for operational decisions.

## Architectural constraints

- C++17 and CMake remain the core build stack.
- No external runtime dependencies are currently required.
- Synthetic data is clearly labelled as synthetic.
- No API server, database, live feed, or traffic-signal actuator is implied by the existing interfaces.
