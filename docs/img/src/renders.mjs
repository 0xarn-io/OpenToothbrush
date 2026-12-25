// Draws the frames of the bench rig animation.
//   node renders.mjs
// They come from the CAD in hardware/mechanical/design, so they change with it.
import { execFile } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";

const here = dirname(fileURLToPath(import.meta.url));
const mech = join(here, "..", "..", "..", "hardware", "mechanical"), out = join(here, "tmp");
const cli = process.env.SOLIDCRAFT_CLI ?? "C:/Program Files/SolidCraft/solidcraft-cli.exe";
mkdirSync(out, { recursive: true });

const cmd = (command, params) => ({ command, params });
const PETG = "#ee7a32", LIGHT = "#f6b07c", STEEL = "#d3dade", BRASS = "#e2ad2f", SPACER = "#7d62b8";
const looks = (colors, see = {}) => Object.entries(colors).flatMap(([b, c]) => ["--body", `${b}:color=${c}${see[b] ? `,opacity=${see[b]}` : ""}`]);
async function shoot(name, design, commands, bodies, args) {
  const script = join(out, `${name}.json`);
  writeFileSync(script, JSON.stringify({ commands }));
  await promisify(execFile)(cli, ["snapshot", script, "--in", join(mech, "design", `${design}.sc`), "--out", join(out, `${name}.png`),
    "--no-grid", "--no-axes", "--transparent", "--quality", "ultra", ...bodies, ...args], { maxBuffer: 1 << 28 });
  console.log("drew", name);
}
const cam = (target, yaw, pitch, distance, fov) => ["--camera", JSON.stringify({ target, yaw, pitch, distance, ...(fov && { fov }) })];

const rig = { "Bench rig": "#3f86d0", "Neck A": LIGHT, "Shaft collar": SPACER, "Motor A (bought)": "#a7b1b8", "Motor shim": SPACER, "Motor shim 2": SPACER, "Shaft A": STEEL,
  "Bearings front": STEEL, "Bearings rear": STEEL, "Bearing spacer": SPACER, "Slotted rocker": BRASS, "Slot crank": PETG, "Slot crank pin": STEEL, "Crank bearing (bought)": STEEL };
const FRAMES = 36;
const frame = (i) => shoot(`rig-${String(i).padStart(2, "0")}`, "bench-rig-slot",
  [cmd("parameters.change", { name: "crank_a", expression: `${(i * 360) / FRAMES} deg` }), cmd("solid.move", { bodies: Object.keys(rig), axis: [1, 0, 0], origin: [0, 0, 0], angle: 90 })],
  looks(rig), ["--width", "1600", "--height", "900", ...cam([0, 22, 3], 0.85, 0.72, 108)]);

// One motor turn of the home-made drive.
for (let i = 0; i < FRAMES; i += 6) await Promise.all(Array.from({ length: 6 }, (_, k) => frame(i + k)));
