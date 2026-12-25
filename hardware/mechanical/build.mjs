// Builds the OpenToothbrush mechanical design with SolidCraft.
//   node build.mjs                      build, check and export everything
//   node build.mjs --param "tube_id=20 mm"   try another value, repeatable
//   node build.mjs --out DIR            write somewhere other than this folder
// All sizes are in params.json. Needs SolidCraft 0.72 or newer.
import { execFile } from "node:child_process";
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname, join, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { promisify } from "node:util";

const here = dirname(fileURLToPath(import.meta.url));
const isMain = process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url);
const args = isMain ? process.argv.slice(2) : [];
const overrides = [];
let out = here;
for (let i = 0; i < args.length; i++) {
  if (args[i] === "--param") overrides.push(args[++i]);
  else if (args[i] === "--out") out = resolve(args[++i]);
  else throw new Error(`unknown option ${args[i]}`);
}
const installed = "C:/Program Files/SolidCraft/solidcraft-cli.exe";
const cli = process.env.SOLIDCRAFT_CLI ?? (existsSync(installed) ? installed : "solidcraft-cli");
const params = JSON.parse(readFileSync(join(here, "params.json"), "utf8"));
for (const o of overrides) {
  const at = o.indexOf("=");
  const name = o.slice(0, at).trim();
  if (!(name in params)) throw new Error(`unknown parameter ${name}`);
  params[name][0] = o.slice(at + 1).trim();
}

const exec = promisify(execFile);
export function solidcraft(argv, input) {
  const job = exec(cli, argv, { encoding: "utf8", maxBuffer: 1 << 28 });
  if (input !== undefined) job.child.stdin.end(input);
  return job.then((r) => r.stdout);
}

// ---------- small command builder ----------
class Design {
  constructor() {
    this.commands = [];
    this.n = 0;
    for (const [name, [expression, comment]] of Object.entries(params))
      this.add("parameters.add", { name, expression: String(expression), comment });
  }
  add(command, p) { this.commands.push({ command, params: p }); return this; }
  how(body, op) {
    const name = `${body} ${op} ${++this.n}`;
    return op === "new" ? { operation: "new", body_name: body, name } : { operation: op, targets: [body], name };
  }
  // Cylinder about a Z axis at (x, y), from z0 up to z1.
  cyl(body, op, d, z0, z1, x = 0, y = 0) {
    return this.add("solid.cylinder", { diameter: d, base: [x, y, z0], height: `(${z1})-(${z0})`, axis: "Z", ...this.how(body, op) });
  }
  cone(body, op, d0, d1, z0, z1) {
    return this.add("solid.cone", { diameter: d0, top_diameter: d1, base: [0, 0, z0], height: `(${z1})-(${z0})`, axis: "Z", ...this.how(body, op) });
  }
  rod(body, op, d, base, axis, length) {
    return this.add("solid.cylinder", { diameter: d, base, axis, height: length, ...this.how(body, op) });
  }
  box(body, op, x0, x1, y0, y1, z0, z1) {
    return this.add("solid.box", {
      corner: [x0, y0, z0], length: `(${x1})-(${x0})`, width: `(${y1})-(${y0})`, height: `(${z1})-(${z0})`, ...this.how(body, op),
    });
  }
  ring(body, op, dOut, dIn, z0, z1) {
    const tool = `tool${++this.n}`;
    this.cyl(tool, "new", dOut, z0, z1).cyl(tool, "cut", dIn, `(${z0})-1 mm`, `(${z1})+1 mm`);
    if (op === "new") return this.add("body.rename", { body: tool, name: body });
    return this.add("solid.combine", { target: body, tools: [tool], operation: op, name: `${body} ring ${this.n}` });
  }
  run(file, extra = []) {
    const script = join(out, "scripts", `${file}.json`);
    mkdirSync(dirname(script), { recursive: true });
    writeFileSync(script, JSON.stringify({ commands: this.commands }, null, 1) + "\n");
    return solidcraft(["run", script, ...extra]);
  }
}

