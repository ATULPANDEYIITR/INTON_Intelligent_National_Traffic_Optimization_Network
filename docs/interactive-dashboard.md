# INTON interactive traffic dashboard

The `web/` application is a dependency-free, local-first browser dashboard for exploring the same directed road CSV format used by the C++17 command-line engine.

## Start the dashboard

Run a static HTTP server from the repository root. Python's standard library is sufficient:

**Windows PowerShell**

```powershell
py -m http.server 8000
```

**Linux / macOS**

```bash
python3 -m http.server 8000
```

Open [http://localhost:8000/web/](http://localhost:8000/web/) in a modern browser. No npm install, bundler, database, account, API key or hosted service is needed.

The included sample button loads `examples/roads.csv` from the same local server. Select **Import CSV** to load another file from the device. Dragging a CSV onto the dashboard also imports it.

## Workspace features

- **Overview:** road/intersection/high-pressure KPIs, a generated network topology view, the highest V/C links, a quick route form and data-quality indicators.
- **Network explorer:** searchable and sortable segment inventory, capacity pressure labels and summary profiles.
- **Route planner:** origin/destination selection, Dijkstra path calculation, per-leg travel time, distance, and a copyable route summary.
- **Data quality:** review prompts for elevated V/C, supplied volume at or above capacity, large fixed delay, high reference speed, padded identifiers and repeated directed endpoints.
- **UI preferences:** responsive navigation, light/dark appearance, keyboard focus styles, reduced-motion support and clear empty/error/success states.

## Data contract and calculation

The CSV header must match the eight columns below, in this order:

```csv
id,from,to,distance_km,speed_kmh,capacity_vehicles_per_hour,volume_vehicles_per_hour,signal_delay_seconds
R-AB,A,B,4.0,40.0,1600.0,1500.0,20.0
```

Roads are directed. Add a separate row for a reverse direction. The parser checks unique IDs, distinct/non-empty endpoints, positive distance/speed/capacity, non-negative volume/delay, finite numbers and derived travel-time finiteness. It rejects multi-line quoted fields and numeric literals that the existing C++ loader cannot consume consistently.

The route engine minimizes this estimated travel-time cost:

`free_flow_minutes * (1 + 0.15 * (V/C)^4) + signal_delay_seconds / 60`

The V/C value used in the fourth-power term is capped at `1,000,000`, matching the C++ calculation. The overview flags V/C values at or above `0.85`. Review prompts such as high speed or long signal delay are heuristics, not universal standards.

For responsiveness, the browser parser limits imported files to 10 MB and 25,000 road rows. The segment inventory renders up to 200 matching rows at a time; use search to narrow larger snapshots.

## Privacy and security

- CSV content is read with the browser File API and remains in the current browser session. The application does not upload the file.
- The sample CSV is fetched only from the same local static server.
- No third-party JavaScript, analytics, CDN font or API service is required.
- Theme preference may be stored in browser local storage; imported road records are not stored there.
- Dynamic CSV values are inserted as text nodes, not interpreted as HTML.

## Tests

The browser analysis core and static dashboard shell use Node's built-in test runner. With Node.js 20 or newer:

```bash
node --check web/core.mjs
node --check web/app.mjs
node --test web/tests/core.test.mjs web/tests/shell.test.mjs
```

GitHub Actions runs these checks on Ubuntu and Windows with Node 20 and 22.

## Scope and limitations

The dashboard analyzes a static CSV snapshot. It does not ingest live feeds, geospatial layers, GPS streams or historical observations; does not calibrate the travel-time model; and does not operate traffic signals. The topology graphic is a schematic generated from intersection connectivity, not a geographic map. The interface is for analysis and exploration, not live navigation or operational traffic-control decisions.
