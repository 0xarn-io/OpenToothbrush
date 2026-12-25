// Draws the pictures in hardware/img from the built designs and boards.
//   node pictures.mjs [only-this-one]
import { execFile } from "node:child_process";
import { mkdirSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";

const here = dirname(fileURLToPath(import.meta.url));
const img = join(here, "..", "img"), tmp = join(tmpdir(), "opentoothbrush-pictures");
const cli = process.env.SOLIDCRAFT_CLI ?? "C:/Program Files/SolidCraft/solidcraft-cli.exe";
for (const d of [img, tmp]) mkdirSync(d, { recursive: true });

const colors = {
  "Cartridge A": "#e8833a", "Neck A": "#f4b27a", "Boot A (silicone)": "#d64541", Rocker: "#f2d16b", Link: "#c9a227",
  "Rocker pin": "#dfe6ea", "Motor A (bought)": "#9aa5ad", "Motor shim": "#8e6bbf", "Motor shim 2": "#8e6bbf", Crank: "#c9a227", "Crank pin": "#dfe6ea", "Shaft A": "#dfe6ea",
  "Bearings front": "#c3ccd2", "Bearings rear": "#c3ccd2", "Bearing spacer": "#8e6bbf", Chassis: "#4a90d9", "Tail plug": "#e8833a", "Tube (bought)": "#b9d9ea",
  Grip: "#5b6770", "Cell 14500 (bought)": "#6bbf59", "Handle board": "#1e7f4f", "Receiver coil (bought)": "#b5651d",
};
const cmd = (command, params) => ({ command, params });
const move = (bodies, translate) => cmd("solid.move", { bodies, translate });
const step = (path, matrix) => cmd("file.insert_step", { path: join(here, path), ...(matrix && { matrix }) });
// Lays the handle on its side, head to the left when seen from the button side.
const layDown = (bodies) => cmd("solid.move", { bodies, axis: [0, 1, 0], origin: [0, 0, 0], angle: 90 });
// Where the real boards sit in the handle (laid down) and in the dock.
const handleBoard = step("../electronics/handle/handle.step", [[0, 1, 0, -77.3], [0, 0, 1, 4.69], [1, 0, 0, -7.5], [0, 0, 0, 1]]);
const plusBoard = step("../electronics/handle-plus/handle-plus.step", [[0, 1, 0, -73.3], [0, 0, 1, 4.69], [1, 0, 0, -7.5], [0, 0, 0, 1]]);
const dockBoard = step("../electronics/dock/dock.step", [[1, 0, 0, -129.5], [0, -1, 0, -110], [0, 0, -1, 8.4], [0, 0, 0, 1]]);

async function shoot(name, design, commands, looks, args) {
  const script = join(tmp, `${name.split("/").pop()}.json`);
  writeFileSync(script, JSON.stringify({ commands }));
  const body = Object.entries(looks).flatMap(([b, l]) => ["--body", `${b}:${l}`]);
  await promisify(execFile)(cli, ["snapshot", script, "--in", join(here, "design", `${design}.sc`), "--out", join(img, `${name}.png`),
    "--no-grid", "--no-axes", ...body, ...args], { maxBuffer: 1 << 28 });
  console.log("drew", name);
}
const painted = Object.fromEntries(Object.entries(colors).map(([b, c]) => [b, `color=${c}`]));

const short = (b) => b.replace(/ \(.*| 14500.*/, "").replace("Motor A", "Motor").replace("Shaft A", "Shaft").replace("Boot A", "Boot").replace("Neck A", "Neck").replace("Receiver coil", "Coil").replace("Motor shim 2", "Shim 2").replace("Motor shim", "Shims");
// The assembled brush on something, with a plain stand-in for the bought head.
function standing(name, up, stand, looks, middle) {
  const all = Object.keys(colors);
  return [name, "handle-a", [
    cmd("solid.cylinder", { diameter: 9, base: [0, -5.5, 15.4], axis: "Z", height: 56, operation: "new", body_name: "Head" }),
    cmd("solid.cylinder", { diameter: 13, base: [0, -8.5, 76], axis: [0, 1, 0], height: 6, operation: "new", body_name: "Head disc" }),
    cmd("solid.cylinder", { diameter: 11, base: [0, -2.5, 76], axis: [0, 1, 0], height: 8, operation: "new", body_name: "Bristles" }),
    move([...all, "Head", "Head disc", "Bristles"], [0, 0, up]), ...stand,
  ], { ...painted, Head: "color=#f4f6f8", "Head disc": "color=#f4f6f8", Bristles: "color=#7fb8e6", ...looks },
  ["--width", "1000", "--height", "1500", "--camera", '{"target":[0,0,'+middle+'],"yaw":2.3,"pitch":0.35,"distance":420}']];
}
const rig = ["Bench rig", "Neck A", "Shaft collar", "Glued rocker", "Link", "Rocker pin", "Motor A (bought)", "Motor shim", "Motor shim 2", "Glued crank", "Crank pin", "Shaft A", "Bearings front", "Bearings rear", "Bearing spacer"];
// Cut along the middle, head to the left, button side up.
const colorsB = { "Cartridge B": "#e8833a", "Front B": "#f4b27a", "Boot B (silicone)": "#d64541", "Motor B (bought)": "#9aa5ad", "Shaft end": "#dfe6ea", "Metal collar": "#c9a227", "Seal retainer": "#f2d16b", "Motor spacer": "#8e6bbf",
  ...Object.fromEntries(["Chassis", "Tail plug", "Tube (bought)", "Grip", "Cell 14500 (bought)", "Handle board", "Receiver coil (bought)"].map((b) => [b, colors[b]])) };
const section = (letter, looks, middle) => [`../mechanical/img/section-${letter}`, `handle-${letter}`, [cmd("solid.move", { bodies: Object.keys(looks), axis: [1, 0, 0], origin: [0, 0, 0], angle: 90 })],
  Object.fromEntries(Object.entries(looks).map(([b, c]) => [b, `color=${c}`])), ["--width", "2000", "--height", "640", "--section", "x=0", "--camera", JSON.stringify({ target: [0, middle, 0], yaw: -Math.PI / 2, pitch: 0, distance: 105 })]];
// One cartridge on its own, out of the tube, head to the left.
const handleParts = ["Chassis", "Tail plug", "Tube (bought)", "Grip", "Cell 14500 (bought)", "Handle board", "Receiver coil (bought)"];
const alone = (letter, looks) => {
  const keep = Object.keys(looks).filter((b) => !handleParts.includes(b));
  return [`cartridge-${letter}`, `handle-${letter}`, [cmd("solid.remove", { bodies: handleParts }), layDown(keep)],
    Object.fromEntries(keep.map((b) => [b, `color=${looks[b]}`])), ["--width", "1800", "--height", "900", "--camera", '{"target":[-8,0,0],"yaw":3.6,"pitch":0.6,"distance":135}']];
};
// The version with a display and a joystick, whole, cut open and without its tube.
const plusColors = { ...Object.fromEntries(Object.entries(colors).filter(([b]) => !["Grip", "Handle board", "Cartridge A", "Chassis", "Tube (bought)", "Tail plug", "Neck A", "Boot A (silicone)"].includes(b))),
  "Cartridge plus": "#e8833a", "Neck A": "#e8833a", "Boot A (silicone)": "#3a3f45", "Chassis plus": colors.Chassis, "Tail plug": "#e4e1d8", "Tube plus (bought)": colors["Tube (bought)"], "Grip plus": "#e4e1d8", "Dark strip": "#0c0d10",
  "Handle board plus": colors["Handle board"], "Display (bought)": "#111418", Joystick: "#e8833a", "Joystick magnet (bought)": "#c0c6cc", "Joystick seat": "#f4b27a", "Thermistor (bought)": "#222222", "Thermistor plug": "#d64541" };
const paint = (looks) => Object.fromEntries(Object.entries(looks).map(([b, c]) => [b, `color=${c}`]));
// What the screen may show: 84 % and a bar, upright when the head points up. Drawn on the strip's surface.
function lit() {
  const out = [], put = (x0, x1, z0, z1) => out.push(cmd("solid.box", { corner: [`${x0} mm`, "face_y-0.02 mm", `z_oled-oled_lit0-(${z1}) mm`], length: x1 - x0, width: 0.08, height: z1 - z0, operation: "new", body_name: `Lit ${out.length}` }));
  const w = 2.2, h = 4.2, t = 0.55, seg = { a: [0, h - t, w, h], d: [0, 0, w, t], g: [0, h / 2 - t / 2, w, h / 2 + t / 2], b: [w - t, h / 2, w, h], c: [w - t, 0, w, h / 2], f: [0, h / 2, t, h], e: [0, 0, t, h / 2] };
  for (const [cx, on] of [[1.35, "abcdefg"], [-1.35, "fgbc"]]) for (const k of on) { const [a, b, c, e] = seg[k]; put(cx + w / 2 - c, cx + w / 2 - a, 1 + h - e, 1 + h - b); }
  for (let n = 0; n < 9; n++) put(-2.4, 2.4, 9 + n * 1.3, 9.85 + n * 1.3);
  return out;
}
const litLooks = Object.fromEntries(Array.from({ length: 20 }, (_, n) => [`Lit ${n}`, "color=#eef6ff"]));
const plusOuter = ["Tube plus (bought)", "Grip plus", "Dark strip", "Joystick", "Joystick magnet (bought)", "Joystick seat"];
// Standing, head up, with a plain stand-in for the bought head. The background is transparent.
const plusStanding = (name, yaw) => [name, "handle-plus", [...lit(),
  cmd("solid.cylinder", { diameter: 9, base: [0, -5.5, 15.4], axis: "Z", height: 56, operation: "new", body_name: "Head" }),
  cmd("solid.cylinder", { diameter: 13, base: [0, -8.5, 76], axis: [0, 1, 0], height: 6, operation: "new", body_name: "Head disc" }),
  cmd("solid.cylinder", { diameter: 11, base: [0, -2.5, 76], axis: [0, 1, 0], height: 8, operation: "new", body_name: "Bristles" })],
{ ...paint(plusColors), ...litLooks, Head: "color=#f4f6f8", "Head disc": "color=#f4f6f8", Bristles: "color=#7fb8e6" },
["--width", "700", "--height", "1800", "--transparent", "--camera", JSON.stringify({ target: [0, 0, -45], yaw, pitch: yaw === Math.PI ? 0 : 0.2, distance: 335 })]];
const shots = {
  "plus-front": () => plusStanding("plus-front", Math.PI),
  "plus-angle": () => plusStanding("plus-angle", 2.5),
  "plus-section": () => {
    const [, , c, , args] = section("a", plusColors, 48);
    return ["plus-section", "handle-plus", c, paint(plusColors), args.map((v) => String(v).startsWith("{") ? JSON.stringify({ target: [0, 60, 0], yaw: -Math.PI / 2, pitch: 0, distance: 112 }) : v)];
  },
  "plus-inside": () => {
    const keep = Object.keys(plusColors).filter((n) => !plusOuter.includes(n));
    return ["plus-inside", "handle-plus", [cmd("solid.remove", { bodies: [...plusOuter, "Handle board plus"] }), layDown(keep.filter((n) => n !== "Handle board plus")), plusBoard],
      paint(Object.fromEntries(keep.filter((n) => n !== "Handle board plus").map((n) => [n, plusColors[n]]))), ["--width", "2000", "--height", "700", "--camera", '{"target":[-72,0,0],"yaw":3.0,"pitch":0.6,"distance":150}']];
  },
  "cartridge-a": () => alone("a", colors),
  "cartridge-b": () => alone("b", colorsB),
  "section-a": () => section("a", colors, 48),
  "section-b": () => section("b", colorsB, 60),
  "on-dock": () => standing("on-dock", 174.7, [step("step/dock.step")], { Dock: "color=#39434b" }, 122),
  "on-charger": () => standing("on-charger", 171.3, [step("step/charger-ring.step"),
    cmd("solid.cylinder", { diameter: 91, base: [0, 0, 0], axis: "Z", height: 10, operation: "new", body_name: "Charger" })],
  { "Charger ring": "color=#e8833a", Charger: "color=#f4f6f8" }, 122),
  // Lying on its side, head to the left. Each part: [distance from the left, row height].
  exploded: () => {
    const front = { // position of each part's head end in the assembly
      "Neck A": 15, "Boot A (silicone)": 14.5, "Cartridge A": 2, "Motor A (bought)": -25.6, Chassis: -65.6, "Tail plug": -135.8,
      "Receiver coil (bought)": -158.1, "Shaft A": 54, "Bearings front": -1, "Bearings rear": -10.5, "Bearing spacer": -6, Rocker: -15.8, Link: -19.6, "Rocker pin": -15.8,
      Crank: -21.9, "Crank pin": -19.6, "Motor shim": -62.5, "Motor shim 2": -62.5, "Handle board": -77.3, "Cell 14500 (bought)": -76.3, Grip: 0, "Tube (bought)": 0,
    };
    const to = {
      "Neck A": [0, 0], "Boot A (silicone)": [27, 0], "Cartridge A": [54, 0], "Motor A (bought)": [136, 0], Chassis: [186, 0],
      "Tail plug": [270, 0], "Receiver coil (bought)": [304, 0], "Shaft A": [0, 40], "Bearings front": [80, 40], "Bearing spacer": [91, 40], "Bearings rear": [102, 40],
      Rocker: [116, 40], "Rocker pin": [133, 40], Link: [151, 40], Crank: [174, 40], "Crank pin": [162, 40], "Motor shim": [188, 40], "Motor shim 2": [188, 40], "Handle board": [204, 34], "Cell 14500 (bought)": [198, -34],
      Grip: [0, -42], "Tube (bought)": [110, -72],
    };
    return ["exploded", "handle-a", [
      ...Object.entries(to).map(([b, [right, row]]) => move([b], [-row, 0, -right - front[b]])),
      layDown(Object.keys(to)),
      ...Object.keys(to).filter((b) => short(b) !== b).map((b) => cmd("body.rename", { body: b, name: short(b) })),
    ], Object.fromEntries(Object.entries(painted).map(([b, l]) => [short(b), l])), ["--width", "2000", "--height", "1000", "--labels", "bodies", "--camera", '{"target":[-155,0,-16],"yaw":3.14159,"pitch":0.3,"distance":272}']];
  },
  "handle-board-in-case": () => ["handle-board-in-case", "handle-a", [
    cmd("solid.remove", { bodies: ["Tube (bought)", "Grip", "Handle board"] }), layDown(Object.keys(colors).filter((b) => !["Tube (bought)", "Grip", "Handle board"].includes(b))), handleBoard,
  ], Object.fromEntries(Object.entries(painted).filter(([b]) => !["Tube (bought)", "Grip", "Handle board"].includes(b))),
  ["--width", "2000", "--height", "760", "--camera", '{"target":[-80,0,0],"yaw":3.0,"pitch":0.45,"distance":128}']],
  "bench-rig": () => ["bench-rig", "bench-rig", [cmd("solid.move", { bodies: rig, axis: [1, 0, 0], origin: [0, 0, 0], angle: 90 })], { "Bench rig": "color=#4a90d9", ...Object.fromEntries(rig.slice(1).map((b) => [b, painted[b] ?? { "Shaft collar": "color=#8e6bbf", "Glued rocker": "color=#f2c94c", "Glued crank": "color=#c9a227" }[b]])) },
    ["--width", "1600", "--height", "1000", "--camera", '{"target":[0,18,0],"yaw":0.95,"pitch":1.0,"distance":120}']],
  "bench-rig-slot": () => { const b = ["Bench rig", ...rig.slice(1).filter((n) => !["Glued rocker", "Link", "Rocker pin", "Glued crank", "Crank pin"].includes(n)), "Slotted rocker", "Slot crank", "Slot crank pin", "Crank bearing (bought)"];
    return ["bench-rig-slot", "bench-rig-slot", [cmd("parameters.change", { name: "crank_a", expression: "60 deg" }), cmd("solid.move", { bodies: b, axis: [1, 0, 0], origin: [0, 0, 0], angle: 90 })], { "Bench rig": "color=#4a90d9", ...Object.fromEntries(b.slice(1).map((n) => [n, `color=${{ ...colors, "Shaft collar": "#8e6bbf", "Slotted rocker": "#f2c94c", "Slot crank": "#c9a227", "Slot crank pin": "#dfe6ea", "Crank bearing (bought)": "#c3ccd2" }[n]}`])) },
    ["--width", "1600", "--height", "1000", "--camera", '{"target":[0,18,0],"yaw":0.95,"pitch":1.0,"distance":100}']]; },
  "dock-board-in-case": () => ["dock-board-in-case", "dock", [cmd("solid.remove", { bodies: ["Dock board", "Dock lid"] }), dockBoard],
    { Dock: "color=#5b6770", "Transmitter coil (bought)": "color=#b5651d", "Thermal switch (bought)": "color=#d64541" },
    ["--width", "1400", "--height", "1000", "--camera", '{"target":[0,0,5],"yaw":2.6,"pitch":-0.9,"distance":120}']],
};
const only = process.argv[2];
await Promise.all(Object.entries(shots).filter(([n]) => !only || n === only).map(([, f]) => shoot(...f())));
