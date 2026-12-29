import {
  classifyPressure,
  parseRoadCsv,
  shortestRoute,
} from "./core.mjs";

const state = {
  network: null,
  filename: "",
  currentView: "overview",
  tableSearch: "",
  tableSort: "ratio",
  lastRoute: null,
  theme: "light",
};

const byId = (id) => document.getElementById(id);
const numberFormat = new Intl.NumberFormat(undefined, { maximumFractionDigits: 0 });
const decimalFormat = new Intl.NumberFormat(undefined, { maximumFractionDigits: 2 });
const svgNamespace = "http://www.w3.org/2000/svg";

function formatNumber(value) {
  return numberFormat.format(value);
}
function formatDecimal(value, digits = 2) {
  return new Intl.NumberFormat(undefined, { maximumFractionDigits: digits, minimumFractionDigits: digits }).format(value);
}
function formatMinutes(value) {
  return formatDecimal(value) + " min";
}
function makeElement(tag, className, text) {
  const element = document.createElement(tag);
  if (className) element.className = className;
  if (text !== undefined) element.textContent = String(text);
  return element;
}
function appendText(parent, tag, className, text) {
  const element = makeElement(tag, className, text);
  parent.append(element);
  return element;
}
function makeSvg(tag, attributes = {}) {
  const element = document.createElementNS(svgNamespace, tag);
  for (const [name, value] of Object.entries(attributes)) element.setAttribute(name, String(value));
  return element;
}
function showToast(message, kind = "success") {
  const region = byId("toast-region");
  const toast = makeElement("div", "toast" + (kind === "success" ? "" : " " + kind), message);
  region.append(toast);
  window.setTimeout(() => toast.remove(), 4200);
}
function setTheme(theme) {
  state.theme = theme === "dark" ? "dark" : "light";
  document.documentElement.dataset.theme = state.theme;
  try { localStorage.setItem("inton-theme", state.theme); } catch { /* Theme preference is optional. */ }
  const label = byId("theme-label");
  const nextLabel = state.theme === "dark" ? "Light appearance" : "Dark appearance";
  if (label) label.textContent = nextLabel;
  const themeButton = byId("theme-toggle");
  if (themeButton) themeButton.setAttribute("aria-label", "Switch to " + (state.theme === "dark" ? "light" : "dark") + " theme");
  const topbarButton = byId("topbar-theme-toggle");
  if (topbarButton) topbarButton.setAttribute("aria-label", "Switch to " + (state.theme === "dark" ? "light" : "dark") + " theme");
}
function toggleTheme() {
  setTheme(state.theme === "dark" ? "light" : "dark");
}
function closeMobileNav() {
  byId("sidebar").classList.remove("is-open");
  byId("mobile-scrim").classList.remove("is-visible");
  byId("mobile-nav-toggle").setAttribute("aria-expanded", "false");
}
function setView(view) {
  const allowed = new Set(["overview", "network", "routes", "quality"]);
  if (!allowed.has(view)) return;
  state.currentView = view;
  document.querySelectorAll(".view").forEach((section) => {
    section.classList.toggle("active", section.id === "view-" + view);
  });
  document.querySelectorAll("[data-view-target]").forEach((button) => {
    const active = button.dataset.viewTarget === view;
    button.classList.toggle("active", active);
    if (active) button.setAttribute("aria-current", "page");
    else button.removeAttribute("aria-current");
  });
  const titles = { overview: "Overview", network: "Network explorer", routes: "Route planner", quality: "Data quality" };
  byId("breadcrumb-current").textContent = titles[view];
  closeMobileNav();
}
function setSourceStatus(ready, filename = "") {
  byId("source-indicator").classList.toggle("is-ready", ready);
  byId("source-state").textContent = ready ? "Dataset loaded" : "No dataset loaded";
  byId("dataset-label").textContent = ready ? filename : "Choose a road network";
  byId("dataset-meta").textContent = ready ? formatNumber(state.network.roads.length) + " road segments · CSV" : "CSV · 8 required columns";
  const status = ready ? "SNAPSHOT READY" : "AWAITING DATASET";
  ["snapshot-label", "network-snapshot-label", "routes-snapshot-label", "quality-snapshot-label"].forEach((id) => {
    byId(id).textContent = status;
  });
}
function loadNetwork(csvText, filename) {
  const network = parseRoadCsv(csvText);
  state.network = network;
  state.filename = filename || "Imported network";
  state.lastRoute = null;
  setSourceStatus(true, state.filename);
  byId("empty-state").classList.add("is-hidden");
  byId("dashboard-content").classList.remove("is-hidden");
  renderAll();
  setView(state.currentView);
}
function renderAll() {
  if (!state.network) return;
  renderMetrics();
  renderTopology();
  renderPressurePoints();
  renderQualitySummary();
  renderQualityPage();
  renderSelects();
  renderSegments();
  renderNetworkProfile();
}
function renderMetrics() {
  const summary = state.network.summary;
  byId("metric-roads").textContent = formatNumber(summary.roadSegments);
  byId("metric-intersections").textContent = formatNumber(summary.intersections);
  byId("metric-congested").textContent = formatNumber(summary.congestedRoadSegments);
  const volume = summary.totalSegmentVolumeVehiclesPerHour;
  byId("metric-volume").textContent = volume >= 1e9 ? (volume / 1e9).toFixed(2) + "B" : volume >= 1e6 ? (volume / 1e6).toFixed(2) + "M" : formatNumber(volume);
}
function renderTopology() {
  const svg = byId("topology-svg");
  svg.replaceChildren();
  const roads = state.network.roads;
  const degrees = new Map(state.network.intersectionIds.map((id) => [id, 0]));
  for (const road of roads) {
    degrees.set(road.from, (degrees.get(road.from) || 0) + 1);
    degrees.set(road.to, (degrees.get(road.to) || 0) + 1);
  }
  const nodes = [...state.network.intersectionIds]
    .sort((a, b) => (degrees.get(b) - degrees.get(a)) || a.localeCompare(b))
    .slice(0, 24)
    .sort((a, b) => a.localeCompare(b));
  const shown = new Set(nodes);
  const centerX = 310;
  const centerY = 137;
  const radius = nodes.length <= 5 ? 80 : nodes.length <= 12 ? 105 : 116;
  const positions = new Map();
  nodes.forEach((id, index) => {
    const angle = (Math.PI * 2 * index / Math.max(nodes.length, 1)) - Math.PI / 2;
    positions.set(id, {
      x: centerX + Math.cos(angle) * radius,
      y: centerY + Math.sin(angle) * radius * 0.82,
    });
  });
  const edgeLayer = makeSvg("g", { "stroke-linecap": "round", fill: "none" });
  const edges = [...roads]
    .filter((road) => shown.has(road.from) && shown.has(road.to))
    .sort((a, b) => b.volumeCapacityRatio - a.volumeCapacityRatio)
    .slice(0, 64);
  for (const road of edges) {
    const from = positions.get(road.from);
    const to = positions.get(road.to);
    const color = road.volumeCapacityRatio >= 1 ? "#e77e6c" : road.volumeCapacityRatio >= 0.85 ? "#e5aa63" : "#54c8b5";
    edgeLayer.append(makeSvg("line", {
      x1: from.x, y1: from.y, x2: to.x, y2: to.y,
      stroke: color,
      "stroke-width": 1.5 + Math.min(road.volumeCapacityRatio, 2) * 1.1,
      opacity: 0.7,
    }));
  }
  svg.append(edgeLayer);
  const nodeLayer = makeSvg("g");
  for (const id of nodes) {
    const point = positions.get(id);
    const group = makeSvg("g");
    const circle = makeSvg("circle", {
      cx: point.x, cy: point.y, r: 13,
      fill: "#fff", stroke: "#658fe8", "stroke-width": 2.5,
    });
    const core = makeSvg("circle", { cx: point.x, cy: point.y, r: 4, fill: "#658fe8" });
    const label = makeSvg("text", {
      x: point.x, y: point.y + 28, "text-anchor": "middle",
      fill: "var(--ink-soft)", "font-size": 10, "font-weight": 700,
    });
    label.textContent = id.length > 13 ? id.slice(0, 12) + "…" : id;
    const title = makeSvg("title");
    title.textContent = id + " · " + degrees.get(id) + " connected road ends";
    group.append(circle, core, label, title);
    nodeLayer.append(group);
  }
  svg.append(nodeLayer);
  if (state.network.intersectionIds.length > nodes.length) {
    const note = makeSvg("text", { x: 604, y: 288, "text-anchor": "end", fill: "var(--muted)", "font-size": 8 });
    note.textContent = "Showing " + nodes.length + " highest-degree nodes of " + state.network.intersectionIds.length;
    svg.append(note);
  }
  if (!edges.length) {
    const label = makeSvg("text", { x: 310, y: 150, "text-anchor": "middle", fill: "var(--muted)", "font-size": 11 });
    label.textContent = "No visible connections";
    svg.append(label);
  }
}
function renderPressurePoints() {
  const list = byId("pressure-list");
  list.replaceChildren();
  const highest = [...state.network.roads]
    .sort((a, b) => b.volumeCapacityRatio - a.volumeCapacityRatio)
    .slice(0, 5);
  if (!highest.length) {
    list.append(makeElement("p", "pressure-empty", "No road segments to display."));
    return;
  }
  const maxRatio = Math.max(1, ...highest.map((road) => road.volumeCapacityRatio));
  for (const road of highest) {
    const row = makeElement("div", "pressure-item");
    const top = makeElement("div", "pressure-item-top");
    const name = makeElement("div", "pressure-road");
    appendText(name, "strong", "", road.id);
    appendText(name, "small", "", road.from + " → " + road.to);
    appendText(top, "div", "", "");
    top.replaceChildren(name, makeElement("span", "pressure-value", road.volumeCapacityRatio.toFixed(2) + "×"));
    const track = makeElement("div", "pressure-track");
    const fill = makeElement("i");
    fill.style.width = (Math.max(0, Math.min(100, (road.volumeCapacityRatio / maxRatio) * 100))) + "%";
    fill.style.background = road.volumeCapacityRatio >= 1 ? "linear-gradient(90deg,#e9ac69,#e77972)" : "linear-gradient(90deg,#54cfba,#e7b26e)";
    track.append(fill);
    row.append(top, track);
    list.append(row);
  }
}
function setSelectOptions(select, ids, placeholder) {
  const previous = select.value;
  select.replaceChildren();
  const first = makeElement("option", "", placeholder);
  first.value = "";
  select.append(first);
  for (const id of ids) {
    const option = makeElement("option", "", id);
    option.value = id;
    select.append(option);
  }
  select.disabled = ids.length < 1;
  if (ids.includes(previous)) select.value = previous;
}
function renderSelects() {
  const ids = state.network.intersectionIds;
  setSelectOptions(byId("route-origin"), ids, "Select origin");
  setSelectOptions(byId("route-destination"), ids, "Select destination");
  setSelectOptions(byId("quick-origin"), ids, "Select origin");
  setSelectOptions(byId("quick-destination"), ids, "Select destination");
  byId("route-submit").disabled = ids.length < 2;
  byId("quick-route-submit").disabled = ids.length < 2;
  if (ids.length > 1) {
    if (!byId("quick-origin").value) byId("quick-origin").value = ids[0];
    if (!byId("quick-destination").value) byId("quick-destination").value = ids[ids.length - 1];
    if (!byId("route-origin").value) byId("route-origin").value = ids[0];
    if (!byId("route-destination").value) byId("route-destination").value = ids[ids.length - 1];
  }
}
function createMetricCell(label, value) {
  const cell = makeElement("div");
  appendText(cell, "span", "", label);
  appendText(cell, "strong", "", value);
  return cell;
}
function renderNetworkProfile() {
  const profile = byId("network-profile");
  profile.replaceChildren(
    createMetricCell("Average speed", formatDecimal(state.network.profiles.speedKmh.mean) + " km/h"),
    createMetricCell("Median V/C", state.network.profiles.volumeCapacityRatio.median.toFixed(2)),
    createMetricCell("Average delay", formatDecimal(state.network.profiles.signalDelaySeconds.mean) + " sec"),
  );
}
function renderSegments() {
  if (!state.network) return;
  const body = byId("segment-table-body");
  body.replaceChildren();
  const query = state.tableSearch.trim().toLocaleLowerCase();
  const roads = state.network.roads.filter((road) => {
    if (!query) return true;
    return road.id.toLocaleLowerCase().includes(query) ||
      road.from.toLocaleLowerCase().includes(query) ||
      road.to.toLocaleLowerCase().includes(query);
  });
  const sorters = {
    ratio: (a, b) => b.volumeCapacityRatio - a.volumeCapacityRatio || a.id.localeCompare(b.id),
    time: (a, b) => b.estimatedTravelTimeMinutes - a.estimatedTravelTimeMinutes || a.id.localeCompare(b.id),
    volume: (a, b) => b.volumeVehiclesPerHour - a.volumeVehiclesPerHour || a.id.localeCompare(b.id),
    id: (a, b) => a.id.localeCompare(b.id),
  };
  roads.sort(sorters[state.tableSort] || sorters.ratio);
  const page = roads.slice(0, 200);
  if (!page.length) {
    const tr = makeElement("tr");
    const td = makeElement("td", "table-empty", "No road segments match your search.");
    td.colSpan = 8;
    tr.append(td);
    body.append(tr);
  }
  for (const road of page) {
    const tr = makeElement("tr");
    const pressure = classifyPressure(road.volumeCapacityRatio);
    const values = [
      road.id,
      road.from + " → " + road.to,
      formatDecimal(road.distanceKm) + " km",
      formatDecimal(road.speedKmh) + " km/h",
      formatNumber(road.volumeVehiclesPerHour) + " / " + formatNumber(road.capacityVehiclesPerHour),
      road.volumeCapacityRatio.toFixed(2),
      formatMinutes(road.estimatedTravelTimeMinutes),
      pressure.label,
    ];
    values.forEach((value, index) => {
      const td = makeElement("td");
      if (index === 5) {
        td.append(makeElement("span", "vc-pill vc-" + pressure.className, value));
      } else if (index === 7) {
        td.append(makeElement("span", "status-pill status-" + (pressure.className === "low" ? "flow" : pressure.className === "mid" ? "review" : "over"), value));
      } else {
        td.textContent = value;
      }
      tr.append(td);
    });
    body.append(tr);
  }
  byId("segment-count").textContent = formatNumber(roads.length) + (roads.length === 1 ? " segment" : " segments");
  byId("table-range").textContent = roads.length > 200
    ? "Showing first 200 of " + formatNumber(roads.length) + " · refine your search"
    : "Showing " + formatNumber(page.length) + " of " + formatNumber(roads.length);
}
function renderQualitySummary() {
  const quality = state.network.quality;
  const rows = [
    ["CSV schema", "Valid", "status-good"],
    ["Numeric checks", "Passed", "status-good"],
    ["Review prompts", formatNumber(quality.warningCount), quality.warningCount ? "status-warn" : "status-good"],
  ];
  const container = byId("quality-summary");
  container.replaceChildren();
  for (const [label, value, status] of rows) {
    const row = makeElement("div", "quality-summary-row");
    appendText(row, "span", "", label);
    appendText(row, "strong", status, value);
    container.append(row);
  }
}
function renderQualityPage() {
  const quality = state.network.quality;
  byId("quality-schema-status").replaceChildren(
    makeElement("span", "status-ring", "✓"),
    makeElement("strong", "", "Schema validated"),
  );
  byId("quality-schema-copy").textContent =
    state.network.roads.length + " road records passed the browser CSV schema and numeric checks.";
  const columns = byId("schema-columns");
  columns.replaceChildren();
  ["id", "from", "to", "distance_km", "speed_kmh", "capacity", "volume", "signal_delay"].forEach((name) => {
    columns.append(makeElement("span", "schema-chip", name));
  });
  byId("quality-warning-count").textContent = formatNumber(quality.warningCount);
  byId("quality-error-count").textContent = formatNumber(quality.errorCount);
  byId("quality-info-count").textContent = formatNumber(quality.infoCount);
  const list = byId("finding-list");
  list.replaceChildren();
  if (!quality.findings.length) {
    list.append(makeElement("div", "finding-empty", "No review prompts were triggered by the current checks."));
    return;
  }
  for (const item of quality.findings) {
    const row = makeElement("div", "finding-row");
    appendText(row, "span", "finding-severity " + item.severity, item.severity.toUpperCase());
    const content = makeElement("div", "finding-content");
    appendText(content, "strong", "", item.title);
    appendText(content, "p", "", item.message + (item.roadIds.length ? " Example road IDs: " + item.roadIds.join(", ") : ""));
    row.append(content);
    appendText(row, "span", "finding-count", formatNumber(item.count));
    list.append(row);
  }
}
function calculateAndRenderRoute(origin, destination, quick = false) {
  try {
    const route = shortestRoute(state.network, origin, destination);
    state.lastRoute = route;
    if (quick) {
      const result = byId("quick-route-result");
      result.classList.add("is-result");
      result.replaceChildren();
      const main = makeElement("div", "quick-result-main");
      appendText(main, "strong", "", route.intersections.join(" → "));
      appendText(main, "span", "", formatMinutes(route.travelTimeMinutes));
      result.append(main);
      appendText(result, "div", "quick-result-path", formatDecimal(route.distanceKm) + " km · " + route.roads.length + " road segments");
      renderRouteResult(route);
      setView("routes");
    } else {
      renderRouteResult(route);
    }
    return route;
  } catch (error) {
    showToast(error.message, "error");
    return null;
  }
}
function renderRouteResult(route) {
  byId("route-empty").classList.add("is-hidden");
  byId("route-result-content").classList.remove("is-hidden");
  byId("route-result-title").textContent = route.origin + " to " + route.destination;
  byId("route-time").textContent = formatMinutes(route.travelTimeMinutes);
  byId("route-distance").textContent = formatDecimal(route.distanceKm) + " km";
  byId("route-legs").textContent = formatNumber(route.roads.length);
  const steps = byId("journey-steps");
  steps.replaceChildren();
  route.intersections.forEach((intersection, index) => {
    const item = makeElement("li");
    item.append(makeElement("span", "journey-node", index === 0 ? "A" : index === route.intersections.length - 1 ? "B" : String(index)));
    const place = makeElement("div", "journey-place");
    appendText(place, "strong", "", intersection);
    if (index === 0) {
      appendText(place, "small", "", "Journey origin");
    } else {
      const road = route.roads[index - 1];
      appendText(place, "small", "", road.id + " · " + formatDecimal(road.distanceKm) + " km");
    }
    item.append(place);
    appendText(item, "span", "journey-time", index === 0 ? "START" : index === route.intersections.length - 1 ? "END" : formatMinutes(route.roads[index - 1].estimatedTravelTimeMinutes));
    steps.append(item);
  });
}
async function copyRouteSummary() {
  if (!state.lastRoute) return;
  const route = state.lastRoute;
  const text = [
    "INTON estimated route: " + route.origin + " to " + route.destination,
    "Intersections: " + route.intersections.join(" -> "),
    "Roads: " + route.roads.map((road) => road.id).join(", "),
    "Distance: " + formatDecimal(route.distanceKm) + " km",
    "Estimated travel time: " + formatMinutes(route.travelTimeMinutes),
    "Static snapshot estimate; not live navigation advice.",
  ].join("\n");
  try {
    await navigator.clipboard.writeText(text);
    showToast("Route summary copied.");
  } catch {
    showToast("Clipboard access is unavailable in this browser.", "warning");
  }
}
async function importSelectedFile(file) {
  if (!file) return;
  if (!/\.csv$/i.test(file.name) && file.type !== "text/csv") {
    showToast("Choose a .csv road-network file.", "error");
    return;
  }
  if (file.size > 10 * 1024 * 1024) {
    showToast("The browser dashboard accepts CSV files up to 10 MB.", "error");
    return;
  }
  try {
    const content = await file.text();
    loadNetwork(content, file.name);
    showToast("Loaded " + file.name + " · " + formatNumber(state.network.roads.length) + " road segments.");
  } catch (error) {
    showToast(error.message || "Unable to read this CSV file.", "error");
  }
  byId("file-input").value = "";
}
async function loadSample() {
  try {
    const response = await fetch("../examples/roads.csv", { cache: "no-store" });
    if (!response.ok) throw new Error("The sample CSV could not be loaded.");
    const content = await response.text();
    loadNetwork(content, "roads.csv · bundled sample");
    showToast("Synthetic sample network loaded.");
  } catch (error) {
    showToast(error.message + " Run the local web server from the repository root.", "error");
  }
}
function bindEvents() {
  document.querySelectorAll("[data-view-target]").forEach((button) => {
    button.addEventListener("click", () => setView(button.dataset.viewTarget));
  });
  document.querySelectorAll("[data-go-view]").forEach((button) => {
    button.addEventListener("click", () => setView(button.dataset.goView));
  });
  document.querySelectorAll("[data-open-import]").forEach((button) => {
    button.addEventListener("click", () => byId("file-input").click());
  });
  byId("sample-data-button").addEventListener("click", loadSample);
  byId("empty-sample-button").addEventListener("click", loadSample);
  byId("file-input").addEventListener("change", (event) => importSelectedFile(event.target.files?.[0]));
  byId("theme-toggle").addEventListener("click", toggleTheme);
  byId("topbar-theme-toggle").addEventListener("click", toggleTheme);
  byId("mobile-nav-toggle").addEventListener("click", () => {
    const open = byId("sidebar").classList.toggle("is-open");
    byId("mobile-scrim").classList.toggle("is-visible", open);
    byId("mobile-nav-toggle").setAttribute("aria-expanded", String(open));
  });
  byId("mobile-scrim").addEventListener("click", closeMobileNav);
  document.addEventListener("keydown", (event) => {
    if (event.key === "Escape") closeMobileNav();
  });
  byId("segment-search").addEventListener("input", (event) => {
    state.tableSearch = event.target.value;
    renderSegments();
  });
  byId("segment-sort").addEventListener("change", (event) => {
    state.tableSort = event.target.value;
    renderSegments();
  });
  byId("quick-route-form").addEventListener("submit", (event) => {
    event.preventDefault();
    calculateAndRenderRoute(byId("quick-origin").value, byId("quick-destination").value, true);
  });
  byId("route-form").addEventListener("submit", (event) => {
    event.preventDefault();
    if (state.network) calculateAndRenderRoute(byId("route-origin").value, byId("route-destination").value);
  });
  byId("copy-route-button").addEventListener("click", copyRouteSummary);
  const main = document.querySelector(".main-content");
  main.addEventListener("dragover", (event) => {
    if (event.dataTransfer?.types.includes("Files")) {
      event.preventDefault();
      main.classList.add("is-file-dragging");
    }
  });
  main.addEventListener("dragleave", (event) => {
    if (!main.contains(event.relatedTarget)) main.classList.remove("is-file-dragging");
  });
  main.addEventListener("drop", (event) => {
    if (!event.dataTransfer?.files?.length) return;
    event.preventDefault();
    main.classList.remove("is-file-dragging");
    importSelectedFile(event.dataTransfer.files[0]);
  });
}
function initialize() {
  try {
    const savedTheme = localStorage.getItem("inton-theme");
    if (savedTheme) state.theme = savedTheme;
  } catch { /* Use the default theme when storage is unavailable. */ }
  setTheme(state.theme);
  bindEvents();
  setSourceStatus(false);
}
initialize();
