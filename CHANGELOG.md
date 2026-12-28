# Changelog

All notable project changes are recorded here.

## [Unreleased] - 2026-12-28

### Added

- C++ network-resilience module that evaluates independent single-road outages, computes replacement routes, and ranks critical failures by disconnection and added travel time.
- Static traffic-volume sensitivity module with finite, non-negative volume scaling, route recalculation, and network summary comparison.
- Directed topology analysis with weak/strong component sizes and source/sink intersection metrics.
- `resilience` and `scenario` CLI commands.
- Dedicated C++ tests for route detours, disconnected networks, same-origin routes, sensitivity-driven route changes, invalid multipliers, numeric overflow, and directed connectivity structures.
- CTest integration checks for the resilience, scenario, and topology commands.
- Optional GCC/Clang AddressSanitizer and UndefinedBehaviorSanitizer configuration.
- CodeQL analysis workflow for C++ and Python, plus weekly Dependabot updates for GitHub Actions.
- Strict Python CSV parsing and tests for quoted identifiers, malformed quoted values, and missing columns.
- Architecture, traffic-model, operations, contributor, and roadmap documentation.

### Changed

- Expanded CMake targets to build the resilience and scenario modules and their test suites.
- Extended CI to verify installation, run the expanded test suite on Ubuntu and Windows, and run a Linux sanitizer job.
- Updated GitHub Actions checkout and Python setup actions to current major releases.

### Verification status

- The resilience and scenario modules passed local C++17 strict-warning harness tests using a small isolated implementation of the existing Network interface.
- Full-repository cross-platform CI and CodeQL results are tracked on pull request #1; do not treat queued or running checks as passed.

### Scope notes

- Road outages are independent static link failures; traffic volumes on surviving roads are not redistributed.
- Sensitivity scenarios apply a uniform scalar to supplied volume values; they do not assign trips or forecast demand.
- Demo data remains synthetic. No live traffic feed or traffic-control integration is included.
