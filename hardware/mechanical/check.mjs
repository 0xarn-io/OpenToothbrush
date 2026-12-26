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
const bodiesWanted = { "handle-a": 22, "handle-b": 15, "handle-plus": 31, "test-cup": 3, "gear-test": 5, "rig-plus": 21, dock: 5, "charger-ring": 1, "bench-rig": 15, "bench-rig-slot": 14, "crank-gauge": 1, "metal-parts": 3, "fit-tests": 3, "mould-a": 2, "mould-b": 2, "gauge-a": 5, "gauge-b": 9 };
// Silicone is modelled unstretched, so it overlaps what it grips.
const meant = new Set(["Boot B (silicone)|Front B", "Boot B (silicone)|Shaft end", "Boot A (silicone)|Neck A", "Boot A (silicone)|Shaft A", "Boot A (silicone)|Neck plus",
  // The body presses on the thermistor's plug.
  "Body|Thermistor plug",
  // Two sizes of the same part, to choose from.
  "Test window 0.1|Test window 0.2"]);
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
  for (const b of m.bodies) { box[b.name] ??= b.bbox; if (b.name.startsWith("Tube")) tubes[file] = b.bbox; }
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
  for (const n of ["Cartridge A", "Cartridge B"]) check(near(box[n].min[2], -71.3) && size(n, 0) <= 25.001 && size(n, 1) <= 25.001, `${n} ends at Z = -71.3 and is at most 25 mm wide`);
  check(near(size("Handle board", 0), 15) && near(size("Handle board", 2), 50), "handle board 15 x 50 mm");
  check(near(box["Handle board"].max[1], 5.6), "board height as in interface.md");
  console.log(`info  board front edge at Z = ${box["Handle board"].max[2].toFixed(1)}`);
  check(near(box["Handle board"].min[1] - box["Cell 14500 (bought)"].max[1], 0.3), "0.3 mm between cell and board");
  check(near(box["Shaft end"].max[2] - box["Boot B (silicone)"].max[2], 22), "cartridge B: 22 mm of shaft above the head seat");
  check(near(box["Shaft A"].max[2] - box["Neck A"].max[2], 39), "cartridge A: 39 mm of shaft beyond the neck");
  check(near(box["Shaft A"].min[1] + 1.5, -5.5), "cartridge A: shaft 5.5 mm off the motor axis");
  // The display handle: body, neck and grip printed, no bought tube.
  check(near(size("Handle board plus", 0), 17) && near(size("Handle board plus", 2), 105.5), "display handle: board 17 x 105.5 mm");
  check(near(box["Display module (bought)"].max[1], 12.85) && near(box["Window"].min[1], 14), "display handle: 1.15 mm between display and window");
  check(near(box["Shaft A"].max[2] - box["Neck A"].max[2], 39) && near(box["Neck plus"].max[2], box["Neck A"].max[2]), "display handle: same shaft beyond the neck");
  check(near(box["Window"].max[1], 16) && near(box["Body"].max[1], 16.1), "display handle: the window lies just below the face, so nothing sticks out");
  check(box["Touch board"].max[1] < 16 - 2, "display handle: the touch sensor is behind the window");
  console.log(`info  display handle ${(-box["Grip plus"].min[2]).toFixed(1)} mm without the neck, ${size("Grip plus", 0).toFixed(1)} mm wide, ${size("Grip plus", 1).toFixed(1)} mm thick at the grip`);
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

