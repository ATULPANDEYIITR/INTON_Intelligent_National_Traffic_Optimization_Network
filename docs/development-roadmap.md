# INTON prioritized development roadmap

This roadmap is based on the `main` branch assessment dated 2026-12-29. It preserves the current C++17/CMake core and treats the two existing pull requests as proposals that require reconciliation, not as already-integrated features.

## P0 — coordinate existing engineering proposals

1. **Reconcile PR #1 and PR #2.** Compare their shared CMake, CLI, scenario, workflow, and documentation changes; select one coherent implementation and preserve both authors' useful work.
2. **Merge-ready validation matrix.** Require Linux and Windows builds, CTest, Python tests, install checks, CodeQL, and sanitizer evidence for the reconciled branch before merge.
3. **Domain interface review.** Keep resilience, topology, scenario, and analytics interfaces independently testable instead of adding more logic to the CLI dispatcher.

## P1 — near-term product and reliability development

4. **Offline road-data quality audit.** Add repeatable distribution profiles, duplicate-corridor review, V/C and signal-delay warnings, parser-compatibility checks, and JSON reporting. *(Implemented on the dedicated data-quality branch.)*
5. **Versioned input schema.** Introduce an explicit schema version and documented compatibility policy before supporting additional fields.
6. **C++/Python parser parity suite.** Test quoted identifiers, escaped quotes, CRLF, byte-order marks, malformed quoting, multiline values, and extreme finite values across both loaders.
7. **Property-based and fuzz testing.** Exercise the CSV parsers and route reconstruction with generated inputs and sanitizers; retain minimized regression cases.
8. **C++ machine-readable output.** Add stable JSON output for validation, network summaries, route results, and scenario comparisons without changing existing text output.
9. **Alternative-route explanations.** Report route cost components and a bounded set of alternatives so operators can understand route changes.
10. **Reproducible benchmark harness.** Generate deterministic network sizes and measure load time, memory, route latency, and report generation; publish environment and methodology.

## P2 — network modelling capabilities

11. **Geospatial import/export.** Add GeoJSON support with explicit coordinate reference system handling and validation of geometry-to-road identifiers.
12. **OSM ingestion adapter.** Keep OpenStreetMap parsing outside the core domain library and record source attribution, retrieval date, license, and import parameters.
13. **Origin-destination demand model.** Represent time-bounded OD demand separately from observed segment volumes; document calibration assumptions.
14. **Traffic assignment.** Evaluate all-or-nothing assignment and, only with suitable data and validation, user-equilibrium assignment.
15. **Time-dependent link costs.** Add time buckets and FIFO/non-FIFO travel-time semantics with tests for route departure-time sensitivity.
16. **Queue and signal-delay model.** Replace fixed delays only after defining phase, saturation-flow, queue, and calibration inputs; do not present arbitrary values as measured signal behavior.
17. **Scenario ensembles.** Run multiple incident/demand scenarios, compare sensitivity, and summarize uncertainty rather than returning a single deterministic outcome.
18. **Network versioning and provenance.** Record source, owner, timestamp, schema, assumptions, and transformation lineage for each imported snapshot.

## P3‌ integration and operational readiness, conditional on a real deployment requirement

19. **Provider adapter contract.** Define authenticated, rate-limited adapters for traffic feeds only after a provider, license, update cadence, and data contract are selected.
20. **Persistent snapshot store.** Choose a database only when history, concurrency, retention, or query requirements justify operating one; version migrations and backup/restore.
21. **Service API.** Add a versioned HTTP API only when a deployment consumer is identified; define authentication, authorization, rate limits, request validation, and audit events first.
22. **Operational telemetry.** Add structured logs, health checks, metrics, and trace correlation for a service deployment; keep the CLI's default output deterministic.
23. **Container packaging.** Publish a minimal, non-root CLI image with pinned build inputs and a documented data-mount model if container distribution is required.
24. **Release engineering.** Establish semantic versioning, reproducible release builds, signed artifacts, SBOM generation, and upgrade notes.

## P4 — scale, safety, and governance

25. **Graph storage optimization.** Benchmark first, then compare integer node indexing, compact adjacency structures, and alternative priority queues against the current implementation.
26. **Large-network load and memory tests.** Define a target road count and memory/latency budgets, then test realistic network shapes and adversarial inputs.
27. **Model calibration and validation.** Use appropriately licensed and quality-reviewed observations; document calibration data, validation windows, and error metrics.
28. **Operational safety case.** Keep recommendations advisory until independent traffic-engineering review, fail-safe behavior, monitoring, rollback, and regulatory requirements are established.
29. **Access and data governance.** For hosted use, define roles, least privilege, data retention, auditability, and incident response based on the actual data classification.
30. **Documentation and compatibility gates.** Maintain architecture decisions, model assumptions, API/CLI contracts, migration guidance, and upgrade compatibility tests with every milestone.

## Delivery principles

- Keep the core dependency-light and C++17-first until evidence justifies a change.
- Do not add a web frontend, database, live feed, or signal-control path merely to increase feature count.
- Treat synthetic data as synthetic and model outputs as estimates until calibrated against suitable observations.
- Do not merge either existing PR without reconciling their shared paths.
- Require tests and remote CI evidence for every code milestone.
