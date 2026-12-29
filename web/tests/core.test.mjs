import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { parseRoadCsv, shortestRoute, travelTimeMinutes, volumeCapacityRatio, classifyPressure, NetworkDataError } from "../core.mjs";

const header = "id,from,to,distance_km,speed_kmh,capacity_vehicles_per_hour,volume_vehicles_per_hour,signal_delay_seconds\n";
function csv(rows) { return header + rows; }
function road(id, from, to, distance = 1, speed = 60, capacity = 1000, volume = 0, delay = 0) {
  return [id, from, to, distance, speed, capacity, volume, delay].join(",") + "\n";
}
function parse(rows) { return parseRoadCsv(csv(rows)); }

test("loads the bundled sample network and computes its summary", () => {
  const source = readFileSync(new URL("../../examples/roads.csv", import.meta.url), "utf8");
  const network = parseRoadCsv(source);
  assert.equal(network.summary.roadSegments, 8);
  assert.equal(network.summary.intersections, 5);
  assert.equal(network.summary.congestedRoadSegments, 1);
  assert.equal(network.intersectionIds[0], "A");
  assert.equal(network.profiles.speedKmh.count, 8);
});

test("accepts a UTF-8 BOM and blank lines", () => {
  const network = parseRoadCsv("\uFEFF" + header + "\n" + road("R-1", "A", "B"));
  assert.equal(network.roads.length, 1);
});

test("supports quoted commas and escaped quotes in identifiers", () => {
  const network = parse(csv('"R,one","A,west",B,1,60,1000,100,0\n"R""two",B,C,1,60,1000,100,0\n'));
  assert.equal(network.roads[0].id, "R,one");
  assert.equal(network.roads[0].from, "A,west");
  assert.equal(network.roads[1].id, 'R"two');
});

test("rejects an incorrect or reordered schema", () => {
  assert.throws(() => parseRoadCsv("id,to,from\n"), NetworkDataError);
  assert.throws(() => parseRoadCsv(header.replace("from,to", "to,from") + road("R-1", "A", "B")), /header must be exactly/);
});

test("rejects header-only input and empty content", () => {
  assert.throws(() => parseRoadCsv(""), /empty or has no header/);
  assert.throws(() => parseRoadCsv(header), /no road records/);
});

test("rejects duplicate road IDs and self-loop roads", () => {
  assert.throws(() => parse(road("R-1", "A", "B") + road("R-1", "B", "C")), /duplicate road ID/);
  assert.throws(() => parse(road("R-2", "A", "A")), /cannot connect an intersection to itself/);
});

test("rejects malformed quoting, multiline fields and extra columns", () => {
  assert.throws(() => parse('R-1,"A"x,B,1,60,1000,0,0\n'), /unexpected character after closing quote/);
  assert.throws(() => parse('R-1,A,B,1,60,1000,0,"10\n"\n'), /multi-line CSV fields/);
  assert.throws(() => parse(road("R-1", "A", "B").trimEnd() + ",extra\n"), /expected 8 columns/);
});

test("rejects non-finite, underscore and out-of-domain numeric values", () => {
  assert.throws(() => parse("R-1,A,B,1_000,60,1000,0,0\n"), /C\+\+-compatible finite number/);
  assert.throws(() => parse("R-1,A,B,1,60,1000,NaN,0\n"), /C\+\+-compatible finite number/);
  assert.throws(() => parse("R-1,A,B,0,60,1000,0,0\n"), /greater than zero/);
  assert.throws(() => parse("R-1,A,B,1,60,1000,-1,0\n"), /must not be negative/);
});

test("rejects a network above the configured browser row limit", () => {
  assert.throws(() => parseRoadCsv(csv(road("R-1", "A", "B") + road("R-2", "B", "C")), { maxRows: 1 }), /safety limit/);
});

test("detects derived travel-time overflow even when raw values are finite", () => {
  assert.throws(() => parse("R-HUGE,A,B,1e308,1e-300,1,0,0\n"), /non-finite estimated travel time/);
});

test("calculates the same free-flow and BPR-style travel-time formula", () => {
  const base = parse(road("R-1", "A", "B", 1, 60, 1000, 0, 0)).roads[0];
  assert.equal(travelTimeMinutes(base), 1);
  const loaded = parse(road("R-2", "A", "B", 1, 60, 1000, 1000, 0)).roads[0];
  assert.equal(travelTimeMinutes(loaded), 1.15);
  assert.equal(volumeCapacityRatio(loaded), 1);
});

test("flags high-pressure, parallel and source-data review prompts", () => {
  const network = parse(
    road("R-1", "A", "B", 1, 140, 100, 150, 240) +
    road("R-2", "A", "B", 1.2, 60, 1000, 100, 10)
  );
  const codes = new Set(network.quality.findings.map((item) => item.code));
  assert.ok(codes.has("high_volume_capacity_ratio"));
  assert.ok(codes.has("supplied_volume_above_capacity"));
  assert.ok(codes.has("parallel_directed_segments"));
  assert.ok(codes.has("large_signal_delay_value"));
  assert.ok(codes.has("high_reference_speed"));
  assert.ok(codes.has("dominant_signal_delay_share"));
});

test("retains raw identifiers for whitespace quality warnings", () => {
  const network = parse(" R-1 , A ,B,1,60,1000,100,0\n");
  assert.ok(network.quality.findings.some((item) => item.code === "padded_identifiers"));
});

test("Dijkstra avoids a heavily congested direct road", () => {
  const network = parse(
    road("R-AB", "A", "B", 1, 60, 100, 500) +
    road("R-AC", "A", "C", 2, 60, 1000, 0) +
    road("R-CB", "C", "B", 0.5, 60, 1000, 0)
  );
  const route = shortestRoute(network, "A", "B");
  assert.deepEqual(route.intersections, ["A", "C", "B"]);
  assert.deepEqual(route.roads.map((item) => item.id), ["R-AC", "R-CB"]);
  assert.equal(route.distanceKm, 2.5);
  assert.ok(route.travelTimeMinutes < network.roads[0].estimatedTravelTimeMinutes);
});

test("handles same-origin routes and reports unknown or unreachable destinations", () => {
  const network = parse(road("R-1", "A", "B"));
  const zero = shortestRoute(network, "A", "A");
  assert.deepEqual(zero.intersections, ["A"]);
  assert.equal(zero.travelTimeMinutes, 0);
  assert.throws(() => shortestRoute(network, "X", "B"), /unknown origin/);
  assert.throws(() => shortestRoute(network, "B", "A"), /no directed route/);
});

test("classifies V/C pressure bands consistently", () => {
  assert.equal(classifyPressure(0.2).className, "low");
  assert.equal(classifyPressure(0.9).className, "mid");
  assert.equal(classifyPressure(1.2).className, "high");
  assert.equal(classifyPressure(1.7).className, "critical");
});
