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
const PETG = "#ee7a32", STEEL = "#d3dade", BRASS = "#e2ad2f", TEAL = "#2f7f8c";
const looks = (colors, see = {}) => Object.entries(colors).flatMap(([b, c]) => ["--body", `${b}:color=${c}${b in see ? `,opacity=${see[b]}` : ""}`]);
async function shoot(name, design, commands, bodies, args) {
  const script = join(out, `${name}.json`);
  writeFileSync(script, JSON.stringify({ commands }));
  await promisify(execFile)(cli, ["snapshot", script, "--in", join(mech, "design", `${design}.sc`), "--out", join(out, `${name}.png`),
    "--no-grid", "--no-axes", "--transparent", "--quality", "ultra", ...bodies, ...args], { maxBuffer: 1 << 28 });
  console.log("drew", name);
}
const cam = (target, yaw, pitch, distance, fov) => ["--camera", JSON.stringify({ target, yaw, pitch, distance, ...(fov && { fov }) })];

const SEE = { "Motor 130 (bought)": 0.18 }, CAM = cam([-36, -4, -2], 2.3, 0.42, 58);
// The drive of the handle: motor, pinion, ring gear, crank and slotted rocker. The motor holder and the rest are left out.
const hide = ["Rig stand", "Cartridge plus", "Neck plus", "Boot A (silicone)", "Seal bush", "Bearing block", "Shaft stop", "Force strip (cut from bar)", "Strain gauge (bought)", "Pinion (bought)"];
const colors = { "Motor 130 (bought)": "#a7b1b8", Pinion: "#f7f7f4", "Ring gear": BRASS, "Gear bearings (bought)": STEEL, "Gear shaft": STEEL, "Slot crank": PETG, "Slot crank pin": STEEL, "Crank bearing (bought)": STEEL,
  "Slotted rocker": TEAL, "Shaft A": STEEL, "Bearings front": STEEL, "Bearings rear": STEEL };
const GX = "gear_x", GY = "gear_y", RATIO = 22 / 9;

// The model has a plain disc for the bought pinion. For the picture, a standard one: 9 teeth, module 0.5, 20 degrees.
const inv = (a) => Math.tan(a) - a, RAD = Math.PI / 180, rb = 2.25 * Math.cos(20 * RAD);
const half = (r) => Math.PI / 18 + inv(20 * RAD) - inv(Math.acos(Math.min(1, rb / r)));
const flank = [1.63, rb, 2.25, 2.45, 2.6, 2.75].map((r) => [r, half(r)]);
const pinion = Array.from({ length: 9 }, (_, k) => [...flank.map(([r, h]) => [r, -h]), ...[...flank].reverse()].map(([r, h]) => [r * Math.cos(h + k * 40 * RAD), r * Math.sin(h + k * 40 * RAD)])).flat();

const FRAMES = 88; // a quarter of a tooth a frame, so that the gears seem to turn the right way
const frame = (i) => {
  const a = (i * 360) / FRAMES;
  const to = Math.atan2(-1.6 + 2.72303, -3.04981) / RAD; // from the gear's axis to the motor's, where the teeth meet
  const turn = to + RATIO * (90 + a - to); // the ring has a gap at 90 degrees
  return shoot(`rig-${String(i).padStart(2, "0")}`, "rig-plus", [
    cmd("parameters.change", { name: "crank_a", expression: `${a} deg` }),
    cmd("browser.visibility", { visible: false, items: hide }),
    cmd("solid.move", { bodies: ["Ring gear"], axis: [0, 0, 1], origin: [GX, GY, 0], angle: a }),
    cmd("sketch.create", { plane: "XY", offset: "0 mm", name: "Pinion outline" }),
    cmd("sketch.line", { points: pinion.map((p) => p.map((v) => +v.toFixed(4))), closed: true }),
    cmd("sketch.finish", {}),
    cmd("solid.extrude", { sketch: "Pinion outline", distance: "pinion_t", operation: "new", body_name: "Pinion" }),
    cmd("solid.move", { bodies: ["Pinion"], axis: [0, 0, 1], origin: [0, 0, 0], angle: turn % 360, translate: [0, "motor_y", "z_tip-pinion_back-pinion_t"] }),
    cmd("browser.visibility", { visible: false, folder: "sketches" }),
    cmd("solid.move", { bodies: Object.keys(colors), axis: [0, 1, 0], origin: [0, 0, 0], angle: 90 }),
  ], looks(colors, SEE), ["--width", "1600", "--height", "900", ...CAM]);
};

// One turn of the crank.
const only = process.argv.slice(2).map(Number), list = only.length ? only : Array.from({ length: FRAMES }, (_, i) => i);
for (let i = 0; i < list.length; i += 6) await Promise.all(list.slice(i, i + 6).map(frame));