// ---------- the parts, placed as assembled ----------
export function handle() {
  const d = new Design();
  // Cartridge: front plug, motor sleeve and shaft seals in one print.
  const C = "Cartridge";
  d.cyl(C, "new", "plug_d", "z_sleeve", "0 mm")
    .cyl(C, "join", "tube_od", "0 mm", "collar_h")
    .cone(C, "join", "tube_od", "boot_d", "collar_h", "z_boss")
    .cyl(C, "join", "boss_d", "z_boss", "z_nose")
    .ring(C, "cut", "boss_d+2 mm", "boss_d-2*bead", "z_boss+1.2 mm", "z_boss+2.4 mm")
    .cyl(C, "cut", "motor_d+motor_gap", "z_sleeve-1 mm", "z_motor")
    .cyl(C, "cut", "coupler_d+1 mm", "z_motor-1 mm", "z_seal")
    .cyl(C, "cut", "shaft_seal_bore", "z_seal-1 mm", "z_seal+shaft_seal_w")
    .cyl(C, "cut", "rod_d+1 mm", "z_seal", "z_nose+1 mm");
  for (const z of ["z_ring1", "z_ring2"]) d.ring(C, "cut", "plug_d+2 mm", "groove_d", `${z}-groove_w/2`, `${z}+groove_w/2`);
  for (const s of [1, -1]) d.rod(C, "cut", "screw_pilot", [`${s}*(plug_d/2+1 mm)`, 0, "z_screw_f"], [-s, 0, 0], "screw_grip+1 mm");
  for (const s of [1, -1]) d.rod(C, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");

  // Chassis: carries the cell and board, plugs into the cartridge behind the motor.
  const H = "Chassis";
  d.cyl(H, "new", "chassis_d", "z_rear", "z_sleeve-0.2 mm")
    .cyl(H, "join", "motor_d+motor_gap-0.2 mm", "z_sleeve-1 mm", "z_sleeve+cap_len-0.3 mm")
    .cyl(H, "cut", "cell_d+0.3 mm", "z_bay_r", "z_bay_f", 0, "cell_y")
    .box(H, "cut", "-tube_od/2", "tube_od/2", "-tube_od/2", "-5.5 mm", "z_bay_r", "z_bay_f")
    .box(H, "cut", "-cell_d/2-0.15 mm", "cell_d/2+0.15 mm", "-6 mm", "cell_y", "z_bay_r", "z_bay_f")
    .box(H, "cut", "-pcb_w/2-0.1 mm", "pcb_w/2+0.1 mm", "pcb_y-pcb_t-0.1 mm", "pcb_y+0.1 mm", "z_rear-1 mm", "z_pcb")
    .box(H, "cut", "-pcb_w/2+0.8 mm", "pcb_w/2-0.8 mm", "pcb_y-0.1 mm", "tube_od", "z_rear-1 mm", "z_pcb+4 mm")
    .box(H, "cut", "-4 mm", "4 mm", "-3 mm", "tube_od", "z_sleeve-2 mm", "z_sleeve")
    .box(H, "cut", "-4 mm", "4 mm", "-3 mm", "4.2 mm", "z_sleeve-1 mm", "z_sleeve+cap_len")
    .box(H, "cut", "-4 mm", "4 mm", "pcb_y-pcb_t-0.1 mm", "tube_od", "z_pcb", "z_sleeve-1 mm")
    .box(H, "cut", "-3.5 mm", "3.5 mm", "2 mm", "pcb_y", "z_bay_r", "z_bay_f");
  // Raised ring: a cell put in backwards cannot reach the front contact.
  d.add("solid.cylinder", { diameter: "12 mm", base: [0, "cell_y", "z_bay_f-guard_h"], axis: "Z", height: "guard_h+0.5 mm", ...d.how(H, "join") })
    .add("solid.cylinder", { diameter: "7 mm", base: [0, "cell_y", "z_bay_f-guard_h-1 mm"], axis: "Z", height: "guard_h+1 mm", ...d.how(H, "cut") });
  for (const s of [1, -1]) d.rod(H, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");

  // Tail plug: seals the rear and holds the charging coil behind a thin floor.
  const T = "Tail plug";
  d.cyl(T, "new", "plug_d", "-tube_len", "-tube_len+tail_len")
    .cyl(T, "join", "tube_od", "-tube_len-tail_cap", "-tube_len")
    .cyl(T, "cut", "coil_rx_d+0.2 mm", "-tube_len-tail_cap+floor_t", "-tube_len+tail_len+1 mm");
  for (const z of ["z_ring3", "z_ring4"]) d.ring(T, "cut", "plug_d+2 mm", "groove_d", `${z}-groove_w/2`, `${z}+groove_w/2`);
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(T, "cut", "2.2 mm", [`(plug_d/2+1 mm)*${cx}`, `(plug_d/2+1 mm)*${cy}`, "z_screw_r"], [`-${cx}`, `-${cy}`, "0"], "dimple+1 mm");

  // Pressure vent, facing away from the button.
  d.rod(T, "cut", "vent_patch_d", [0, "-tube_od/2+vent_recess", "z_vent"], [0, -1, 0], "vent_recess+1 mm")
    .rod(T, "cut", "vent_hole_d", [0, "-tube_od/2-1 mm", "z_vent"], [0, 1, 0], "tube_od/2-coil_rx_d/2+2 mm");

  // Tube: bought, only cut to length and drilled.
  const U = "Tube (bought)";
  d.ring(U, "new", "tube_od", "tube_id", "-tube_len", "0 mm")
    .rod(U, "cut", "2.2 mm", ["-tube_od", 0, "z_screw_f"], [1, 0, 0], "2*tube_od");
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(U, "cut", "screw_pilot", ["0 mm", "0 mm", "z_screw_r"], [cx, cy, "0"], "tube_od");

  // Grip: outside the sealed tube, so it needs no seal. Carries the button magnet.
  const G = "Grip";
  d.cyl(G, "new", "grip_od", "z_grip", "0 mm")
    .box(G, "join", "-7.5 mm", "7.5 mm", "5 mm", "btn_y+btn_t+0.4 mm", "z_grip", "z_hall+12 mm")
    .cyl(G, "cut", "tube_od+0.3 mm", "z_grip-1 mm", "1 mm")
    .box(G, "cut", "-5.5 mm", "5.5 mm", "8 mm", "btn_y", "z_grip+hinge", "z_hall+8.5 mm")
    .box(G, "cut", "-5.5 mm", "5.5 mm", "btn_y+btn_t", "grip_od", "z_grip+hinge", "z_hall+8.5 mm")
    .box(G, "cut", "-5.5 mm", "-4.7 mm", "btn_y-0.5 mm", "grip_od", "z_grip+hinge", "z_hall+8.5 mm")
    .box(G, "cut", "4.7 mm", "5.5 mm", "btn_y-0.5 mm", "grip_od", "z_grip+hinge", "z_hall+8.5 mm")
    .box(G, "cut", "-5.5 mm", "5.5 mm", "btn_y-0.5 mm", "grip_od", "z_hall+7.5 mm", "z_hall+8.5 mm")
    .rod(G, "join", "8 mm", [0, "btn_y+0.2 mm", "z_hall"], [0, 1, 0], "magnet_t+0.8 mm")
    .rod(G, "cut", "magnet_d+0.1 mm", [0, "btn_y-1 mm", "z_hall"], [0, 1, 0], "magnet_t+1 mm");
  for (const s of [1, -1])
    d.rod(G, "cut", "2.2 mm", [`${s}*tube_od/4`, 0, "z_screw_f"], [s, 0, 0], "tube_od")
      .rod(G, "cut", "4.2 mm", [`${s}*(tube_od/2+0.15 mm+0.8 mm)`, 0, "z_screw_f"], [s, 0, 0], "tube_od");

  // Holds the inner shaft O-ring in and stops the rod if it is pushed sideways.
  d.ring("Seal retainer", "new", "coupler_d+0.9 mm", "rod_d+0.3 mm", "z_seal-retainer_t", "z_seal");

  // Boot: cast in silicone in the mould below.
  boot(d, "Boot (silicone)");

  // Stand-ins for bought parts, used for fit checks.
  const M = "Motor (bought)";
  d.cyl(M, "new", "motor_d", "z_motor-motor_len", "z_motor")
    .cyl(M, "join", "motor_shaft_d", "z_motor-0.5 mm", "z_motor+motor_stub");
  // Shaft end made from 3 mm stainless rod, joined to the shortened motor shaft.
  const R = "Shaft end";
  d.cyl(R, "new", "rod_d", "z_coupler+coupler_len/2", "z_tip")
    .box(R, "cut", "-rod_d", "rod_d", "rod_af/2", "rod_d", "z_boot", "z_tip+1 mm")
    .box(R, "cut", "-rod_d", "rod_d", "-rod_d", "-rod_af/2", "z_boot", "z_tip+1 mm")
    .box(R, "cut", "-rod_d", "rod_d", "rod_tip_t-rod_af/2", "rod_d", "z_tip-rod_tip_len", "z_tip+1 mm");
  const J = "Metal collar";
  d.cyl(J, "new", "coupler_d", "z_coupler", "z_coupler+coupler_len")
    .cyl(J, "cut", "motor_shaft_d", "z_coupler-1 mm", "z_coupler+coupler_len/2")
    .cyl(J, "cut", "rod_d", "z_coupler", "z_coupler+coupler_len+1 mm");
  const L = "Cell 14500 (bought)";
  d.cyl(L, "new", "cell_d", "z_cell-cell_len+1 mm", "z_cell-1 mm", 0, "cell_y").cyl(L, "join", "5.5 mm", "z_cell-1.5 mm", "z_cell", 0, "cell_y");
  d.box("Handle board", "new", "-pcb_w/2", "pcb_w/2", "pcb_y-pcb_t", "pcb_y", "z_pcb-pcb_len", "z_pcb");
  d.cyl("Receiver coil (bought)", "new", "coil_rx_d", "-tube_len-tail_cap+floor_t", "-tube_len-tail_cap+floor_t+coil_rx_t");
  return d;
}

function boot(d, B) {
  d.cyl(B, "new", "boot_d", "z_boss", "z_nose+0.5 mm")
    .cone(B, "join", "boot_d", "rod_d+3 mm", "z_nose+0.5 mm", "z_nose+0.5 mm+boot_cone")
    .cyl(B, "join", "rod_d+3 mm", "z_nose+0.4 mm+boot_cone", "z_boot");
  bootCore(d, B, "cut");
}
function bootCore(d, body, op) {
  d.cyl(body, op, "boss_d-boot_stretch", "z_boss-(1 mm)*" + (op === "cut" ? 1 : 0.5), "z_nose")
    .cone(body, op, "boss_d-3 mm", "rod_d+0.6 mm", "z_nose-0.1 mm", "z_nose+boot_cone-0.7 mm")
    .cyl(body, op, "rod_d-boot_stretch", "z_nose", "z_boot+" + (op === "cut" ? "1 mm" : "4 mm"));
  // The bead that sits in the groove of the boss.
  d.ring(body, op === "cut" ? "join" : "cut", "boss_d-boot_stretch+0.4 mm", "boss_d-2*bead-boot_stretch", "z_boss+1.3 mm", "z_boss+2.3 mm");
}

export function mould() {
  const d = new Design();
  // Core stands on its disc; the cup drops over it and the shaft pin centres it.
  const K = "Mould core";
  d.cyl(K, "new", "26 mm", "z_boss-4 mm", "z_boss");
  bootCore(d, K, "join");
  const Q = "Mould cup";
  d.cyl(Q, "new", "32 mm", "z_boss-3 mm", "z_boot+2.5 mm")
    .cyl(Q, "cut", "26.3 mm", "z_boss-4 mm", "z_boss")
    .cyl(Q, "cut", "boot_d", "z_boss-1 mm", "z_nose+0.5 mm")
    .cone(Q, "cut", "boot_d", "rod_d+3 mm", "z_nose+0.5 mm", "z_nose+0.5 mm+boot_cone")
    .cyl(Q, "cut", "rod_d+3 mm", "z_nose+0.4 mm+boot_cone", "z_boot")
    .cyl(Q, "cut", "rod_d-boot_stretch+0.2 mm", "z_boot-1 mm", "z_boot+4 mm");
  for (const s of [1, -1]) d.cyl(Q, "cut", "1.5 mm", "z_boot-1 mm", "z_boot+4 mm", `${s}*(rod_d/2+0.3 mm)`, 0);
  return d;
}

export function dock() {
  const d = new Design();
  const D = "Dock";
  d.cyl(D, "new", "dock_d", "0 mm", "6 mm")
    .cone(D, "join", "dock_d", "40 mm", "6 mm", "dock_h")
    .cyl(D, "join", "tube_od+0.8 mm+2*dock_wall", "dock_h-1 mm", "dock_h+dock_cup")
    .cyl(D, "cut", "tube_od+0.8 mm", "dock_h", "dock_h+dock_cup+1 mm")
    .cyl(D, "cut", "coil_tx_d+0.4 mm", "-1 mm", "dock_h-floor_t")
    .box(D, "cut", "-dock_d/2+3.3 mm", "-dock_d/2+3.3 mm+dock_pcb_l+0.6 mm", "-dock_pcb_w/2-0.3 mm", "dock_pcb_w/2+0.3 mm", "-1 mm", "dock_pcb_z+dock_pcb_t")
    .box(D, "cut", "-dock_d/2-1 mm", "-dock_d/2+4 mm", "-4.9 mm", "4.9 mm", "dock_pcb_z-3.7 mm", "dock_pcb_z+0.1 mm")
    .cyl(D, "cut", "dock_d-6 mm", "-1 mm", "dock_lid_t");
  // Flat face around the USB opening.
  d.box(D, "cut", "-dock_d/2-1 mm", "-dock_d/2+1.8 mm", "-dock_d/2", "dock_d/2", "-1 mm", "dock_h");
  // Drain slots at floor level, so no water stands around the tail.
  d.box(D, "cut", "-20 mm", "20 mm", "-2 mm", "2 mm", "dock_h", "dock_h+4 mm").box(D, "cut", "-2 mm", "2 mm", "-20 mm", "20 mm", "dock_h", "dock_h+4 mm");
  const lidHoles = [["cos(60 deg)", "sin(60 deg)"], ["cos(180 deg)", "sin(180 deg)"], ["cos(300 deg)", "sin(300 deg)"]].map(([x, y]) => [`-24 mm*${x}`, `24 mm*${y}`]);
  for (const [x, y] of lidHoles) d.cyl(D, "cut", "screw_pilot", "dock_lid_t-0.1 mm", "dock_lid_t+5 mm", x, y);
  const V = "Dock lid";
  d.cyl(V, "new", "dock_d-6.4 mm", "0 mm", "dock_lid_t-0.1 mm");
  for (const [x, y] of lidHoles) d.cyl(V, "cut", "2.4 mm", "-1 mm", "dock_lid_t+1 mm", x, y);
  d.box("Dock board", "new", "-dock_d/2+3.5 mm", "-dock_d/2+3.5 mm+dock_pcb_l", "-dock_pcb_w/2", "dock_pcb_w/2", "dock_pcb_z", "dock_pcb_z+dock_pcb_t");
  d.cyl("Transmitter coil (bought)", "new", "coil_tx_d", "dock_h-floor_t-coil_tx_t", "dock_h-floor_t");
  return d;
}

// Nine pins for finding a head's real socket, printed lying on a flat.
// Holes near the pin count the diameter step, holes at the far end count the flats step.
export const gaugeNames = [];
for (const i of [-1, 0, 1]) for (const j of [-1, 0, 1]) gaugeNames.push([`Gauge ${(3 + i / 10).toFixed(1)} x ${(2.2 + j / 10).toFixed(1)}`, i, j]);
export function gauge() {
  const d = new Design();
  gaugeNames.forEach(([N, i, j], k) => {
    const x = `${k * 14} mm`, af = `rod_af+${j}*0.1 mm`, dia = `rod_d+${i}*0.1 mm`;
    d.rod(N, "new", dia, [x, 0, `(${af})/2`], [0, 1, 0], "rod_head_len")
      .box(N, "cut", `${x}-5 mm`, `${x}+5 mm`, "-1 mm", "rod_head_len+1 mm", "-5 mm", "0 mm")
      .box(N, "cut", `${x}-5 mm`, `${x}+5 mm`, "-1 mm", "rod_head_len+1 mm", af, "9 mm")
      .box(N, "cut", `${x}-5 mm`, `${x}+5 mm`, "rod_head_len-rod_tip_len", "rod_head_len+1 mm", `${af}-(rod_af-rod_tip_t)`, "9 mm")
      .box(N, "join", `${x}-5.5 mm`, `${x}+5.5 mm`, "-16 mm", "0.5 mm", "0 mm", "2.5 mm");
    for (let n = 0; n <= i + 1; n++) d.cyl(N, "cut", "1.6 mm", "-1 mm", "4 mm", `${x}+${(n - 1) * 3} mm`, "-3 mm");
    for (let n = 0; n <= j + 1; n++) d.cyl(N, "cut", "1.6 mm", "-1 mm", "4 mm", `${x}+${(n - 1) * 3} mm`, "-13 mm");
  });
  return d;
}

// ---------- printing ----------
// Print orientation per part: the world direction that points up on the printer.
export const prints = {
  handle: { Cartridge: [0, 0, -1], Chassis: [0, 0, 1], "Tail plug": [0, 0, 1], Grip: [0, 0, 1], "Seal retainer": [0, 0, 1] },
  mould: { "Mould core": [0, 0, 1], "Mould cup": [0, 0, -1] },
  dock: { Dock: [0, 0, 1], "Dock lid": [0, 0, 1] },
  gauge: Object.fromEntries(gaugeNames.map(([n]) => [n, [0, 0, 1]])),
};
const mesh = { chord: 0.02, flat_faces: "compact", curved_faces: "chord" };
const slug = (s) => s.toLowerCase().replace(/ /g, "-");

if (isMain) {
  for (const f of ["step", "stl", "design"]) mkdirSync(join(out, f), { recursive: true });
  // The four designs do not depend on each other, so they build side by side.
  await Promise.all(Object.entries({ handle, mould, dock, gauge }).map(async ([file, make]) => {
    const design = join(out, "design", `${file}.sc`);
    await make().run(file, ["--quiet", "--save", design, "--out", join(out, "step", `${file}.step`)]);
    // Turn each printed part to its print direction and export it alone.
    const steps = [];
    if (file === "gauge") steps.push({ command: "file.export", params: { path: join(out, "stl", "gauge-pins.stl"), ...mesh } });
    else for (const [body, up] of Object.entries(prints[file])) {
      if (up[2] < 0) steps.push({ command: "solid.move", params: { bodies: [body], axis: [1, 0, 0], angle: 180, name: `Turn ${body}` } });
      steps.push({ command: "file.export", params: { path: join(out, "stl", `${slug(body)}.stl`), bodies: [body], ...mesh } });
    }
    await solidcraft(["run", "-", "--in", design, "--quiet"], JSON.stringify({ commands: steps }));
    console.log("built", file);
  }));
}