// Assembly: with the shims out and the chassis not yet fitted, the motor and crank must slide back far enough to free the link.
for (const file of ["handle-a", "bench-rig", "bench-rig-slot"]) {
  const slot = file === "bench-rig-slot", pinOf = slot ? "Slot crank pin" : "Crank pin", linkOf = slot ? "Slotted rocker" : "Link";
  const moved = ["Motor A (bought)", ...(slot ? ["Slot crank", "Crank bearing (bought)"] : [file === "bench-rig" ? "Glued crank" : "Crank"]), pinOf];
  const [, , i, m] = await run(file, [{ command: "solid.remove", params: { bodies: ["Motor shim", "Motor shim 2", ...(file === "handle-a" ? ["Chassis"] : [])] } }, { command: "solid.move", params: { bodies: moved, translate: [0, 0, -2.5] } },
    { command: "inspect.interference", params: { bodies: moved, against: "*" } }, { command: "inspect.measure", params: { bodies: [pinOf, linkOf] } }]);
  const [c, l] = [pinOf, linkOf].map((n) => m.bodies.find((b) => b.name === n).bbox);
  check(!i.interferences.length && c.max[2] < l.min[2], `${file}: motor slides back and its crank pin clears the link by ${(l.min[2] - c.max[2]).toFixed(1)} mm ${i.interferences.map((x) => `${x.a}|${x.b}`)}`);
}
// Display handle: holder, motor and drive slide out of the head end together, past everything that stays in the body.
{
  const stay = ["Body", "Window", "Touch board", "Display module (bought)", "Handle board plus", "Chassis plus", "Cell 14500 (bought)", "Grip plus", "Receiver coil (bought)", "Thermistor (bought)", "Thermistor plug"];
  const out = await Promise.all([2, 10, 25, 45, 70].map(async (dz) => {
    const [m] = await run("handle-plus", [{ command: "inspect.measure", params: {} }]), go = m.bodies.map((b) => b.name).filter((n) => !stay.includes(n));
    const [, i] = await run("handle-plus", [{ command: "solid.move", params: { bodies: go, translate: [0, 0, dz] } }, { command: "inspect.interference", params: { bodies: go, against: stay } }]);
    return i.interferences.map((x) => `${dz}: ${x.a}|${x.b}`);
  }));
  check(!out.flat().length, `handle-plus: holder, motor and drive slide out of the head end ${out.flat()}`);
}
// Turn the crank of cartridge A and of the bench rig through a full circle. Nothing may touch, and the swing must match
// the linkage worked out here on its own. The new handle's drive is turned in its open rig, which has the same room as
// the body, and at four angles in the whole handle, because every angle there takes long.
const angles = Array.from({ length: 24 }, (_, i) => i * 15);
const moving = ["Rocker", "Link", "Rocker pin", "Crank", "Crank pin"];
for (const [file, what] of [["handle-a", "cartridge A"], ["bench-rig", "bench rig"], ["bench-rig-slot", "slotted bench rig"], ["rig-plus", "new handle's drive"], ["handle-plus", "whole new handle"]]) {
const plus = file.endsWith("-plus");
const slot = file === "bench-rig-slot" || plus, parts = slot ? ["Slotted rocker", "Slot crank", "Slot crank pin", "Crank bearing (bought)", ...(plus ? ["Ring gear", "Gear shaft"] : [])] : file === "bench-rig" ? moving.map((n) => n === "Rocker" || n === "Crank" ? `Glued ${n.toLowerCase()}` : n) : moving, turning = slot ? "Slot crank pin" : "Rocker pin";
const pairs = await Promise.all([0, 1, 2, 3].map(async (part) => {
  const found = [];
  for (const a of (file === "handle-plus" ? [45, 135, 225, 315] : angles).filter((_, i) => i % 4 === part)) {
    const [, i, m] = await run(file, [{ command: "parameters.change", params: { name: "crank_a", expression: `${a} deg` } },
      { command: "inspect.interference", params: { bodies: parts, against: "*" } }, { command: "inspect.measure", params: { bodies: [turning] } }]);
    const c = m.bodies[0].bbox;
    found.push({ a, clash: i.interferences.map((x) => [x.a, x.b].sort().join("|")).filter((p) => !/^(Glued rocker|Rocker)\|Rocker pin$/.test(p) && p !== "Link|Rocker pin"), complete: !(i.unchecked ?? []).length,
      swing: Math.atan2((c.min[0] + c.max[0]) / 2, (c.min[1] + c.max[1]) / 2 + (plus ? 7.3 : 5.5)) * 180 / Math.PI });
  }
  return found;
}));
const turn = pairs.flat();
const hits = turn.filter((t) => t.clash.length || !t.complete);
check(!hits.length, `${what} linkage clear at ${turn.length} crank angles ${hits.map((t) => `${t.a}: ${t.clash}`).join("; ")}`);
const span = Math.max(...turn.map((t) => t.swing)) - Math.min(...turn.map((t) => t.swing));
if (file !== "handle-plus" && !process.argv.includes("--no-sizes")) {
  const own = Array.from({ length: 3600 }, (_, k) => {
    const t = k * Math.PI / 1800, r = slot ? 2.27 : 1.6, px = r * Math.cos(t), py = r * Math.sin(t) + 5.5, D = Math.hypot(px, py);
    return Math.atan2(px, py) + (slot ? 0 : Math.acos((3.93 ** 2 + D * D - 4.8 ** 2) / (2 * 3.93 * D)));
  });
  const want = (Math.max(...own) - Math.min(...own)) * 180 / Math.PI;
  check(near(span, want, 1), `${what} swing ${span.toFixed(1)} degrees in CAD, ${want.toFixed(1)} calculated`);
}
}
console.log(failed ? `${failed} FAILED` : "all passed");
process.exitCode = failed ? 1 : 0;
