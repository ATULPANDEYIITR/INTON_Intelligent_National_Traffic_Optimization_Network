/** Core traffic-network analysis for the INTON browser dashboard.
 * The CSV contract and travel-time formula mirror the C++17 implementation.
 * This module has no DOM, network or third-party dependency.
 */
export const EXPECTED_HEADERS = Object.freeze([
  "id", "from", "to", "distance_km", "speed_kmh",
  "capacity_vehicles_per_hour", "volume_vehicles_per_hour", "signal_delay_seconds",
]);
export const CONGESTION_THRESHOLD = 0.85;
export const MAX_ROWS = 25000;

const POSITIVE_COLUMNS = new Set(["distance_km", "speed_kmh", "capacity_vehicles_per_hour"]);
const NON_NEGATIVE_COLUMNS = new Set(["volume_vehicles_per_hour", "signal_delay_seconds"]);
const NUMERIC_COLUMNS = Object.freeze([
  "distance_km", "speed_kmh", "capacity_vehicles_per_hour",
  "volume_vehicles_per_hour", "signal_delay_seconds",
]);
const NUMBER_PATTERN = /^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$/;

export class NetworkDataError extends Error {
  constructor(message, line = null) {
    super(line ? "Line " + line + ": " + message : message);
    this.name = "NetworkDataError";
    this.line = line;
  }
}

/** Parse one physical CSV line using strict quoting and escaped double quotes. */
function parseCsvLine(line, lineNumber) {
  const fields = [];
  let field = "";
  let quoted = false;
  let quoteClosed = false;

  for (let index = 0; index < line.length; index += 1) {
    const character = line[index];
    if (quoted) {
      if (character === '"') {
        if (line[index + 1] === '"') {
          field += '"';
          index += 1;
        } else {
          quoted = false;
          quoteClosed = true;
        }
      } else {
        field += character;
      }
      continue;
    }
    if (character === ",") {
      fields.push(field);
      field = "";
      quoteClosed = false;
      continue;
    }
    if (character === '"' && field.length === 0 && !quoteClosed) {
      quoted = true;
      continue;
    }
    if (quoteClosed && /\s/.test(character)) continue;
    if (quoteClosed) {
      throw new NetworkDataError("unexpected character after closing quote", lineNumber);
    }
    if (character === '"') {
      throw new NetworkDataError("quote must begin a CSV field", lineNumber);
    }
    field += character;
  }

  if (quoted) {
    throw new NetworkDataError(
      "unterminated quoted field (multi-line CSV fields are not supported by the C++ loader)",
      lineNumber,
    );
  }
  fields.push(field);
  return fields;
}

function parseNumber(raw, column, lineNumber) {
  const value = raw.trim();
  if (!NUMBER_PATTERN.test(value)) {
    throw new NetworkDataError("column '" + column + "' must contain a C++-compatible finite number", lineNumber);
  }
  const parsed = Number(value);
  if (!Number.isFinite(parsed)) {
    throw new NetworkDataError("column '" + column + "' must contain a finite number", lineNumber);
  }
  if (POSITIVE_COLUMNS.has(column) && parsed <= 0) {
    throw new NetworkDataError("column '" + column + "' must be greater than zero", lineNumber);
  }
  if (NON_NEGATIVE_COLUMNS.has(column) && parsed < 0) {
    throw new NetworkDataError("column '" + column + "' must not be negative", lineNumber);
  }
  return parsed;
}

export function volumeCapacityRatio(road) {
  const ratio = road.volumeVehiclesPerHour / road.capacityVehiclesPerHour;
  return Number.isFinite(ratio) ? ratio : Number.MAX_VALUE;
}

/** Keep the exact documented simplified BPR-style estimate used by C++. */
export function travelTimeMinutes(road) {
  const ratio = Math.min(volumeCapacityRatio(road), 1e6);
  const freeFlowMinutes = (road.distanceKm / road.speedKmh) * 60;
  const congestionFactor = 1 + (0.15 * Math.pow(ratio, 4));
  const time = freeFlowMinutes * congestionFactor + (road.signalDelaySeconds / 60);
  if (!Number.isFinite(time)) {
    throw new NetworkDataError("road '" + road.id + "' produces a non-finite estimated travel time");
  }
  return time;
}

