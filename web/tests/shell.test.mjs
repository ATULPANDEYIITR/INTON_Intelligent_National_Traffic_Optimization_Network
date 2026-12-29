import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const html = readFileSync(new URL("../index.html", import.meta.url), "utf8");
const css = readFileSync(new URL("../styles.css", import.meta.url), "utf8");

test("dashboard includes accessible navigation and all four views", () => {
  assert.match(html, /aria-label="Primary navigation"/);
  for (const id of ["view-overview", "view-network", "view-routes", "view-quality"]) {
    assert.ok(html.includes('id="' + id + '"'), "missing " + id);
  }
  assert.match(html, /aria-current="page"/);
  assert.match(html, /aria-live="polite"/);
});

test("dashboard exposes local CSV import and clear synthetic-data language", () => {
  assert.match(html, /type="file" accept="\.csv,text\/csv"/);
  assert.match(html, /Your CSV stays in this browser/);
  assert.match(html, /NOT A LIVE TRAFFIC SERVICE/);
  assert.match(html, /synthetic sample/);
  assert.equal(html.includes("fonts.googleapis.com"), false, "dashboard should not require remote font services");
  assert.equal(html.includes("cdn.jsdelivr.net"), false, "dashboard should not require a third-party CDN");
});

test("dashboard includes responsive and reduced-motion styling", () => {
  assert.match(css, /@media \(max-width: 900px\)/);
  assert.match(css, /@media \(max-width: 620px\)/);
  assert.match(css, /prefers-reduced-motion: reduce/);
  assert.match(css, /:root\[data-theme="dark"\]/);
});
