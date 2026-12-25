// Checks the built design against numbers worked out by hand from the brief.
//   node build.mjs && node check.mjs [--in DIR]
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { prints, solidcraft } from "./build.mjs";

const here = dirname(fileURLToPath(import.meta.url));
const at = process.argv.indexOf("--in");
const dir = at > 0 ? resolve(process.argv[at + 1]) : here;
const run = async (file, commands) => {
  const all = JSON.parse(await solidcraft(["run", "-", "--in", join(dir, "design", `${file}.sc`), "--quiet", "--results"], JSON.stringify({ commands })));
  return (all.results ?? all).map((r) => r.result ?? r);
};
let failed = 0;
const check = (ok, what) => { if (!ok) failed++; console.log(`${ok ? "pass" : "FAIL"}  ${what}`); };
const bodiesWanted = { "handle-a": 19, "handle-b": 15, dock: 5, "charger-ring": 1, "bench-rig": 11, "metal-parts": 3, "fit-tests": 3, "mould-a": 2, "mould-b": 2, "gauge-a": 5, "gauge-b": 9 };
// Silicone is modelled unstretched, so it overlaps what it grips.
const meant = new Set(["Boot B (silicone)|Front B", "Boot B (silicone)|Shaft end", "Boot A (silicone)|Neck A", "Boot A (silicone)|Shaft A"]);
const box = {}, tubes = {};
const files = Object.keys(prints);
const results = await Promise.all(files.map((file) => run(file, [
  { command: "inspect.measure", params: {} }, { command: "inspect.interference", params: {} },
  ...Object.entries(prints[file]).map(([body, direction]) => ({ command: "inspect.overhang.report", params: { body, angle: 45, direction } })),
])));
for (const [n, file] of files.entries()) {
  const [m, i, ...overhangs] = results[n];
  check(m.bodies.length === bodiesWanted[file] && m.bodies.every((b) => b.closed), `${file}: ${m.bodies.length} closed bodies, expected ${bodiesWanted[file]}`);
  const clash = i.interferences.map((x) => [x.a, x.b].sort().join("|")).filter((p) => !meant.has(p));
  check(clash.length === 0 && !(i.unchecked ?? []).length, `${file}: no unintended overlap ${clash.join(", ")}`);
  for (const b of m.bodies) { box[b.name] = b.bbox; if (b.name.startsWith("Tube")) tubes[file] = b.bbox; }
  Object.keys(prints[file]).forEach((body, j) => {
    const o = overhangs[j];
    if (o.total_area_mm2 > 20) console.log(`info  ${body}: ${o.total_area_mm2.toFixed(0)} mm2 steeper than 45 degrees as printed`);
  });
}
const near = (a, b, tol = 0.01) => Math.abs(a - b) <= tol;
const size = (n, k) => box[n].max[k] - box[n].min[k];
// Skip the hand-worked sizes when trying other parameter values.
if (!process.argv.includes("--no-sizes")) {
  // O-ring: 1.5 mm section in a (21 - 18.6) / 2 = 1.2 mm gland is 20 % squeeze.
  check(near(size("Tube (bought)", 0), 25) && JSON.stringify(tubes["handle-a"]) === JSON.stringify(tubes["handle-b"]), `same tube for both cartridges, ${size("Tube (bought)", 2).toFixed(1)} mm long`);
  for (const n of ["Cartridge A", "Cartridge B", "Tail plug"]) check(near(size(n, 0), 25), `${n} flush with the tube at 25 mm`);
  // The space every cartridge must keep to, as in interface.md.
  for (const n of ["Cartridge A", "Cartridge B"]) check(near(box[n].min[2], -67.5) && size(n, 0) <= 25.001 && size(n, 1) <= 25.001, `${n} ends at Z = -67.5 and is at most 25 mm wide`);
  check(near(size("Handle board", 0), 15) && near(size("Handle board", 2), 50), "handle board 15 x 50 mm");
  check(near(box["Handle board"].max[1], 5.6), "board height as in interface.md");
  console.log(`info  board front edge at Z = ${box["Handle board"].max[2].toFixed(1)}`);
  check(near(box["Handle board"].min[1] - box["Cell 14500 (bought)"].max[1], 0.3), "0.3 mm between cell and board");
  check(near(box["Shaft end"].max[2] - box["Boot B (silicone)"].max[2], 22), "cartridge B: 22 mm of shaft above the head seat");
  check(near(box["Shaft A"].max[2] - box["Neck A"].max[2], 39), "cartridge A: 39 mm of shaft beyond the neck");
  check(near(box["Shaft A"].min[1] + 1.5, -5.5), "cartridge A: shaft 5.5 mm off the motor axis");
  const length = box["Cartridge A"].max[2] - box["Tail plug"].min[2];
  console.log(`info  tube with both ends ${length.toFixed(1)} mm, neck A adds ${(box["Neck A"].max[2] - box["Cartridge A"].max[2]).toFixed(1)} mm`);
  check(files.every((f) => Object.keys(prints[f]).every((n) => [0, 1, 2].every((a) => size(n, a) < 180))), "every print fits a 180 mm bed");
}
// The dock must be closed above the board pocket, outside the coil opening.
{
  const [, , m] = await run("dock", [
    { command: "solid.box", params: { corner: ["-dock_d/2+3.3 mm", "-dock_pcb_w/2-0.3 mm", "dock_pcb_z+dock_pcb_t+0.1 mm"], length: 13, width: "dock_pcb_w+0.6 mm", height: 1, operation: "new", body_name: "Probe" } },
    { command: "solid.combine", params: { target: "Probe", tools: ["Dock"], operation: "intersect", keep_tools: true } },
    { command: "inspect.measure", params: { bodies: ["Probe"] } }]);
  const v = m.bodies[0].volume_mm3 ?? m.bodies[0].volume;
  if (!process.argv.includes("--no-sizes")) check(near(v, 13 * 20.6, 0.5), `dock closed above its board (${v.toFixed(1)} of ${(13 * 20.6).toFixed(1)} mm3)`);
}

