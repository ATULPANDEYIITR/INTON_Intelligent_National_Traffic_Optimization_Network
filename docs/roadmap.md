# INTON engineering roadmap

This roadmap distinguishes shipped functionality from future opportunities. Planned items are not current capabilities.

## Completed in the current development branch

- Static single-road outage analysis with alternative route calculation and impact ranking.
- Uniform traffic-volume sensitivity analysis.
- CLI coverage for resilience, sensitivity, and topology commands.
- Directed weak/strong connectivity diagnostics with component-size, source, and sink reporting.
- Strict Python CSV parsing and malformed-quote tests.
- Optional sanitizer build, CodeQL workflows, and Dependabot configuration.

## Priority 1: analytical depth

1. ~~Directed graph component and connectivity diagnostics~~ **Completed**: weak and strong components, degree-zero sources/sinks, and deterministic component sizes.

2. K-shortest loopless route alternatives with deterministic tie-breaking.
3. Bridge and cut-vertex analysis with explicit treatment of directed networks.
4. Bounded combinations of simultaneous road failures.
5. Batch scenario definitions with named volume multipliers.
6. Machine-readable JSON output with a documented schema version.
7. CSV export for road outage and traffic sensitivity reports.
8. Per-corridor bottleneck ranking and threshold configuration.
9. Large synthetic graph benchmarks with repeatable seeds.
10. CSV parser fuzzing and property-based graph invariants.
11. Travel-time calibration against measured journeys with held-out validation.
12. Route alternatives compared by time, distance, and congestion exposure.

## Priority 2: model and data quality

13. Time-of-day traffic profiles and versioned snapshots.
14. Stochastic travel-time ranges with reproducible assumptions and seeds.
15. Origin-destination demand matrices and documented assignment algorithms.
16. Queue and spillback modelling with conservation checks.
17. Signal-phase timing profiles and validated signal-delay inputs.
18. GeoJSON road import/export with coordinate reference validation.
19. Historical snapshot comparison with provenance metadata.
20. Model drift and forecast evaluation using measured observations.
21. Memory/performance profiling and incremental routing benchmarks.
22. Typed error categories and a stable library API boundary.

## Priority 3: optional platform integrations

23. Provider-neutral external traffic feed adapter contracts.
24. Optional HTTP API with authentication, rate limiting, and a threat model.
25. Optional database or spatial-store adapter backed by a concrete persistence use case.
26. Reproducible release packaging, checksums, and versioned artifacts.
27. SBOM generation and artifact provenance/attestation.

## Prioritization principles

- Prefer validated analytics over adding infrastructure for its own sake.
- Do not claim predictive accuracy without measured calibration and evaluation.
- Keep operational actuation out of scope until safety requirements and human authorization are defined.
- Preserve reproducibility, explicit units, data provenance, and deterministic tests.