function median(sorted) {
  const middle = Math.floor(sorted.length / 2);
  return sorted.length % 2 ? sorted[middle] : (sorted[middle - 1] / 2) + (sorted[middle] / 2);
}

function profile(values) {
  const sorted = [...values].sort((left, right) => left - right);
  if (sorted.length === 0) return null;
  const percentile = (fraction) => {
    if (sorted.length === 1) return sorted[0];
    const position = (sorted.length - 1) * fraction;
    const lower = Math.floor(position);
    const upper = Math.ceil(position);
    return sorted[lower] + ((sorted[upper] - sorted[lower]) * (position - lower));
  };
  const q1 = percentile(0.25);
  const q3 = percentile(0.75);
  const fence = 1.5 * (q3 - q1);
  return {
    count: sorted.length,
    minimum: sorted[0],
    maximum: sorted[sorted.length - 1],
    mean: sorted.reduce((sum, value) => sum + value / sorted.length, 0),
    median: median(sorted),
    p95NearestRank: sorted[Math.max(0, Math.ceil(0.95 * sorted.length) - 1)],
    iqrOutlierCount: sorted.filter((value) => value < q1 - fence || value > q3 + fence).length,
  };
}

function finding(severity, code, title, message, roadIds = []) {
  return { severity, code, title, message, count: roadIds.length, roadIds: roadIds.slice(0, 10) };
}

function buildQualityFindings(roads) {
  const findings = [];
  const highPressure = roads.filter((road) => road.volumeCapacityRatio >= CONGESTION_THRESHOLD);
  const overCapacity = roads.filter((road) => road.volumeCapacityRatio >= 1);
  const padded = roads.filter((road) => road.rawIdentifiers.some((value) => value !== value.trim()));
  const longDelay = roads.filter((road) => road.signalDelaySeconds > 180);
  const highSpeed = roads.filter((road) => road.speedKmh > 130);
  const dominantDelay = roads.filter((road) => {
    const estimate = road.estimatedTravelTimeMinutes;
    return estimate > 0 && (road.signalDelaySeconds / 60) / estimate >= 0.5;
  });
  const corridors = new Map();
  for (const road of roads) {
    const key = road.from + "\u0000" + road.to;
    if (!corridors.has(key)) corridors.set(key, []);
    corridors.get(key).push(road.id);
  }
  const parallel = [...corridors.values()].filter((ids) => ids.length > 1).flat();

  if (highPressure.length) findings.push(finding(
    "warning", "high_volume_capacity_ratio", "Elevated volume / capacity",
    "These links have a V/C ratio at or above 0.85. Confirm units and supplied capacity assumptions.",
    highPressure.sort((a, b) => b.volumeCapacityRatio - a.volumeCapacityRatio).map((road) => road.id),
  ));
  if (overCapacity.length) findings.push(finding(
    "warning", "supplied_volume_above_capacity", "Volume exceeds supplied capacity",
    "At least one supplied segment volume is at or above its supplied capacity; this may indicate oversaturation.",
    overCapacity.map((road) => road.id),
  ));
  if (dominantDelay.length) findings.push(finding(
    "warning", "dominant_signal_delay_share", "Signal delay dominates estimated time",
    "Fixed signal delay contributes at least half of the estimated segment time on these links.",
    dominantDelay.map((road) => road.id),
  ));
  if (padded.length) findings.push(finding(
    "warning", "padded_identifiers", "Identifiers contain outer whitespace",
    "Identifiers were trimmed for analysis. Normalize source IDs before joining external datasets.",
    padded.map((road) => road.id),
  ));
  if (parallel.length) findings.push(finding(
    "info", "parallel_directed_segments", "Parallel directed links detected",
    "Multiple records share the same directed endpoints. They may be valid parallel roads; review source IDs and geometry.",
    parallel,
  ));
  if (longDelay.length) findings.push(finding(
    "info", "large_signal_delay_value", "Large fixed signal delay",
    "Signal delay exceeds the 180-second review reference. This is a prompt, not a validity limit.",
    longDelay.map((road) => road.id),
  ));
  if (highSpeed.length) findings.push(finding(
    "info", "high_reference_speed", "Speed exceeds the review reference",
    "Speed exceeds 130 km/h. Confirm units and road-class assumptions.",
    highSpeed.map((road) => road.id),
  ));
  const infoCount = findings.filter((item) => item.severity === "info").length;
  return {
    findings,
    warningCount: findings.filter((item) => item.severity === "warning").reduce((sum, item) => sum + item.count, 0),
    errorCount: 0,
    infoCount,
  };
}