// Assembly: with the shim out, the motor and crank must slide back far enough to free the link.
for (const file of ["handle-a", "bench-rig"]) {
  const moved = ["Motor A (bought)", "Crank (bought)"];
  const [, , i, m] = await run(file, [{ command: "solid.remove", params: { bodies: ["Motor shim"] } }, { command: "solid.move", params: { bodies: moved, translate: [0, 0, -2.5] } },
    { command: "inspect.interference", params: { bodies: moved, against: "*" } }, { command: "inspect.measure", params: { bodies: ["Crank (bought)", "Link"] } }]);
  const [c, l] = ["Crank (bought)", "Link"].map((n) => m.bodies.find((b) => b.name === n).bbox);
  check(!i.interferences.length && c.max[2] < l.min[2], `${file}: motor slides back and its crank pin clears the link by ${(l.min[2] - c.max[2]).toFixed(1)} mm`);
}
// Turn the crank of cartridge A and of the bench rig through a full circle. Nothing may touch, and the swing must match
// the linkage worked out here on its own.
const angles = Array.from({ length: 24 }, (_, i) => i * 15);
const moving = ["Rocker", "Link", "Rocker pin", "Crank (bought)"];
for (const [file, what] of [["handle-a", "cartridge A"], ["bench-rig", "bench rig"]]) {
const pairs = await Promise.all([0, 1, 2, 3].map(async (part) => {
  const found = [];
  for (const a of angles.filter((_, i) => i % 4 === part)) {
    const [, i, m] = await run(file, [{ command: "parameters.change", params: { name: "crank_a", expression: `${a} deg` } },
      { command: "inspect.interference", params: { bodies: moving, against: "*" } }, { command: "inspect.measure", params: { bodies: ["Rocker pin"] } }]);
    const c = m.bodies[0].bbox;
    found.push({ a, clash: i.interferences.map((x) => [x.a, x.b].sort().join("|")).filter((p) => p !== "Rocker|Rocker pin" && p !== "Link|Rocker pin"), complete: !(i.unchecked ?? []).length,
      swing: Math.atan2((c.min[0] + c.max[0]) / 2, (c.min[1] + c.max[1]) / 2 + 5.5) * 180 / Math.PI });
  }
  return found;
}));
const turn = pairs.flat();
const hits = turn.filter((t) => t.clash.length || !t.complete);
check(!hits.length, `${what} linkage clear at ${turn.length} crank angles ${hits.map((t) => `${t.a}: ${t.clash}`).join("; ")}`);
const span = Math.max(...turn.map((t) => t.swing)) - Math.min(...turn.map((t) => t.swing));
if (!process.argv.includes("--no-sizes")) {
  const own = Array.from({ length: 3600 }, (_, k) => {
    const t = k * Math.PI / 1800, px = 1.2 * Math.cos(t), py = 1.2 * Math.sin(t) + 5.5, D = Math.hypot(px, py);
    return Math.atan2(px, py) + Math.acos((9 + D * D - 30.25) / (6 * D));
  });
  const want = (Math.max(...own) - Math.min(...own)) * 180 / Math.PI;
  check(near(span, want, 1), `${what} swing ${span.toFixed(1)} degrees in CAD, ${want.toFixed(1)} calculated`);
}
}
// A self-made crank must clear the case, motor and link just like the bought one.
{
  const [, , , i] = await run("handle-a", [{ command: "solid.remove", params: { bodies: ["Crank (bought)"] } }, { command: "file.insert_step", params: { path: join(dir, "step", "crank.step") } },
    { command: "inspect.measure", params: {} }, { command: "inspect.interference", params: { bodies: ["Crank"], against: "*" } }]);
  const hits = i.interferences.map((x) => [x.a, x.b].sort().join("|")).filter((p) => p !== "Crank|Motor A (bought)");
  check(!hits.length && !(i.unchecked ?? []).length, `self-made crank clears everything but the motor shaft it is pressed on ${hits}`);
}
console.log(failed ? `${failed} FAILED` : "all passed");
process.exitCode = failed ? 1 : 0;
