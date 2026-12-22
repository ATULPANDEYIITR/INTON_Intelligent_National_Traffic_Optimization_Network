# INTON implementation plan

## Definition of done

- [x] Preserve the original repository state before changing project files (backup branch created; a Git tag could not be created with the available GitHub connection).
- [x] Establish the project's scope as a dependency-free C++17 static traffic-network analysis CLI with a Python CSV validator.
- [x] Validate road inputs, reject malformed and non-finite values, duplicate IDs, invalid dimensions, and self-loops.
- [x] Implement a directed congestion-aware shortest-route calculation.
- [x] Report network summary metrics and congested road segments.
- [x] Include a synthetic, reproducible example scenario.
- [x] Add C++ automated tests and Python CSV-validator tests.
- [x] Document setup, commands, schema, assumptions, architecture, deployment, and troubleshooting.
- [ ] Add and verify CI for build and tests on supported operating systems.
- [ ] Verify a fresh clone using only the README (blocked because the execution environment cannot resolve `github.com`; remote CI is intended to provide clean-checkout verification).
- [ ] Confirm a successful GitHub Actions run after the final push.
- [ ] Create a release tag (tag creation is not exposed by the available GitHub connection).

## Prioritized milestones

1. **Core engine:** road model, strict CSV loading, validation, congestion metrics, route selection, and CLI. Completed in source commit `d8856d2`.
2. **Quality gates:** deterministic example data, C++ tests, Python validator and tests, warning-enabled builds. Completed; local CTest passed 3/3 and Python unittest passed 8/8.
3. **Operational documentation:** README, configuration example, changelog, and continuity log. Included in documentation commit `37ee2e1`.
4. **Automation:** GitHub Actions build and test workflow on Ubuntu and Windows. Pushed in CI commit `68e804a`; expressions and build configuration are corrected in the current fix.
5. **Final verification:** remote CI, clean-checkout setup, release metadata, and outstanding access limitations.

## Scope decisions

The repository was an initialization stub with a C++17 CMake target and a Python placeholder. INTON is therefore delivered as a local static network-analysis tool, not as a live traffic-control platform. There are no credentials, real traffic datasets, deployment target, or third-party dependencies in the repository. No live integrations, paid services, or unvalidated operational claims are introduced.
