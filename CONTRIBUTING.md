# Contributing to INTON

## Project scope

INTON is a dependency-free C++17 command-line tool for deterministic static road-network analysis. Keep changes aligned with the existing stack. Do not add a web framework, database, paid integration, or live traffic dependency without an approved design and a clear use case.

## Development workflow

1. Create a focused feature branch from the current default branch.
2. Keep changes small and logically grouped.
3. Add C++ unit tests and CLI/CTest coverage for new commands.
4. Add Python tests when changing CSV validation.
5. Run the CMake build, CTest, and Python tests.
6. Run the sanitizer build for C++ changes.
7. Update README and relevant model/operations documentation.
8. Open a pull request with scope, assumptions, tests, and limitations.

## Coding conventions

- Use C++17 and standard-library facilities unless a dependency is justified.
- Keep public types and interfaces in `include/inton`; implementation belongs in `src`.
- Validate external input at boundaries.
- Reject non-finite values and numeric overflow where applicable.
- Prefer deterministic output and explicit units.
- Avoid mutable global state.
- Document modelling assumptions, not just implementation details.

## Test expectations

Tests should cover valid inputs, malformed input, boundary values, unavailable routes, same-origin routes, and extreme numeric values. Do not report a test as passing unless it was executed. The CI matrix is the integration gate.

## Data and safety

The sample data is synthetic. External data contributions must include source, license, timestamp, units, and quality notes. Do not connect INTON to operational traffic infrastructure through a code-only change; require a reviewed safety and cybersecurity design.
