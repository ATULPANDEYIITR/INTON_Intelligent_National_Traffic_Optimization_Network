# INTON: Intelligent National Traffic Optimization Network

INTON is a local, dependency-free traffic-network analysis tool. It models a directed road network, estimates road travel time from supplied traffic volume and capacity, reports congested segments, finds minimum-time routes, evaluates single-road outages, measures traffic-volume sensitivity, and diagnoses network connectivity.

The repository contains a C++17 command-line application and a Python CSV validator. The bundled scenario is synthetic and is intended for demonstration and testing. INTON does not connect to live traffic feeds, control road signals, or provide operational navigation advice.

## Features

- Congestion-aware route selection using Dijkstra's shortest-path algorithm.
- BPR-style road travel-time estimation using distance, speed, volume, capacity, and signal delay.
- Network summary with intersection count, road-segment count, summed segment volume, and maximum volume/capacity ratio.
- Congestion report for road segments with a volume/capacity (V/C) ratio of at least `0.85`.
- Single-road outage analysis: removes each segment independently, recalculates the route, and ranks disconnected or delayed scenarios.
- Static traffic-volume sensitivity: scales supplied road volumes by a finite, non-negative multiplier and recalculates the fastest route.
- Directed topology diagnostics: weakly connected components, strongly connected components, source/sink intersections, and component sizes.
- Strict CSV schema and numeric validation in both the C++ application and Python helper.
- Deterministic sample network, C++ unit and CLI integration tests, Python unit tests, and cross-platform CI.
- Optional AddressSanitizer/UndefinedBehaviorSanitizer builds and CodeQL security analysis.
- No third-party runtime libraries or paid services.

## Requirements

- CMake 3.20 or newer.
- A C++17 compiler (GCC, Clang, or MSVC).
- Python 3.9 or newer for the optional CSV validator and Python tests.

## Build

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

On Windows PowerShell, the same commands work when CMake and a C++17 toolchain are available. For a multi-configuration generator, build and test the Release configuration:

