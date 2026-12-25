// Draws the see-through and studio pictures that the page layouts in this folder use.
//   node renders.mjs [only-this-one]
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
const inside = {
  "Cartridge A": PETG, "Neck A": LIGHT, "Boot A (silicone)": "#cf3d3a", Rocker: BRASS, Link: BRASS, "Rocker pin": STEEL,
  "Motor A (bought)": "#a7b1b8", "Motor shim": SPACER, "Motor shim 2": SPACER, Crank: BRASS, "Crank pin": STEEL, "Shaft A": STEEL,
  "Bearings front": STEEL, "Bearings rear": STEEL, "Bearing spacer": SPACER, Chassis: "#3f86d0", "Tail plug": PETG,
  "Cell 14500 (bought)": "#58b368", "Receiver coil (bought)": "#b5651d",
};
const TUBE = "Tube (bought)", simple = { ...inside, Grip: "#46525b" };
const plus = { ...inside, "Grip plus": "#46525b", "Handle board plus": "#1e7f4f", "Display (bought)": "#111418", "Display frame": "#e8d9b0",
  Joystick: "#cf3d3a", "Joystick magnet (bought)": STEEL, "Joystick seat": LIGHT };
const step = (path, matrix) => cmd("file.insert_step", { path: join(mech, path), matrix });
const board = step("../electronics/handle/handle.step", [[0, -1, 0, 77.3], [0, 0, 1, 4.69], [-1, 0, 0, 7.5], [0, 0, 0, 1]]);
// Lays the handle on its side, head to the right when seen from the button side.
const layDown = (bodies) => cmd("solid.move", { bodies, axis: [0, 1, 0], origin: [0, 0, 0], angle: -90 });

// A plain stand-in for the bought brush head.
const head = [
  cmd("solid.cone", { diameter: 10.5, top_diameter: 6.4, base: [0, -5.5, 15.4], axis: "Z", height: 56, operation: "new", body_name: "Head" }),
  cmd("solid.cylinder", { diameter: 13.4, base: [0, -8.8, 76], axis: [0, 1, 0], height: 5.6, operation: "join", target: "Head" }),
  ...[[0, 1], [2.5, 6], [5, 12]].flatMap(([r, n], ring) => Array.from({ length: n }, (_, i) => {
    const a = (i / n) * 2 * Math.PI;
    return cmd("solid.cylinder", { diameter: 1.9, base: [r * Math.cos(a), -3.4, 76 + r * Math.sin(a)], axis: [0, 1, 0], height: ring === 2 ? 8.4 : 7.6, operation: "new", body_name: `Tuft ${ring}-${i}` });
  })),
];
const tufts = Object.fromEntries([[0, 1], [1, 6], [2, 12]].flatMap(([k, n]) => Array.from({ length: n }, (_, i) => [`Tuft ${k}-${i}`, k === 1 ? "#ffffff" : "#58b6e8"])));
const headLooks = { Head: "#f7f9fa", ...tufts };

const looks = (colors, see = {}) => Object.entries(colors).flatMap(([b, c]) => ["--body", `${b}:color=${c}${see[b] ? `,opacity=${see[b]}` : ""}`]);
async function shoot(name, design, commands, bodies, args) {
  const script = join(out, `${name}.json`);
  writeFileSync(script, JSON.stringify({ commands }));
  await promisify(execFile)(cli, ["snapshot", script, "--in", join(mech, "design", `${design}.sc`), "--out", join(out, `${name}.png`),
    "--no-grid", "--no-axes", "--transparent", "--quality", "ultra", ...bodies, ...args], { maxBuffer: 1 << 28 });
  console.log("drew", name);
}
const cam = (target, yaw, pitch, distance, fov) => ["--camera", JSON.stringify({ target, yaw, pitch, distance, ...(fov && { fov }) })];

const lying = (colors, extra = []) => [...head, cmd("solid.remove", { bodies: ["Handle board"] }), layDown([...Object.keys(colors), TUBE, ...Object.keys(headLooks)]), board, ...extra];
// The plus case, with the lit dots drawn on the tube's surface and a plain block for its board, which has no layout yet.
const lyingPlus = [...head, cmd("solid.box", { corner: ["-1.6 mm", "tube_od/2-0.05 mm", "z_oled_r+2.27 mm"], length: 3.2, width: 0.2, height: 17.3, operation: "new", body_name: "Screen" }),
  layDown([...Object.keys(plus), TUBE, ...Object.keys(headLooks), "Screen"])];
const rig = { "Bench rig": "#3f86d0", "Neck A": LIGHT, "Shaft collar": SPACER, "Motor A (bought)": "#a7b1b8", "Motor shim": SPACER, "Motor shim 2": SPACER, "Shaft A": STEEL,
  "Bearings front": STEEL, "Bearings rear": STEEL, "Bearing spacer": SPACER, "Slotted rocker": BRASS, "Slot crank": PETG, "Slot crank pin": STEEL, "Crank bearing (bought)": STEEL };
export const FRAMES = 36;
const frame = (i) => shoot(`rig-${String(i).padStart(2, "0")}`, "bench-rig-slot",
  [cmd("parameters.change", { name: "crank_a", expression: `${(i * 360) / FRAMES} deg` }), cmd("solid.move", { bodies: Object.keys(rig), axis: [1, 0, 0], origin: [0, 0, 0], angle: 90 })],
  looks(rig), ["--width", "1600", "--height", "900", ...cam([0, 22, 3], 0.85, 0.72, 108)]);

const wide = ["--width", "3200", "--height", "1300"];
const shots = {
  // The simple handle with a clear tube and grip.
  hero: () => shoot("hero", "handle-a", lying(simple), looks({ ...simple, ...headLooks, [TUBE]: "#bfe3f2" }, { [TUBE]: 0.16, Grip: 0.16 }), [...wide, ...cam([37, 0, -2], 3.53, 0.5, 128)]),
  // The same, flat from the button side, for labels.
  anatomy: () => shoot("anatomy", "handle-a", lying(simple), looks({ ...simple, ...headLooks, [TUBE]: "#bfe3f2" }, { [TUBE]: 0.16, Grip: 0.1 }),
    ["--width", "3200", "--height", "700", ...cam([37, 0, 0], Math.PI, 0.0, 72)]),
  simple: () => shoot("simple", "handle-a", lying(simple), looks({ ...simple, ...headLooks, [TUBE]: "#bfe3f2" }, { [TUBE]: 0.3 }), [...wide, ...cam([37, 0, -2], 3.38, 0.55, 136)]),
  plus: () => shoot("plus", "handle-plus", lyingPlus, looks({ ...plus, ...headLooks, [TUBE]: "#bfe3f2", Screen: "#7fd4ff" }, { [TUBE]: 0.3 }), [...wide, ...cam([37, 0, -2], 3.38, 0.55, 136)]),
  // One motor turn of the home-made drive on the bench rig.
  rig: async () => { for (let i = 0; i < FRAMES; i += 6) await Promise.all(Array.from({ length: 6 }, (_, k) => frame(i + k))); },
};
const only = process.argv[2];
await Promise.all(Object.entries(shots).filter(([n]) => !only || n === only).map(([, f]) => f()));
