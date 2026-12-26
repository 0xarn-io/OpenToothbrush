// Printability check on the exported STL files, which are already turned to their print direction.
//   node dfm.mjs [--in DIR] [part ...]
// For each part: size, how much of it touches the bed, walls thinner than two 0.4 mm lines,
// and every downward face steeper than 45 degrees with how far it reaches past the layer below.
import { readFileSync, readdirSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const args = process.argv.slice(2), at = args.indexOf("--in");
const dir = at >= 0 ? resolve(args.splice(at, 2)[1]) : dirname(fileURLToPath(import.meta.url));
const names = args.length ? args : readdirSync(join(dir, "stl")).map((f) => f.replace(".stl", "")).filter((n) => !/^(first-print|resin-)/.test(n));
const LAYER = 0.2, THIN = 0.8, STEEP = Math.cos(Math.PI / 4) + 0.01;
const sub = (a, b) => [a[0] - b[0], a[1] - b[1], a[2] - b[2]];
const cross = (a, b) => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const key = (p) => p.map((c) => Math.round(c * 1000)).join();

function load(name) {
  const b = readFileSync(join(dir, "stl", `${name}.stl`)), tris = [];
  for (let i = 0, n = b.readUInt32LE(80); i < n; i++) {
    const v = [0, 1, 2].map((k) => [0, 4, 8].map((o) => b.readFloatLE(84 + i * 50 + 12 + k * 12 + o)));
    const c = cross(sub(v[1], v[0]), sub(v[2], v[0])), l = Math.hypot(...c);
    if (l > 1e-9) tris.push({ v, n: c.map((x) => x / l), area: l / 2 });
  }
  const low = Math.min(...tris.map((t) => Math.min(t.v[0][2], t.v[1][2], t.v[2][2])));
  for (const t of tris) for (const p of t.v) p[2] -= low;
  return tris;
}
// Vertical-ray inside test, with the triangles sorted into 1 mm columns.
function solidTest(tris) {
  const cols = new Map();
  for (const t of tris) {
    if (Math.abs(t.n[2]) < 1e-6) continue;
    const xs = t.v.map((p) => p[0]), ys = t.v.map((p) => p[1]);
    for (let x = Math.floor(Math.min(...xs)); x <= Math.max(...xs); x++) for (let y = Math.floor(Math.min(...ys)); y <= Math.max(...ys); y++) {
      const k = `${x},${y}`; if (!cols.has(k)) cols.set(k, []); cols.get(k).push(t);
    }
  }
  return (px, py, pz) => {
    const x = px + 1.3e-4, y = py + 2.7e-4; let inside = false;
    for (const { v: [a, b, c], n } of cols.get(`${Math.floor(x)},${Math.floor(y)}`) ?? []) {
      const s = (p, q) => (q[0] - p[0]) * (y - p[1]) - (q[1] - p[1]) * (x - p[0]);
      const u = s(a, b), v = s(b, c), w = s(c, a);
      if ((u < 0 || v < 0 || w < 0) && (u > 0 || v > 0 || w > 0)) continue;
      if (a[2] - ((x - a[0]) * n[0] + (y - a[1]) * n[1]) / n[2] > pz) inside = !inside;
    }
    return inside;
  };
}
// Points spread evenly over a triangle.
function spread(t, per) {
  const n = Math.max(1, Math.ceil(Math.sqrt(t.area / per))), out = [];
  for (let i = 0; i < n; i++) for (let j = 0; j < n - i; j++) {
    const u = (i + 1 / 3) / n, w = (j + 1 / 3) / n;
    out.push([0, 1, 2].map((k) => t.v[0][k] + u * (t.v[1][k] - t.v[0][k]) + w * (t.v[2][k] - t.v[0][k])));
  }
  return out;
}
function groups(items, near) {
  const left = new Set(items), out = [];
  while (left.size) {
    const g = [left.values().next().value]; left.delete(g[0]);
    for (let i = 0; i < g.length; i++) for (const o of left) if (near(g[i], o)) { g.push(o); left.delete(o); }
    out.push(g);
  }
  return out;
}
const span = (pts, k) => [Math.min(...pts.map((p) => p[k])), Math.max(...pts.map((p) => p[k]))];
const where = (pts) => ["x", "y", "z"].map((n, k) => `${n} ${span(pts, k).map((c) => c.toFixed(1)).join("..")}`).join(", ");

function thinWalls(tris) {
  const cell = 2, grid = new Map();
  for (const t of tris) {
    const r = [0, 1, 2].map((k) => span(t.v, k).map((c) => Math.floor(c / cell)));
    for (let x = r[0][0]; x <= r[0][1]; x++) for (let y = r[1][0]; y <= r[1][1]; y++) for (let z = r[2][0]; z <= r[2][1]; z++) {
      const k = `${x},${y},${z}`; if (!grid.has(k)) grid.set(k, []); grid.get(k).push(t);
    }
  }
  const found = [];
  for (const t of tris) for (const p of spread(t, 0.4)) {
    const end = p.map((c, k) => c - t.n[k] * THIN), seen = new Set(); let best = Infinity;
    for (const q of [p, end]) for (const o of grid.get(q.map((c) => Math.floor(c / cell)).join()) ?? []) {
      if (o === t || seen.has(o)) continue; seen.add(o);
      if (dot(o.n, t.n) > -0.94) continue; // only walls with two nearly parallel sides, not edges
      const d = dot(sub(p, o.v[0]), o.n) / dot(t.n, o.n);
      if (d <= 0.02 || d >= THIN - 0.01 || d >= best) continue;
      const h = p.map((c, k) => c - t.n[k] * d);
      if ([0, 1, 2].every((k) => dot(cross(sub(o.v[(k + 1) % 3], o.v[k]), sub(h, o.v[k])), o.n) >= -1e-6)) best = d;
    }
    if (best < Infinity) found.push({ p, d: best, flat: Math.abs(t.n[2]) > 0.9 });
  }
  return groups(found, (a, b) => Math.hypot(...sub(a.p, b.p)) < 1.5).filter((g) => g.length > 3)
    .map((g) => ({ d: Math.min(...g.map((f) => f.d)), flat: g[0].flat, pts: g.map((f) => f.p) }));
}

function overhangs(tris, solid) {
  const steep = tris.filter((t) => t.n[2] < -STEEP && t.v.reduce((s, p) => s + p[2], 0) / 3 > LAYER);
  const byPoint = new Map();
  for (const t of steep) for (const p of t.v) { const k = key(p); if (!byPoint.has(k)) byPoint.set(k, []); byPoint.get(k).push(t); }
  const seen = new Set(), out = [];
  for (const first of steep) {
    if (seen.has(first)) continue;
    const g = [first]; seen.add(first);
    for (let i = 0; i < g.length; i++) for (const p of g[i].v) for (const o of byPoint.get(key(p))) if (!seen.has(o)) { seen.add(o); g.push(o); }
    // Distance from each point to the nearest material one layer down.
    let reach = 0;
    for (const p of g.flatMap((t) => spread(t, 1))) {
      let r = 0; const z = p[2] - LAYER / 2;
      search: for (; r < 20; r += 0.2) for (let a = 0, n = Math.max(1, Math.ceil(r * 16)); a < n; a++)
        if (solid(p[0] + r * Math.cos(2 * Math.PI * a / n), p[1] + r * Math.sin(2 * Math.PI * a / n), z)) break search;
      reach = Math.max(reach, r);
    }
    out.push({ reach, area: g.reduce((s, t) => s + t.area, 0), pts: g.flatMap((t) => t.v) });
  }
  return out.filter((o) => o.reach > 0.6 && o.area > 0.5).sort((a, b) => b.reach - a.reach);
}

for (const name of names) {
  const tris = load(name), all = tris.flatMap((t) => t.v), solid = solidTest(tris);
  const bed = tris.filter((t) => t.n[2] < -0.99 && t.v[0][2] < 0.01).reduce((s, t) => s + t.area, 0);
  console.log(`\n${name}: ${[0, 1, 2].map((k) => (span2(all, k)).toFixed(1)).join(" x ")} mm, ${bed.toFixed(0)} mm2 on the bed`);
  for (const o of overhangs(tris, solid)) console.log(`  overhang reaches ${o.reach.toFixed(1)} mm, ${o.area.toFixed(0)} mm2, ${where(o.pts)}`);
  for (const w of thinWalls(tris)) console.log(`  thin ${w.flat ? "floor" : "wall"} ${w.d.toFixed(2)} mm, ${where(w.pts)}`);
}
function span2(pts, k) { let lo = Infinity, hi = -Infinity; for (const p of pts) { lo = Math.min(lo, p[k]); hi = Math.max(hi, p[k]); } return hi - lo; }