```powershell
cmake -S . -B build
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

## Run

Run the built-in synthetic scenario:

```bash
./build/inton demo
```

Validate a road CSV with the C++ application:

```bash
./build/inton validate examples/roads.csv
```

Review network statistics and congested road segments:

```bash
./build/inton analyze examples/roads.csv
```

Find a congestion-aware route between two intersection IDs:

```bash
./build/inton route examples/roads.csv A E
```

Evaluate every single-road outage for an origin/destination pair:

```bash
./build/inton resilience examples/roads.csv A E
```

The resilience report lists each road outage, identifies scenarios in which no route remains, and ranks the remaining scenarios by additional estimated travel time. It performs one route calculation per road segment, so the analysis cost grows with network size.

Evaluate a uniform traffic-volume sensitivity scenario. The multiplier is a finite, non-negative number; for example, `1.5` increases every supplied road volume by 50%, while `0` sets scenario volumes to zero:

```bash
./build/inton scenario examples/roads.csv A E 1.5
```

The scenario report compares baseline and adjusted travel time, reports the time change and adjusted network V/C summary, and prints the selected scenario route. Capacities, speeds, signal delays, and the road topology remain unchanged.

Inspect directed and weak network connectivity:

```bash
./build/inton topology examples/roads.csv
```

The topology report distinguishes weak connectivity (roads treated as undirected links) from strong connectivity (all paths must respect the recorded road directions). It also lists source and sink intersections and component sizes. Only intersections appearing as road endpoints are represented by the current network model.

On Windows, the executable is typically `build/Release/inton.exe` when using Visual Studio. Use `-h` or `--help` for the command summary.

Validate a CSV using Python's standard library:

```bash
python main.py validate examples/roads.csv
```

## Road CSV format

The file must have this exact header and at least one road record:

```csv
id,from,to,distance_km,speed_kmh,capacity_vehicles_per_hour,volume_vehicles_per_hour,signal_delay_seconds
R-AB,A,B,4.0,40.0,1600.0,1500.0,20.0
```

| Column | Meaning | Validation |
|---|---|---|
| `id` | Unique road-segment identifier | Required, non-empty, unique |
| `from` | Start intersection ID | Required, non-empty |
| `to` | End intersection ID | Required, non-empty, must differ from `from` |
| `distance_km` | Segment length in kilometres | Finite and greater than zero |
| `speed_kmh` | Assumed travel speed in kilometres per hour | Finite and greater than zero |
| `capacity_vehicles_per_hour` | Segment capacity in vehicles per hour | Finite and greater than zero |
| `volume_vehicles_per_hour` | Observed or assumed segment volume | Finite and non-negative |
| `signal_delay_seconds` | Additional fixed delay for the segment | Finite and non-negative |

Roads are **directed**. Add a second row for the reverse direction of a two-way road. CSV fields may be quoted; identifiers containing commas should be quoted. The C++ loader expects UTF-8 input and supports a UTF-8 byte-order mark on the header. The Python validator uses strict CSV parsing and rejects malformed quoted fields and rows with missing or extra columns.

## Travel-time model

For each segment, INTON calculates estimated travel time in minutes as:

`free_flow_minutes * (1 + 0.15 * (V/C)^4) + signal_delay_seconds / 60`

where `free_flow_minutes = (distance_km / speed_kmh) * 60`, `V` is the supplied traffic volume, and `C` is the supplied capacity. The V/C term used in the travel-time calculation is capped at `1,000,000` to keep extreme inputs numerically bounded. This is a simplified BPR-style model, not a calibrated traffic forecast. Dijkstra's algorithm uses the estimated segment travel time as its non-negative edge cost.

The reported network volume is the sum of the supplied volumes across road segments. It is a segment-volume sum, not a count of unique vehicles entering the network.

## Architecture

- `include/inton/network.hpp`: public road, route, summary, and network interfaces.
- `src/network.cpp`: road validation, CSV loading, congestion metrics, static travel-time model, and shortest-path calculation.
- `include/inton/resilience.hpp` and `src/resilience.cpp`: independent single-road outage analysis and impact ranking.
- `include/inton/scenario.hpp` and `src/scenario.cpp`: uniform volume-scaling sensitivity analysis.
- `include/inton/topology.hpp` and `src/topology.cpp`: weak and strong connectivity, component sizes, and source/sink counts.
- `src/main.cpp`: command-line interface and synthetic demo scenario.
- `main.py`: standard-library CSV validation helper.
- `examples/roads.csv`: reproducible synthetic road network.
- `tests/`: C++ unit/CLI checks and Python validator tests.
- `.github/workflows/ci.yml`: Ubuntu/Windows builds, tests, install verification, and Linux sanitizer checks.
- `.github/workflows/codeql.yml`: scheduled and pull-request CodeQL analysis for C++ and Python.

More detail is available in [the architecture guide](docs/architecture.md), [the traffic-model notes](docs/traffic-model.md), and [the operations guide](docs/operations.md).

## Configuration

No environment variables, credentials, databases, external APIs, or third-party Python packages are required. The `.env.example` file documents this intentionally empty configuration surface. Scenario data is supplied through the road CSV path on the command line.

## Tests and quality gates

Run the C++ unit and CLI integration suite after building:

```bash
ctest --test-dir build --output-on-failure
```

Run the Python tests:

```bash
python -m unittest discover -s tests -p "test_*.py" -v
```

Build with AddressSanitizer and UndefinedBehaviorSanitizer on GCC or Clang:

```bash
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug -DINTON_ENABLE_SANITIZERS=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
```

The GitHub Actions CI matrix runs on Ubuntu and Windows. It builds the C++ application, runs CTest and Python tests, validates the sample CSV, and verifies the CMake install target. A separate Linux job enables address and undefined-behavior sanitizers. CodeQL analyzes C++ and Python; Dependabot checks GitHub Actions dependencies weekly.

## Install and deployment

INTON is a command-line application rather than a hosted web service. CMake provides an install target:

```bash
cmake --install build --prefix ./install
```

The resulting `bin/inton` executable (or platform-specific executable name) can be packaged with the selected CSV scenario. No live production traffic deployment is configured because this repository has no traffic-provider credentials, roadside integrations, hosting target, or verified operational data. Do not use the synthetic example or simplified estimates for real-world traffic-control decisions.

## Troubleshooting

- **CMake cannot find a compiler:** install a C++17 toolchain and ensure it is available in the terminal before rerunning CMake.
- **CMake version is too old:** install CMake 3.20 or newer.
- **Sanitizer option fails with MSVC:** the sanitizer option is currently supported only with GCC and Clang.
- **CSV header rejected:** use the exact eight column names and order shown above.
- **Invalid numeric value:** provide finite decimal numbers; distances, speeds, and capacities must be positive, while volumes and signal delays may be zero but not negative.
- **No directed route exists:** confirm that the input includes correctly directed road rows connecting the origin to the destination. Add reverse-direction rows where required.
- **Scenario multiplier rejected:** use a finite, non-negative value and check that scaled road volumes remain within the supported numeric range.
- **Python command not found:** install Python 3.9 or newer, or run the Python launcher available on your system.

## Scope and limitations

INTON currently performs deterministic, static network analysis for a supplied snapshot. Single-road outage cases are evaluated independently; surviving road volumes are not redistributed. Volume sensitivity applies one uniform multiplier and does not assign demand. Topology diagnostics analyze only intersections represented by road endpoints. The application does not ingest GPS or sensor streams, infer missing traffic counts, model queues or time-dependent signal phases, learn from historical data, or actuate traffic infrastructure. Those capabilities require verified datasets, domain calibration, and a separately reviewed operational safety design.
