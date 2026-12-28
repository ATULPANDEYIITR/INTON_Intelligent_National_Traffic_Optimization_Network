# INTON implementation plan

## Definition of done

- [x] Preserve the original repository state before changing project files (the `backup-before-agent` branch points to the original state; Git tag creation is unavailable through the connected GitHub actions).
- [x] Establish the project's scope as a dependency-free C++17 static traffic-network analysis CLI with a Python CSV validator.
- [x] Validate road inputs, rejecting malformed and non-finite values, duplicate IDs, invalid dimensions, and self-loops.
- [x] Implement a directed congestion-aware shortest-route calculation.
- [x] Report network summary metrics and congested road segments.
- [x] Include a synthetic, reproducible example scenario.
- [x] Add C++ automated tests and Python CSV-validator tests.
- [x] Document setup, commands, schema, assumptions, architecture, deployment, and troubleshooting.
- [x] Add CI for build and tests on supported operating systems.
- [ ] Verify a fresh local clone by following only the README (local clone is blocked because the execution environment cannot resolve `github.com`; GitHub Actions did run a clean checkout and the documented build/test/install commands passed).
- [x] Confirm a successful GitHub Actions run after the final implementation and CI changes (run #3 passed on Ubuntu and Windows).
- [ ] Create a release tag (tag and release creation are not exposed by the available GitHub connection).

## Prioritized milestones

1. **Core engine:** road model, strict CSV loading, validation, congestion metrics, route selection, and CLI. Completed in commit `d8856d2`.
2. **Quality gates:** deterministic example data, C++ tests, Python validator and tests, warning-enabled builds. Completed; CTest passed 3/3 and Python unittest passed 8/8 in local verification and in cross-platform CI.
3. **Operational documentation:** README, configuration example, changelog, and continuity log. Completed in commit `37ee2e1`, with final CI/progress status recorded in the latest documentation update.
4. **Automation:** GitHub Actions build and test workflow on Ubuntu and Windows. Completed; actions refreshed and install verification added in commit `0dc0927`; GitHub Actions run #3 passed on both platforms.
5. **Final verification:** CI complete. A local fresh clone, Git backup tag, and release tag remain blocked by the available execution/connector capabilities.

## Scope decisions

The repository was an initialization stub with a C++17 CMake target and a Python placeholder. INTON is delivered as a local static network-analysis tool, not as a live traffic-control platform. There are no credentials, real traffic datasets, deployment target, or third-party dependencies in the repository. No live integrations, paid services, or unvalidated operational claims are introduced.


## Expansion roadmap - December 28, 2026

### Completed on feat/incident-aware-scenario-engine

- [x] Add road-level scenario overlays for closures, volume multipliers, speed multipliers, and additional delay.
- [x] Validate scenario CSV headers, booleans, finite values, duplicate IDs, and base-network road references.
- [x] Compare baseline and scenario routes, including unreachable destinations and zero-length routes.
- [x] Add a compare CLI command and a synthetic scenario fixture.
- [x] Add congestion-band analytics, segment travel-time median/p95, and deterministic top-N bottleneck ranking.
- [x] Add an insights CLI command and automated C++/CLI test targets.
- [x] Enable CI on all branch pushes.

### Prioritized next milestones

1. Add a reusable CSV parsing layer shared by road and scenario loaders, including explicit handling of multiline quoted fields.
2. Add K-shortest alternative routes and route-diversity reporting.
3. Add selectable routing objectives (estimated time, distance, and a documented weighted objective).
4. Add origin-destination demand matrices with strict schema validation.
5. Add deterministic all-or-nothing traffic assignment for supplied OD demand.
6. Add link-volume conservation checks and assignment diagnostics.
7. Add graph topology diagnostics: weak/strong connectivity, dead ends, and component reporting.
8. Add bridge/critical-link detection and network disruption analysis.
9. Add node and road centrality measures with documented complexity.
10. Add detour-factor and network resilience reporting under link failures.
11. Add scenario comparison batches and scenario result export.
12. Add time-of-day traffic profiles and time-dependent edge costs.
13. Add configurable BPR parameters and sensitivity analysis.
14. Add calibrated queue and signal-delay models only when suitable field data is available.
15. Add structured JSON output for summaries, routes, scenarios, and analytics.
16. Add a versioned input schema and formal data dictionary.
17. Add GeoJSON/OSM ingestion after geometry, coordinate systems, and source attribution are designed.
18. Add machine-readable exit/error codes and consistent CLI argument parsing.
19. Add property-based and randomized graph-invariant tests.
20. Add CSV parser fuzzing and malformed-input corpus tests.
21. Add AddressSanitizer and UndefinedBehaviorSanitizer CI jobs where toolchains support them.
22. Add reproducible performance benchmarks for large synthetic networks.
23. Add static analysis with clang-tidy/cppcheck and CodeQL where supported.
24. Add dependency, secret, and license scanning to CI.
25. Add SBOM generation and reproducible release packaging.
26. Add macOS CI after the supported compiler matrix is established.
27. Add historical snapshot persistence only after storage requirements and retention rules are specified.
28. Add external traffic-provider adapters only with documented terms, credentials handling, schema mapping, and replayable fixtures.
29. Add a service/API layer only after stable domain contracts and deployment requirements are defined.
30. Add an operator dashboard only after an API, user needs, and security model are established.

## Assessment boundaries

The current implementation is a dependency-free C++17 CLI with a Python CSV validator. It has no database, HTTP server, frontend, authentication system, live sensor integration, geographic coordinates, or deployment target. Such capabilities are future architectural milestones, not existing functionality. Real-time signal actuation and public-road deployment require external engineering, operational validation, and safety review.
