# INTON operating guide

## Build

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel

## Validate and test

    ./build/inton validate examples/roads.csv
    python main.py validate examples/roads.csv
    ctest --test-dir build --output-on-failure
    python -m unittest discover -s tests -p "test_*.py" -v

## Analyze a static network

    ./build/inton analyze examples/roads.csv
    ./build/inton route examples/roads.csv A E
    ./build/inton insights examples/roads.csv 5

## Compare an incident or planning scenario

    ./build/inton compare examples/roads.csv examples/scenarios/peak-hour.csv A E

Copy the sample scenario CSV and replace road IDs and adjustment values with a reviewed scenario. Keep a copy of the unmodified source road CSV so baseline results remain reproducible. Validate that every road ID exists in the network before using the comparison output.

## Interpret outputs carefully

- Traffic volume and capacity values are inputs, not automatically measured by INTON.
- The BPR-style model is simplified and not calibrated to a city, road class, weather, vehicle mix, or signal plan.
- Congestion-band thresholds are reporting heuristics.
- Segment travel-time statistics are not trip-time statistics.
- Synthetic fixture data must not be used for operational decisions.
- No output from this CLI actuates signals or changes roadside equipment.

## CI

GitHub Actions builds and tests on Ubuntu and Windows for branch pushes and pull requests targeting main. The workflow verifies CMake configure/build, CTest, Python unit tests, sample CSV validation, and the CMake install target. A separate CodeQL v4 workflow runs static analysis for C++ and Python on branch pushes and pull requests, with a weekly scheduled scan. Dependabot checks GitHub Actions workflow references weekly.