export function parseRoadCsv(csvText, options = {}) {
  if (typeof csvText !== "string") throw new TypeError("CSV content must be a string.");
  const maxRows = options.maxRows ?? MAX_ROWS;
  const source = csvText.replace(/^\uFEFF/, "");
  const physicalLines = source.split(/\r?\n/);
  let header = null;
  const roads = [];
  const roadIds = new Set();

  for (let index = 0; index < physicalLines.length; index += 1) {
    const line = physicalLines[index];
    if (line.trim() === "") continue;
    const lineNumber = index + 1;
    const fields = parseCsvLine(line, lineNumber);
    if (header === null) {
      header = fields.map((field) => field.trim());
      if (header.length !== EXPECTED_HEADERS.length ||
          header.some((column, columnIndex) => column !== EXPECTED_HEADERS[columnIndex])) {
        throw new NetworkDataError("CSV header must be exactly: " + EXPECTED_HEADERS.join(","), lineNumber);
      }
      continue;
    }
    if (fields.length !== EXPECTED_HEADERS.length) {
      throw new NetworkDataError("expected 8 columns, found " + fields.length, lineNumber);
    }
    const normalizedFields = fields.map((field) => field.trim());
    const [id, from, to] = normalizedFields;
    if (!id || !from || !to) throw new NetworkDataError("road ID and endpoint identifiers must not be empty", lineNumber);
    if (from === to) throw new NetworkDataError("a road cannot connect an intersection to itself", lineNumber);
    if (roadIds.has(id)) throw new NetworkDataError("duplicate road ID: " + id, lineNumber);
    const numeric = {};
    NUMERIC_COLUMNS.forEach((column, columnIndex) => {
      numeric[column] = parseNumber(normalizedFields[columnIndex + 3], column, lineNumber);
    });
    const road = {
      id, from, to,
      distanceKm: numeric.distance_km,
      speedKmh: numeric.speed_kmh,
      capacityVehiclesPerHour: numeric.capacity_vehicles_per_hour,
      volumeVehiclesPerHour: numeric.volume_vehicles_per_hour,
      signalDelaySeconds: numeric.signal_delay_seconds,
      volumeCapacityRatio: 0,
      estimatedTravelTimeMinutes: 0,
      rawIdentifiers: fields.slice(0, 3),
    };
    road.volumeCapacityRatio = volumeCapacityRatio(road);
    road.estimatedTravelTimeMinutes = travelTimeMinutes(road);
    roadIds.add(id);
    roads.push(road);
    if (roads.length > maxRows) {
      throw new NetworkDataError("network exceeds the browser safety limit of " + maxRows + " road rows", lineNumber);
    }
  }

  if (header === null) throw new NetworkDataError("CSV file is empty or has no header.");
  if (roads.length === 0) throw new NetworkDataError("CSV file contains no road records.");

  const intersectionIds = new Set();
  const adjacency = new Map();
  let totalSegmentVolume = 0;
  for (const road of roads) {
    intersectionIds.add(road.from);
    intersectionIds.add(road.to);
    if (!adjacency.has(road.from)) adjacency.set(road.from, []);
    if (!adjacency.has(road.to)) adjacency.set(road.to, []);
    adjacency.get(road.from).push(road);
    totalSegmentVolume = Math.min(Number.MAX_VALUE, totalSegmentVolume + road.volumeVehiclesPerHour);
  }
  for (const links of adjacency.values()) links.sort((a, b) => a.id.localeCompare(b.id));

  const ratios = roads.map((road) => road.volumeCapacityRatio);
  const travelTimes = roads.map((road) => road.estimatedTravelTimeMinutes);
  const distances = roads.map((road) => road.distanceKm);
  const speeds = roads.map((road) => road.speedKmh);
  const capacities = roads.map((road) => road.capacityVehiclesPerHour);
  const volumes = roads.map((road) => road.volumeVehiclesPerHour);
  const delays = roads.map((road) => road.signalDelaySeconds);
  const summary = {
    roadSegments: roads.length,
    intersections: intersectionIds.size,
    congestedRoadSegments: roads.filter((road) => road.volumeCapacityRatio >= CONGESTION_THRESHOLD).length,
    overCapacityRoadSegments: roads.filter((road) => road.volumeCapacityRatio >= 1).length,
    totalSegmentVolumeVehiclesPerHour: totalSegmentVolume,
    maximumVolumeCapacityRatio: Math.max(...ratios),
    averageEstimatedTravelTimeMinutes: travelTimes.reduce((sum, value) => sum + value / travelTimes.length, 0),
  };
  const profiles = {
    distanceKm: profile(distances),
    speedKmh: profile(speeds),
    capacityVehiclesPerHour: profile(capacities),
    volumeVehiclesPerHour: profile(volumes),
    volumeCapacityRatio: profile(ratios),
    signalDelaySeconds: profile(delays),
    estimatedTravelTimeMinutes: profile(travelTimes),
  };
  const quality = buildQualityFindings(roads);
  return {
    roads,
    intersectionIds: [...intersectionIds].sort((a, b) => a.localeCompare(b)),
    adjacency,
    summary,
    profiles,
    quality,
  };
}

