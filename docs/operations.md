# Operations guide

## Build and validate

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
python -m unittest discover -s tests -p "test_*.py" -v
python main.py validate examples/roads.csv
```

For Visual Studio or another multi-configuration generator, specify `--config Release` on build, CTest, and install commands.

## CLI commands

```text
inton demo
inton validate <roads.csv>
inton analyze <roads.csv>
inton route <roads.csv> <origin> <destination>
inton resilience <roads.csv> <origin> <destination>
inton scenario <roads.csv> <origin> <destination> <volume-multiplier>
inton topology <roads.csv>
```

Use directed road rows. A two-way physical road requires two records, one for each direction. Keep source units consistent with the CSV schema.

## Sanitizer build

The optional sanitizer mode requires GCC or Clang:

```bash
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug -DINTON_ENABLE_SANITIZERS=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
```

The option uses AddressSanitizer and UndefinedBehaviorSanitizer. It is not enabled for MSVC builds.

## Install

```bash
cmake --install build --prefix ./install
```

The executable is installed under the selected prefix's `bin` directory. Package it with the intended CSV scenario and a copy of the model assumptions.

## CI and security

The CI workflow:
- configures and builds on Ubuntu and Windows;
- runs C++ unit and CLI integration tests;
- runs Python validator tests and sample CSV validation;
- verifies the CMake install target;
- runs a Linux ASan/UBSan job.

The CodeQL workflow analyzes C++ and Python on pull requests, pushes to the default branch, and a weekly schedule. Dependabot checks GitHub Actions dependencies weekly.

## Operational safeguards

- Treat all traffic values as untrusted input and use the strict CSV schema.
- Do not commit credentials or private datasets.
- Keep raw source files and derived CSVs separate, and document provenance.
- Never represent the bundled synthetic dataset as live network information.
- Do not connect the CLI to traffic lights, variable message signs, or other operational equipment without separate safety engineering, authorization, security testing, and fail-safe design.

## Release checklist

1. Review the full diff and confirm the default branch is unchanged until the pull request is approved.
2. Require passing Ubuntu/Windows CI and sanitizer checks.
3. Review CodeQL findings and resolve or document them.
4. Run the README commands on a clean machine.
5. Review CLI compatibility and model assumptions.
6. Build and test the install artifact.
7. Tag and publish a versioned release through a tag-capable GitHub workflow or interface.
