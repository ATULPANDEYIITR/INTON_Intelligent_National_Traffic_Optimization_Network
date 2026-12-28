# Changelog

All notable project changes are recorded here.

## [Unreleased] - 2026-12-28

### Added

- Incident-aware traffic scenarios with road closures, demand/speed multipliers, and extra delay overlays.
- Baseline-versus-scenario route comparison through the inton compare command.
- Network analytics with congestion bands, average V/C, segment travel-time percentiles, and ranked bottlenecks through the inton insights command.
- Scenario and analytics C++ test suites plus CLI smoke checks.
- CI push validation for all branches while retaining pull-request validation against main.

### Added (existing baseline)

- C++17 directed road-network model with strict road validation.
- CSV network loading, V/C congestion metrics, BPR-style static travel-time estimates, and Dijkstra route selection.
- CLI commands for demo, validation, analysis, and route lookup.
- Python standard-library CSV validator.
- Synthetic example road network and C++/Python automated tests.
- CMake install target and GitHub Actions CI for Ubuntu and Windows.
- Project documentation, implementation plan, progress log, and environment example.

### Verification

- CTest and Python unit tests pass locally.
- GitHub Actions run #3 passed on Ubuntu and Windows, including the build, CTest, Python suite, sample CSV validation, and install target.

### Notes

- The demo data is synthetic. This implementation is for local static analysis and is not connected to live traffic feeds or traffic-control infrastructure.
- No formal GitHub release or Git tag was created because the available GitHub connection does not expose tag/release creation.
