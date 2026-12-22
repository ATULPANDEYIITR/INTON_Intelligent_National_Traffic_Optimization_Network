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
