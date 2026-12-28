# INTON development plan

## Project baseline

INTON remains a dependency-free C++17 command-line application with a Python standard-library CSV validator. Its data boundary is a directed road CSV. It is not a hosted service, live traffic platform, or signal-control system.

## Completed engineering milestones

1. **Core network engine:** directed road model, strict numeric and identifier validation, CSV ingestion, V/C metrics, BPR-style travel-time estimates, and Dijkstra routing.
2. **Initial quality gates:** deterministic example data, C++ unit tests, Python validator tests, warning-enabled build, and CTest smoke checks.
3. **Cross-platform CI:** Ubuntu and Windows build/test matrix, sample-data validation, and install-target verification.
4. **Single-road resilience analysis:** independent segment-outage evaluation, replacement-route calculation, disconnected-route reporting, and impact ranking.
5. **Traffic-volume sensitivity:** finite non-negative uniform volume multiplier, scenario network construction, route recalculation, and travel-time/V/C comparison.
6. **Topology diagnostics:** weakly and strongly connected components, deterministic component sizes, and source/sink degree metrics.
7. **Input and supply-chain quality:** strict Python CSV parsing, malformed-quote tests, CodeQL analysis for C++/Python, Dependabot Actions updates, and optional sanitizers.
8. **Engineering documentation:** README, architecture guide, traffic model notes, operations guide, contributor guide, and prioritized roadmap.

## Development roadmap

| Priority | Area | Opportunity | Acceptance evidence |
|---|---|---|---|
| P0 | Analytics | Single-road outage analysis | Per-road failure report and disconnection/delay tests |
| P0 | Analytics | Uniform traffic-volume sensitivity | Scenario route and V/C tests |
| P0 | Graph analytics | Directed topology diagnostics | Weak/strong components and source/sink metrics |
| P0 | Testing | CLI integration coverage | CTest commands exercise all new commands |
| P0 | QA | Sanitizer build | Linux ASan/UBSan CTest job |
| P0 | Security | Static source analysis | CodeQL workflow for C++ and Python |
| P1 | Routing | K-shortest loopless alternative routes | Deterministic route alternatives and path-validity tests |
| P1 | Graph analytics | Bridge and cut-vertex diagnostics | Directed/undirected semantics explicitly specified and tested |
| P1 | Analytics | Multi-link outage combinations | Bounded scenario count and combinatorial test fixtures |
| P1 | Reporting | JSON output for summary, route, and scenario commands | Schema version and parser tests |
| P1 | Reporting | CSV export for road outage and traffic sensitivity results | Stable headers and round-trip tests |
| P1 | Simulation | Batch scenario comparison | Named input scenarios and comparable outputs |
| P1 | Performance | Reproducible large-graph benchmarks | Generated graph sizes, run-time and memory baselines |
| P1 | QA | CSV parser fuzz/property tests | Seeded regression corpus and sanitizer integration |
| P1 | Modelling | Travel-time calibration workflow | Measured observations, calibration split, error metrics |
| P1 | Routing | Route alternatives compared by time, distance, and congestion exposure | Deterministic route scoring and path-validity tests |
| P2 | Modelling | Time-of-day traffic profiles | Explicit time buckets and no implicit live-data claims |
| P2 | Modelling | Stochastic travel-time estimates | Distribution assumptions and reproducible seeds |
| P2 | Simulation | Origin-destination demand matrices and assignment algorithms | Documented assignment procedure and convergence tests |
| P2 | Simulation | Queue and spillback model | Validated queue conservation and stability tests |
| P2 | Signal modelling | Signal-phase timing profiles | Explicit phase input schema and timing invariants |
| P2 | Data | Historical traffic snapshots | Versioned schema and timestamp/quality metadata |
| P2 | GIS | GeoJSON import/export | Coordinate reference and geometry validation |
| P2 | Integration | External feed adapter boundary | Provider-independent interface and recorded data provenance |
| P2 | Engineering | Stable library/API error model | Typed error categories and compatibility tests |
| P3 | Platform | Optional HTTP API facade | Separate deployment design, auth, rate limits, and threat model |
| P3 | Data | Optional spatial/database adapter | Evidence-backed storage use case and migrations |
| P3 | Delivery | Reproducible release packaging | Versioned artifacts, checksums, and release notes |
| P3 | Supply chain | SBOM and artifact provenance | Generated SPDX/CycloneDX inventory and attestations |

## Definition of done for future work

- Preserve existing command behavior unless a documented compatibility change is required.
- Add focused unit tests and CLI integration coverage with every feature.
- Validate malformed, boundary, and extreme numeric inputs.
- Run the cross-platform build/test matrix; run sanitizers for C++ changes.
- Update README and the relevant model/operations documentation.
- Keep traffic assumptions explicit and never represent synthetic values as live observations.
- Use a separate feature branch and pull request. Do not merge without review.

## Scope decisions

The static model is intentionally transparent and deterministic. Live traffic ingestion, signal actuation, public-facing navigation, and hosted deployment are deferred until verified data sources, operational requirements, cybersecurity controls, and safety validation are available.