class MinHeap {
  constructor() { this.items = []; }
  get size() { return this.items.length; }
  push(item) {
    this.items.push(item);
    let index = this.items.length - 1;
    while (index > 0) {
      const parent = Math.floor((index - 1) / 2);
      if (this.items[parent].cost <= item.cost) break;
      this.items[index] = this.items[parent];
      index = parent;
    }
    this.items[index] = item;
  }
  pop() {
    if (!this.items.length) return null;
    const first = this.items[0];
    const last = this.items.pop();
    if (this.items.length && last) {
      let index = 0;
      while (true) {
        const left = index * 2 + 1;
        const right = left + 1;
        if (left >= this.items.length) break;
        const child = right < this.items.length && this.items[right].cost < this.items[left].cost ? right : left;
        if (this.items[child].cost >= last.cost) break;
        this.items[index] = this.items[child];
        index = child;
      }
      this.items[index] = last;
    }
    return first;
  }
}

/** Dijkstra route by estimated travel time, with deterministic adjacency ordering. */
export function shortestRoute(network, origin, destination) {
  if (!network || !(network.adjacency instanceof Map)) throw new TypeError("A parsed INTON network is required.");
  if (!network.adjacency.has(origin)) throw new NetworkDataError("unknown origin intersection: " + origin);
  if (!network.adjacency.has(destination)) throw new NetworkDataError("unknown destination intersection: " + destination);
  if (origin === destination) {
    return { origin, destination, intersections: [origin], roads: [], distanceKm: 0, travelTimeMinutes: 0 };
  }

  const distances = new Map(network.intersectionIds.map((id) => [id, Infinity]));
  const previous = new Map();
  const pending = new MinHeap();
  distances.set(origin, 0);
  pending.push({ node: origin, cost: 0 });

  while (pending.size) {
    const current = pending.pop();
    if (current.cost > distances.get(current.node)) continue;
    if (current.node === destination) break;
    for (const road of network.adjacency.get(current.node)) {
      const candidate = current.cost + road.estimatedTravelTimeMinutes;
      if (candidate < distances.get(road.to)) {
        distances.set(road.to, candidate);
        previous.set(road.to, road);
        pending.push({ node: road.to, cost: candidate });
      }
    }
  }

  if (!Number.isFinite(distances.get(destination))) {
    throw new NetworkDataError("no directed route exists from '" + origin + "' to '" + destination + "'");
  }
  const pathRoads = [];
  const pathIntersections = [destination];
  let cursor = destination;
  while (cursor !== origin) {
    const road = previous.get(cursor);
    if (!road) throw new NetworkDataError("route reconstruction failed");
    pathRoads.push(road);
    cursor = road.from;
    pathIntersections.push(cursor);
  }
  pathRoads.reverse();
  pathIntersections.reverse();
  return {
    origin,
    destination,
    intersections: pathIntersections,
    roads: pathRoads,
    distanceKm: pathRoads.reduce((sum, road) => sum + road.distanceKm, 0),
    travelTimeMinutes: distances.get(destination),
  };
}

export function classifyPressure(ratio) {
  if (ratio >= 1.5) return { label: "Critical", className: "critical" };
  if (ratio >= 1) return { label: "Over capacity", className: "high" };
  if (ratio >= CONGESTION_THRESHOLD) return { label: "Review", className: "mid" };
  return { label: "Flowing", className: "low" };
}
