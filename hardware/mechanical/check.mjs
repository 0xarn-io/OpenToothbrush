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
const bodiesWanted = { handle: 13, mould: 2, dock: 4, gauge: 9 };
// Silicone is modelled unstretched, so it overlaps what it grips.
const meant = new Set(["Boot (silicone)|Cartridge", "Boot (silicone)|Shaft end"]);
const box = {};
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
  for (const b of m.bodies) box[b.name] = b.bbox;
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
  check(near(size("Tube (bought)", 2), 136) && near(size("Tube (bought)", 0), 25), "tube 25 x 136 mm");
  check(near(size("Cartridge", 0), 25) && near(size("Tail plug", 0), 25), "both plugs flush with the tube at 25 mm");
  check(near(size("Handle board", 0), 15) && near(size("Handle board", 2), 50), "handle board 15 x 50 mm");
  check(near(box["Handle board"].max[2], -64) && near(box["Handle board"].max[1], 5.6), "board position as in interface.md");
  check(near(box["Handle board"].min[1] - box["Cell 14500 (bought)"].max[1], 0.3), "0.3 mm between cell and board");
  const stick = box["Shaft end"].max[2] - box["Boot (silicone)"].max[2];
  check(near(stick, 22), `22 mm of shaft above the head seat, measured ${stick.toFixed(2)}`);
  // Sum of the stack: nose 8.3 + tube 136 + cap 10.
  const body = box["Cartridge"].max[2] - box["Tail plug"].min[2];
  check(near(body, 154.3), `sealed body length 154.3 mm, measured ${body.toFixed(1)}`);
  check(["Dock", "Cartridge", "Chassis", "Tail plug", "Grip", "Mould cup"].every((n) => [0, 1, 2].every((k) => size(n, k) < 180)), "every print fits a 180 mm bed");
}
console.log(failed ? `${failed} FAILED` : "all passed");
process.exitCode = failed ? 1 : 0;
