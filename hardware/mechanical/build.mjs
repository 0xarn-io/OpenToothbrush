// Builds the OpenToothbrush mechanical design with SolidCraft.
//   node build.mjs                      build, check and export everything
//   node build.mjs --param "tube_id=20 mm"   try another value, repeatable
//   node build.mjs --out DIR            write somewhere other than this folder
//   node build.mjs --only handle-plus   build one design, repeatable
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
const only = [];
let out = here;
for (let i = 0; i < args.length; i++) {
  if (args[i] === "--param") overrides.push(args[++i]);
  else if (args[i] === "--out") out = resolve(args[++i]);
  else if (args[i] === "--only") only.push(args[++i]);
  else throw new Error(`unknown option ${args[i]}`);
}
const installed = "C:/Program Files/SolidCraft/solidcraft-cli.exe";
const cli = process.env.SOLIDCRAFT_CLI ?? (existsSync(installed) ? installed : "solidcraft-cli");
const params = JSON.parse(readFileSync(join(here, "params.json"), "utf8"));
const plusParams = JSON.parse(readFileSync(join(here, "params-plus.json"), "utf8"));
for (const o of overrides) {
  const at = o.indexOf("=");
  const name = o.slice(0, at).trim();
  const set = [params, plusParams].find((p) => name in p);
  if (!set) throw new Error(`unknown parameter ${name}`);
  set[name][0] = o.slice(at + 1).trim();
}

const exec = promisify(execFile);
export function solidcraft(argv, input) {
  const job = exec(cli, argv, { encoding: "utf8", maxBuffer: 1 << 28 });
  if (input !== undefined) job.child.stdin.end(input);
  return job.then((r) => r.stdout);
}

// ---------- small command builder ----------
class Design {
  constructor(own = {}) {
    this.commands = [];
    this.n = 0;
    for (const [name, [expression, comment]] of Object.entries(params))
      this.add("parameters.add", { name, expression: String(own[name] ?? expression), comment });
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
  // Flat bar of width w between two points whose distance apart is len.
  bar(body, op, [ax, ay], [bx, by], w, len, z, t) {
    const nx = `(${ay}-(${by}))/(${len})*(${w})/2`, ny = `((${bx})-(${ax}))/(${len})*(${w})/2`;
    const at = (x, y, s) => [`(${x})${s}${nx}`, `(${y})${s}${ny}`];
    const name = `${body} outline ${++this.n}`;
    this.add("sketch.create", { plane: "XY", offset: z, name });
    this.add("sketch.line", { points: [at(ax, ay, "+"), at(bx, by, "+"), at(bx, by, "-"), at(ax, ay, "-")], closed: true });
    this.add("sketch.finish", {});
    return this.add("solid.extrude", { sketch: name, distance: t, ...this.how(body, op) });
  }
  ring(body, op, dOut, dIn, z0, z1) {
    const tool = `tool${++this.n}`;
    this.cyl(tool, "new", dOut, z0, z1).cyl(tool, "cut", dIn, `(${z0})-1 mm`, `(${z1})+1 mm`);
    if (op === "new") return this.add("body.rename", { body: tool, name: body });
    return this.add("solid.combine", { target: body, tools: [tool], operation: op, name: `${body} ring ${this.n}` });
  }
  // Prism with the given outline. Plane XY: points are x, y and it runs from z0 to z1.
  // Plane XZ: points are x, z and it runs from y = z0 to y = z1.
  prism(body, op, plane, points, z0, z1) {
    const name = `${body} outline ${++this.n}`;
    this.add("sketch.create", { plane, offset: z0, name });
    this.add("sketch.line", { points: plane === "XZ" ? points.map(([x, z]) => [x, `-(${z})`]) : points, closed: true });
    this.add("sketch.finish", {});
    return this.add("solid.extrude", { sketch: name, distance: `(${z1})-(${z0})`, ...this.how(body, op) });
  }
  // O-ring groove. The side that would print as a ledge in mid-air gets a 45 degree chamfer;
  // the other side stays square, because pushing the part into the tube presses the ring on it.
  // Side: -1 for parts printed upside down, 1 for the others.
  groove(body, z, side, x = 0) {
    const t = `${body} groove ${++this.n}`, e = `(${z})+(${side})*groove_w/2`, c = `${t} cone`;
    const lo = side < 0 ? `${e}-groove_ch` : e, hi = side < 0 ? e : `${e}+groove_ch`;
    this.cyl(t, "new", "plug_d+2 mm", `(${z})-groove_w/2`, `(${z})+groove_w/2`, x).cyl(t, "cut", "groove_d", `(${z})-5 mm`, `(${z})+5 mm`, x)
      .add("solid.combine", { target: body, tools: [t], operation: "cut", name: t });
    const wide = "plug_d", slim = "plug_d-2*groove_ch";
    this.cyl(c, "new", "plug_d+2 mm", lo, hi, x)
      .add("solid.cone", { diameter: side < 0 ? wide : slim, top_diameter: side < 0 ? slim : wide, base: [x, 0, lo], height: "groove_ch", axis: "Z", ...this.how(c, "cut") });
    return this.add("solid.combine", { target: body, tools: [c], operation: "cut", name: c });
  }
  run(file, extra = []) {
    const script = join(out, "scripts", `${file}.json`);
    mkdirSync(dirname(script), { recursive: true });
    writeFileSync(script, JSON.stringify({ commands: this.commands }, null, 1) + "\n");
    return solidcraft(["run", script, ...extra]);
  }
}

// ---------- the parts, placed as assembled ----------
// Cartridge B, Sonicare-type. The motor bay (plug and motor sleeve) stays the same for every
// sonic brand. The front, the shaft end and the boot change with the brush head.
function cartridgeB(d) {
  const C = "Cartridge B";
  d.cyl(C, "new", "plug_d", "z_sleeve", "0 mm")
    .cyl(C, "join", "tube_od", "0 mm", "collar_h")
    .cyl(C, "cut", "motor_d+motor_gap", "z_sleeve-1 mm", "z_motor")
    .cyl(C, "cut", "coupler_d+1 mm", "z_motor-1 mm", "collar_h+1 mm");
  for (const [x, y] of frontScrews) d.cyl(C, "cut", "screw_pilot", "collar_h-7 mm", "collar_h+1 mm", x, y);
  const F = "Front B";
  d.cone(F, "new", "tube_od", "boot_d", "collar_h", "z_boss")
    .cyl(F, "join", "boss_d", "z_boss-0.5 mm", "z_nose")
    .cyl(F, "join", "coupler_d+0.9 mm", "z_seal", "collar_h+0.5 mm") // centres it in the motor bay
    .ring(F, "cut", "boss_d+2 mm", "boss_d-2*bead", "z_boss+1.2 mm", "z_boss+2.4 mm")
    .ring(F, "cut", "face_ring_id+3.2 mm", "face_ring_id-0.1 mm", "collar_h-0.5 mm", "collar_h+face_ring_depth")
    .cyl(F, "cut", "shaft_seal_bore", "z_seal-1 mm", "z_seal+shaft_seal_w")
    .cyl(F, "cut", "rod_d+1 mm", "z_seal", "z_nose+1 mm");
  for (const [x, y] of frontScrews) d.cyl(F, "cut", "2.3 mm", "collar_h-1 mm", "z_boss+1 mm", x, y).cyl(F, "cut", "4.2 mm", "collar_h+1.6 mm", "z_boss", x, y);
  for (const z of ["z_ring1", "z_ring2"]) d.groove(C, z, -1);
  for (const s of [1, -1]) d.rod(C, "cut", "screw_pilot", [`${s}*(plug_d/2+1 mm)`, 0, "z_screw_f"], [-s, 0, 0], "screw_grip+1 mm");
  for (const s of [1, -1]) d.rod(C, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");

  // Holds the inner shaft O-ring in and stops the rod if it is pushed sideways.
  d.ring("Seal retainer", "new", "coupler_d+0.9 mm", "rod_d+0.3 mm", "z_seal-retainer_t", "z_seal");
  // Fills the length cartridge A needs and this one does not.
  d.ring("Motor spacer", "new", "motor_d-0.2 mm", "motor_d-4 mm", "z_sleeve+cap_len", "z_motor-motor_len-0.3 mm");
  boot(d, "Boot B (silicone)");

  // Stand-ins for bought parts, used for fit checks.
  const M = "Motor B (bought)";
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
  return d;
}

// Cartridge A, Oral-B classic: a motor turns a crank, and a link rocks the shaft.
// The shaft sits off the tube axis. Motor and linkage go in from the open sides;
// the tube then closes them in.
// With plus, the motor is turned by 90 degrees so that the display fits over its flat side. The motor
// then lies on one arm and goes in from the rear.
function cartridgeA(d, plus = false) {
  const C = plus ? "Cartridge plus" : "Cartridge A", y = "ob_y";
  const wx = "(motor_a_t/2+0.1 mm)", wn = "5.6 mm", wh = "(crank_od/2+0.5 mm)", ze = "z_sleeve+cap_len";
  const mirrored = (half) => [...half, ...[...half].reverse().map(([x, z]) => [`-${x}`, z])];
  d.cyl(C, "new", "plug_d", "z_sleeve", "0 mm")
    .cyl(C, "join", "tube_od", "0 mm", "ob_face");
  if (plus) d.prism(C, "cut", "XZ", mirrored([[wx, "z_plug_a"], [wx, `z_motor_a+2 mm+(${wx}-${wh})`], [wh, "z_motor_a+2 mm"]]), "-tube_od", "tube_od")
    .box(C, "cut", "-tube_od", "tube_od", "-motor_a_t/2-0.1 mm", "tube_od", "z_sleeve-1 mm", "z_motor_a");
  else d
    // Window for motor and linkage, open at both sides and at the rear. The two arms thicken at
    // 45 degrees towards their ends, where the chassis collar and its pins sit: no support needed.
    .prism(C, "cut", "XZ", mirrored([[wx, "z_plug_a"], [wx, ze], [wn, `${ze}-(${wx}-${wn})`], [wn, "z_sleeve-1 mm"]]), "-tube_od", "tube_od")
    // Plate the motor face rests on, on 45 degree brackets so that it prints without support.
    .box(C, "join", "-motor_a_t/2-0.2 mm", "motor_a_t/2+0.2 mm", "-6.4 mm", "6.4 mm", "z_motor_a", `z_motor_a+2 mm+(${wx}-${wh})`)
    .prism(C, "cut", "XZ", mirrored([[wx, `z_motor_a+2 mm+(${wx}-${wh})`], [wh, "z_motor_a+2 mm"]]), "-6.5 mm", "6.5 mm")
    .cyl(C, "cut", "crank_od+1 mm", "z_motor_a-1 mm", "z_motor_a+3 mm")
    .box(C, "cut", "-crank_od/2-0.5 mm", "crank_od/2+0.5 mm", "0 mm", "tube_od", "z_motor_a-1 mm", "z_motor_a+3 mm");
  if (plus) d.cyl(C, "cut", "crank_od+1 mm", "z_motor_a-1 mm", "z_motor_a+3 mm")
    .rod(C, "cut", "2.3 mm", [0, "-7 mm", "z_pin"], [0, -1, 0], "6 mm");
  d.cyl(C, "cut", "motor_d+motor_gap", "z_sleeve-1 mm", "z_sleeve+cap_len+1 mm")
    .cyl(C, "cut", "rod_a_d+0.4 mm", "z_plug_a-1 mm", "ob_face+1 mm", 0, y)
    .cyl(C, "cut", "seal_a_bore", "ob_face-3 mm", "ob_face-1.5 mm", 0, y)
    .cyl(C, "cut", "bush_od+0.05 mm", "z_plug_a-1 mm", "ob_face-3 mm", 0, y);
  for (const z of ["z_ring1", "z_ring2"]) d.groove(C, z, -1);
  for (const s of [1, -1]) d.rod(C, "cut", "screw_pilot", [`${s}*(plug_d/2+1 mm)`, 0, "z_screw_f"], [-s, 0, 0], "screw_grip+1 mm");
  if (!plus) for (const s of [1, -1]) d.rod(C, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");
  for (const [x, yy] of neckScrews) d.cyl(C, "cut", "screw_pilot", "ob_face-7 mm", "ob_face+1 mm", x, yy);

  neckA(d);
  bootA(d, "Boot A (silicone)");
  driveA(d);
  if (plus) d.add("solid.move", { bodies: ["Motor A (bought)", "Motor shim", "Motor shim 2"], axis: [0, 0, 1], origin: [0, 0, 0], angle: 90, name: "Turn the motor" });
  return d;
}

// Three M2 screws hold the front of either cartridge.
const frontScrews = [["0 mm", "8.6 mm"], ["8.2 mm", "-3 mm"], ["-8.2 mm", "-3 mm"]];
const neckScrews = [["0 mm", "-8.6 mm*ob_y/abs(ob_y)"], ["8.2 mm", "3 mm*ob_y/abs(ob_y)"], ["-8.2 mm", "3 mm*ob_y/abs(ob_y)"]];
function neckA(d) {
  const y = "ob_y";
  // Fixed neck: separate, because its real shape and key are unknown.
  const K = "Neck A";
  d.cyl(K, "new", "tube_od", "ob_face", "ob_face+neck_base")
    .cyl(K, "join", "ob_neck_d", "ob_face+neck_base-0.5 mm", "z_neck", 0, y)
    .cyl(K, "cut", "boot_a_flange+0.4 mm", "ob_face-1 mm", "ob_face+boot_a_t-boot_a_nip", 0, y)
    .cyl(K, "cut", "ob_neck_d-2*neck_wall", "ob_face", "z_neck+1 mm", 0, y);
  for (const [x, yy] of neckScrews) d.cyl(K, "cut", "2.3 mm", "ob_face-1 mm", "ob_face+neck_base+1 mm", x, yy).cyl(K, "cut", "4.2 mm", "ob_face+neck_base-1.4 mm", "ob_face+neck_base+1 mm", x, yy);
  // Drain slots at the foot of the neck, so water does not stay around the boot.
  d.box(K, "cut", "-1 mm", "1 mm", "-tube_od", "ob_y", "ob_face+neck_base-0.6 mm", "ob_face+neck_base+3 mm")
    .box(K, "cut", "-ob_neck_d", "ob_neck_d", "ob_y-1 mm", "ob_y+1 mm", "ob_face+neck_base", "ob_face+neck_base+3 mm");
}

// Glued: made at home. A flat filed on the shaft and epoxy hold the rocker, epoxy alone the crank.
function shaftHole(d, O, z, glued) {
  if (!glued) return d.cyl(O, "cut", "rod_a_d", "z_rocker-1 mm", "z_rocker+rocker_t+1 mm", 0, "ob_y")
    .rod(O, "cut", "cross_pin_d+0.05 mm", [0, "ob_y-5 mm", "z_rocker+rocker_t/2"], [0, 1, 0], "10 mm");
  return d.cyl(O, "cut", "rod_a_d+0.1 mm", z, "z_rocker+rocker_t+1 mm", 0, "ob_y")
    .box(O, "join", "rod_a_d/2-shaft_flat+0.05 mm", "rod_a_d/2+0.3 mm", "ob_y-1.4 mm", "ob_y+1.4 mm", "z_rocker", "z_rocker+rocker_t")
    .rod(O, "cut", "1.2 mm", [0, "ob_y", "z_rocker+0.8 mm"], [0, -1, 0], "5 mm"); // lets air and spare glue out
}
function linkDrive(d, y, glued) {
  const O = glued ? "Glued rocker" : "Rocker", K = glued ? "Glued crank" : "Crank";
  d.cyl(O, "new", "rocker_hub", "z_rocker", "z_rocker+rocker_t", 0, y)
    .cyl(O, "join", "4.6 mm", "z_rocker", "z_rocker+rocker_t", "rk_x", "rk_y")
    .bar(O, "join", ["0 mm", y], ["rk_x", "rk_y"], "4.6 mm", "rocker_r", "z_rocker", "rocker_t")
    .cyl(O, "join", "race_d", "z_rocker+rocker_t-0.1 mm", "z_rocker+rocker_t+race_h", 0, y);
  shaftHole(d, O, "z_rocker-1 mm", glued)
    .cyl(O, "cut", "link_pin_d", "z_rocker-1 mm", "z_rocker+rocker_t+1 mm", "rk_x", "rk_y");
  const I = "Link";
  d.cyl(I, "new", "4.4 mm", "z_link", "z_link+link_t", "cp_x", "cp_y")
    .cyl(I, "join", "4.4 mm", "z_link", "z_link+link_t", "rk_x", "rk_y")
    .bar(I, "join", ["cp_x", "cp_y"], ["rk_x", "rk_y"], "4.4 mm", "link_l", "z_link", "link_t")
    .cyl(I, "cut", "link_pin_d+0.1 mm", "z_link-1 mm", "z_link+link_t+1 mm", "cp_x", "cp_y")
    .cyl(I, "cut", "link_pin_d+0.1 mm", "z_link-1 mm", "z_link+link_t+1 mm", "rk_x", "rk_y");
  // Glued version: bought dowel pins, 2 x 8 mm in the rocker and 2 x 5 mm in the crank.
  d.cyl("Rocker pin", "new", "link_pin_d", "z_link", glued ? "z_link+8 mm" : "z_rocker+rocker_t", "rk_x", "rk_y");
  const p0 = glued ? "z_link+link_t-5 mm" : "z_crank+crank_grip";
  d.cyl(K, "new", "crank_od", "z_crank", "z_crank+crank_t").cyl(K, "cut", "link_pin_d", p0, "z_crank+crank_t+1 mm", "cp_x", "cp_y");
  shaftBore(d, K, "crank_od", glued);
  d.cyl("Crank pin", "new", "link_pin_d", p0, "z_link+link_t", "cp_x", "cp_y");
}
// Hole for the motor shaft. The side hole takes an M2 set screw on a filed flat. In the glued version it
// lets air and spare glue out, and the screw is only there in case the glue slips.
function shaftBore(d, K, od, glued) {
  d.cyl(K, "cut", glued ? "motor_shaft_a_d+0.1 mm" : "motor_shaft_a_d", "z_crank-1 mm", "z_crank+crank_grip")
    .rod(K, "cut", "screw_pilot", [0, 0, glued ? "z_crank+crank_grip*0.6" : "z_crank+crank_grip/2"], ["-cos(crank_a)", "-sin(crank_a)", "0"], od);
}
// The slot is closed on the side of the brush shaft. It reaches past the shaft, so the plate lies behind it.
function slotDrive(d, y) {
  const O = "Slotted rocker", foot = "z_rocker-slot_floor-slot_t", face = `${foot}-0.5 mm`;
  const on = (r) => [`sp_x/sp_d*(${r})`, `${y}+(sp_y-ob_y)/sp_d*(${r})`];
  const far = "-ob_y+slot_r", near = "-ob_y-slot_r", ceil = "z_rocker-slot_floor";
  d.cyl(O, "new", "slot_w", foot, "z_rocker", 0, y)
    .cyl(O, "join", "slot_w", foot, "z_rocker", ...on(far))
    .bar(O, "join", ["0 mm", y], on(far), "slot_w", far, foot, "slot_floor+slot_t")
    .cyl(O, "join", "rocker_hub", "z_rocker-0.5 mm", "z_rocker+rocker_t", 0, y)
    .cyl(O, "join", "race_d", "z_rocker+rocker_t-0.1 mm", "z_rocker+rocker_t+race_h", 0, y);
  shaftHole(d, O, "z_rocker", true)
    .cyl(O, "cut", "slot_brg_d+slot_gap", `${foot}-1 mm`, ceil, ...on(near))
    .cyl(O, "cut", "slot_brg_d+slot_gap", `${foot}-1 mm`, ceil, ...on(far))
    .bar(O, "cut", on(near), on(far), "slot_brg_d+slot_gap", "2*slot_r", `${foot}-1 mm`, "slot_t+1 mm");
  // Crank pin: a bought 2 x 8 mm dowel pin. It lies beside the motor shaft, too close for a printed
  // wall between them, so the two holes are joined and epoxy fills the gap.
  const K = "Slot crank", B = "Crank bearing (bought)", top = `${ceil}-0.3 mm`, p0 = `${top}-8 mm`;
  d.cyl(K, "new", "slot_od", "z_crank", face)
    .cyl(K, "join", "3 mm", `${face}-0.1 mm`, `${face}+0.3 mm`, "sp_x", "sp_y") // touches only the inner ring
    .cyl(K, "cut", "link_pin_d", p0, "z_rocker", "sp_x", "sp_y")
    .bar(K, "cut", ["0 mm", "0 mm"], ["sp_x", "sp_y"], "1 mm", "slot_r", p0, `z_crank+crank_grip-(${p0})`);
  shaftBore(d, K, "slot_od", true);
  d.cyl("Slot crank pin", "new", "link_pin_d", p0, top, "sp_x", "sp_y");
  d.cyl(B, "new", "slot_brg_d", `${face}+0.3 mm`, `${face}+0.3 mm+slot_brg_t`, "sp_x", "sp_y")
    .cyl(B, "cut", "link_pin_d", `${face}-1 mm`, "z_rocker+1 mm", "sp_x", "sp_y");
}

// Linkage, motor, shaft and bearings, drawn at crank angle crank_a. The bench rig uses the same ones.
// With slot, a ball bearing on the crank pin runs in a slotted rocker instead: no link.
function driveA(d, slot = false, glued = false) {
  const y = "ob_y";
  (slot ? slotDrive : linkDrive)(d, y, glued);

  // Two, one on each side of the terminals. They go in behind the motor once the crank pin is in the link.
  const w0 = "z_motor_a-motor_a_len-motor_a_slide-0.2 mm", w1 = "z_motor_a-motor_a_len-0.2 mm";
  for (const [W, inner, outer] of [["Motor shim", "3.6 mm", "motor_a_t/2-0.1 mm"], ["Motor shim 2", "-3.6 mm", "-motor_a_t/2+0.1 mm"]])
    d.cyl(W, "new", "motor_a_w-0.2 mm", w0, w1)
      .box(W, "cut", inner[0] === "-" ? inner : "-tube_od", inner[0] === "-" ? "tube_od" : inner, "-tube_od", "tube_od", `${w0}-1 mm`, `${w1}+1 mm`)
      .box(W, "cut", inner[0] === "-" ? "-tube_od" : outer, inner[0] === "-" ? outer : "tube_od", "-tube_od", "tube_od", `${w0}-1 mm`, `${w1}+1 mm`);

  // Stand-ins for bought and metal parts.
  const M = "Motor A (bought)";
  d.cyl(M, "new", "motor_a_w", "z_motor_a-motor_a_len", "z_motor_a")
    .box(M, "cut", "motor_a_t/2", "tube_od", "-tube_od", "tube_od", "z_motor_a-motor_a_len-1 mm", "z_motor_a+1 mm")
    .box(M, "cut", "-tube_od", "-motor_a_t/2", "-tube_od", "tube_od", "z_motor_a-motor_a_len-1 mm", "z_motor_a+1 mm")
    .cyl(M, "join", "motor_boss_d", "z_motor_a-0.5 mm", "z_motor_a+motor_boss_l")
    .cyl(M, "join", "motor_boss_d", "z_motor_a-motor_a_len-1.6 mm", "z_motor_a-motor_a_len+0.5 mm")
    .cyl(M, "join", "motor_shaft_a_d", "z_motor_a-0.5 mm", glued ? "z_motor_a+motor_shaft_a_l" : "z_crank+crank_grip-0.2 mm");
  for (const [a, b] of [["-9.2 mm", "-6.6 mm"], ["6.6 mm", "9.2 mm"]]) d.box(M, "join", "-3 mm", "3 mm", a, b, "z_motor_a-motor_a_len-motor_tag_l", "z_motor_a-motor_a_len+0.5 mm");
  const R = "Shaft A";
  d.cyl(R, "new", "rod_a_d", "z_rocker", "z_neck", 0, y)
    .cyl(R, "join", "ob_shaft_d", "z_neck-0.5 mm", "z_neck+ob_shaft_len", 0, y)
    .box(R, "cut", "-rod_a_d", "rod_a_d", `${y}+ob_flat_t-ob_shaft_d/2`, `${y}+rod_a_d`, "z_neck+ob_shaft_len-ob_flat_len", "z_neck+ob_shaft_len+1 mm");
  if (glued) {
    // A flat for the rocker, and a printed ring glued on in front of the block: no groove, no cross hole.
    d.box(R, "cut", "rod_a_d/2-shaft_flat", "rod_a_d", `${y}-rod_a_d`, `${y}+rod_a_d`, "z_rocker-1 mm", "z_rocker+rocker_t")
      .cyl("Shaft collar", "new", "5.8 mm", "ob_face+0.1 mm", "ob_face+6.1 mm", 0, y).cyl("Shaft collar", "cut", "rod_a_d+0.1 mm", "ob_face", "ob_face+7 mm", 0, y);
  } else d.rod(R, "cut", "cross_pin_d", [0, `${y}-5 mm`, "z_rocker+rocker_t/2"], [0, 1, 0], "10 mm");
  // Groove for a 2.3 mm E-clip against the front face: with the cross-pin it holds the shaft both ways.
  if (!glued) d.cyl("clip tool", "new", "6 mm", "ob_face+0.1 mm", "ob_face+0.8 mm", 0, y).cyl("clip tool", "cut", "2.3 mm", "ob_face-1 mm", "ob_face+2 mm", 0, y)
    .add("solid.combine", { target: R, tools: ["clip tool"], operation: "cut", name: "E-clip groove" });
  // Two ball bearings at each end. The spacer pushes the front pair home and keeps it there.
  const seat = "ob_face-3 mm-bush_l";
  for (const [n, z] of [["Bearings front", seat], ["Bearings rear", "z_plug_a"]])
    d.cyl(n, "new", "bush_od", z, `${z}+bush_l`, 0, y).cyl(n, "cut", "rod_a_d", `${z}-1 mm`, `${z}+bush_l+1 mm`, 0, y);
  d.cyl("Bearing spacer", "new", "bush_od-0.2 mm", "z_plug_a+bush_l", seat, 0, y).cyl("Bearing spacer", "cut", "4.7 mm", "z_plug_a", "ob_face", 0, y);
  return d;
}

// Boot A: a gasket flange under the neck, a thin sleeve that twists, and a cuff that grips the shaft.
function bootA(d, B, x = 0, y = "ob_y") {
  d.cyl(B, "new", "boot_a_flange", "ob_face", "ob_face+boot_a_t", x, y)
    .cyl(B, "join", "rod_a_d+0.6 mm+2*boot_a_wall", "ob_face", "z_cuff+boot_a_cuff", x, y);
  bootACore(d, B, "cut", x, y);
}
function bootACore(d, body, op, x, y) {
  const lead = op === "cut" ? "1 mm" : "0.3 mm";
  d.cyl(body, op, "7 mm", `ob_face-(${lead})`, "ob_face+1 mm", x, y) // room for the E-clip on the shaft
    .cyl(body, op, "rod_a_d+0.6 mm", "ob_face", "z_cuff", x, y)
    .cyl(body, op, "rod_a_d-boot_stretch", "z_cuff-0.1 mm", `z_cuff+boot_a_cuff+${op === "cut" ? "1 mm" : "4 mm"}`, x, y);
}
export function mouldA() {
  const d = new Design();
  const K = "Mould A core", Q = "Mould A cup";
  d.cyl(K, "new", "22 mm", "ob_face-4 mm", "ob_face");
  bootACore(d, K, "join", 0, 0);
  d.cyl(Q, "new", "28 mm", "ob_face-3 mm", "z_cuff+boot_a_cuff+2.5 mm")
    .cyl(Q, "cut", "22.3 mm", "ob_face-4 mm", "ob_face")
    .cyl(Q, "cut", "boot_a_flange", "ob_face-1 mm", "ob_face+boot_a_t")
    .cyl(Q, "cut", "rod_a_d+0.6 mm+2*boot_a_wall", "ob_face", "z_cuff+boot_a_cuff")
    .cyl(Q, "cut", "rod_a_d-boot_stretch+0.2 mm", "z_cuff", "z_cuff+boot_a_cuff+4 mm");
  for (const s of [1, -1]) d.cyl(Q, "cut", "1.4 mm", "z_cuff+boot_a_cuff-1 mm", "z_cuff+boot_a_cuff+4 mm", `${s}*(rod_a_d/2+0.2 mm)`, 0);
  return d;
}

// The three parts of the drive that should be metal in a brush that is used, for a machine shop.
export function metalParts() {
  return driveA(new Design()).add("solid.remove", { bodies: ["Rocker pin", "Crank pin", "Motor shim", "Motor shim 2", "Motor A (bought)", "Shaft A", "Bearings front", "Bearings rear", "Bearing spacer"] });
}

// Cartridge A's drive in the open: same motor, linkage, shaft, bearing and seal positions.
// Its drive is made at home: glued, with bought dowel pins and an uncut motor shaft. That takes a longer
// crank and rocker hub than cartridge A's, set here. It lies on its base, open side up. Neck A can be screwed to its front.
const rigSizes = { rocker_t: "8 mm", crank_grip: "6.9 mm", crank_t: "10.4 mm" };
export const benchRigSlot = () => benchRig(true);
export function benchRig(slot = false) {
  const d = new Design(rigSizes), B = "Bench rig", y = "ob_y", back = "z_motor_a-motor_a_len-motor_a_slide-0.1 mm";
  d.box(B, "new", "-16 mm", "16 mm", "-15 mm", "-11.5 mm", `${back}-4 mm`, "ob_face")
    // Motor cradle: the same front plate and slot as the cartridge.
    .box(B, "join", "-motor_a_t/2-3 mm", "motor_a_t/2+3 mm", "-12 mm", "2 mm", `${back}-4 mm`, "z_motor_a+2 mm")
    .box(B, "cut", "-motor_a_t/2-0.1 mm", "motor_a_t/2+0.1 mm", "-motor_a_w/2-0.1 mm", "tube_od", `${back}-0.3 mm`, "z_motor_a")
    .cyl(B, "cut", "crank_od+1 mm", "z_motor_a-1 mm", "z_motor_a+3 mm")
    .box(B, "cut", "-crank_od/2-0.5 mm", "crank_od/2+0.5 mm", "0 mm", "tube_od", "z_motor_a-1 mm", "z_motor_a+3 mm")
    .box(B, "cut", "-6 mm", "6 mm", "-9.7 mm", "tube_od", `${back}-5 mm`, `${back}+1 mm`)
    // Groove under the base for a cable tie over the motor.
    .box(B, "cut", "-17 mm", "17 mm", "-16 mm", "-13 mm", "z_motor_a-motor_a_len/2-3 mm", "z_motor_a-motor_a_len/2+3 mm")
    // Shaft block, with the cartridge's front face for the neck.
    .box(B, "join", "-9 mm", "9 mm", "-12 mm", "0 mm", "z_plug_a", "ob_face")
    .cyl(B, "join", "tube_od", "ob_face-8 mm", "ob_face")
    .box(B, "join", "-9 mm", "9 mm", "-13 mm", "-8 mm", "ob_face-8 mm", "ob_face")
    .cyl(B, "cut", "rod_a_d+0.4 mm", "z_plug_a-1 mm", "ob_face+1 mm", 0, y)
    // The same bearing and seal seats as the cartridge.
    .cyl(B, "cut", "seal_a_bore", "ob_face-3 mm", "ob_face-1.5 mm", 0, y)
    .cyl(B, "cut", "bush_od+0.05 mm", "z_plug_a-1 mm", "ob_face-3 mm", 0, y);
  for (const [x, yy] of neckScrews) d.cyl(B, "cut", "screw_pilot", "ob_face-7 mm", "ob_face+1 mm", x, yy);
  for (const s of [1, -1]) d.rod(B, "cut", "4 mm", [`${s}*12.8 mm`, "-16 mm", "z_plug_a+4 mm"], [0, 1, 0], "6 mm");
  neckA(d);
  return driveA(d, slot, true);
}
// Slips between motor and crank while the glue sets.
export function crankGauge() {
  const G = "Crank gauge";
  return new Design().box(G, "new", "-8 mm", "8 mm", "-6 mm", "18 mm", "0 mm", "crank_gap")
    .cyl(G, "cut", "motor_boss_d+0.4 mm", "-1 mm", "5 mm").box(G, "cut", "-motor_boss_d/2-0.2 mm", "motor_boss_d/2+0.2 mm", "-8 mm", "0 mm", "-1 mm", "5 mm");
}

// Try the seals and tight holes before printing a whole cartridge. Printed like the real ones.
export function fitTests() {
  const d = new Design(), b = "8 mm";
  // Two short plugs with the real O-ring grooves: they close both ends of a tube offcut.
  ["Seal plug 1", "Seal plug 2"].forEach((P, k) => {
    d.add("solid.cylinder", { diameter: "plug_d", base: [`${30 * k} mm`, 0, "3 mm"], height: "10.5 mm", axis: "Z", ...d.how(P, "new") })
      .cyl(P, "join", "tube_od+4 mm", "0 mm", "3 mm", `${30 * k} mm`, 0);
    for (const z of ["6 mm", "9.5 mm"]) d.groove(P, z, 1, `${30 * k} mm`);
  });
  // Holes, face down: one to three dots, smallest to largest.
  const F = "Fit block";
  d.box(F, "new", "0 mm", "50 mm", "20 mm", "42 mm", "0 mm", b);
  // Shaft seat as in cartridge A: hole, O-ring seat, bush.
  d.cyl(F, "cut", "rod_a_d+0.4 mm", "-1 mm", "9 mm", "6 mm", "31 mm").cyl(F, "cut", "seal_a_bore", "1.5 mm", "3 mm", "6 mm", "31 mm").cyl(F, "cut", "bush_od+0.05 mm", "3 mm", "9 mm", "6 mm", "31 mm");
  for (let k = 0; k < 3; k++) {
    const x = `${17 + 12 * k} mm`;
    d.cyl(F, "cut", `bush_od+${[0.05, 0.15, 0.25][k]} mm`, "-1 mm", "9 mm", x, "36 mm") // bush
      .cyl(F, "cut", `screw_pilot+${[-0.1, 0, 0.1][k]} mm`, "-1 mm", "9 mm", x, "28 mm"); // M2 screw
    for (let n = 0; n <= k; n++) d.cyl(F, "cut", "1.2 mm", "7 mm", "9 mm", `${17 + 12 * k + (n - k / 2) * 2.4} mm`, "23 mm");
  }
  return d;
}

// Five pins for finding an Oral-B classic head's real socket. One to five holes: 2.4 to 3.2 mm.
export const gaugeANames = [2.4, 2.6, 2.8, 3.0, 3.2].map((v) => [`Gauge A ${v.toFixed(1)}`, v]);
export function gaugeA() {
  const d = new Design();
  gaugeANames.forEach(([N, v], k) => {
    const x = `${k * 14} mm`, r = v / 2;
    d.rod(N, "new", `${v} mm`, [x, 0, `${r - 0.15} mm`], [0, 1, 0], "24 mm")
      .box(N, "cut", `${x}-5 mm`, `${x}+5 mm`, "-1 mm", "25 mm", "-5 mm", "0 mm")
      .box(N, "cut", `${x}-5 mm`, `${x}+5 mm`, "24 mm-ob_flat_len", "25 mm", `${r - 0.15} mm`, "9 mm")
      .box(N, "join", `${x}-6 mm`, `${x}+6 mm`, "-14 mm", "0.5 mm", "0 mm", "2.4 mm");
    for (let n = 0; n <= k; n++) d.cyl(N, "cut", "1.4 mm", "-1 mm", "4 mm", `${x}+${(n - 2) * 2.2} mm`, "-6 mm");
  });
  return d;
}

// Everything both cartridges share.
function common(d, plus = false) {
  // Chassis: carries the cell and board, plugs into the cartridge behind the motor.
  const H = plus ? "Chassis plus" : "Chassis", front = plus ? "z_pcb+pcb_fwd" : "z_pcb";
  d.cyl(H, "new", "chassis_d", "z_rear", "z_sleeve-0.2 mm")
    .cyl(H, "join", "motor_d+motor_gap-0.2 mm", "z_sleeve-1 mm", "z_sleeve+cap_len-0.1 mm")
    .cyl(H, "cut", "cell_d+0.3 mm", "z_bay_r", "z_bay_f", 0, "cell_y")
    .box(H, "cut", "-tube_od/2", "tube_od/2", "-tube_od/2", "-5.5 mm", "z_bay_r", "z_bay_f")
    .box(H, "cut", "-cell_d/2-0.15 mm", "cell_d/2+0.15 mm", "-6 mm", "cell_y", "z_bay_r", "z_bay_f")
    .box(H, "cut", "-pcb_w/2-0.1 mm", "pcb_w/2+0.1 mm", "pcb_y-pcb_t-0.1 mm", "pcb_y+0.1 mm", "z_rear-1 mm", front)
    .box(H, "cut", "-pcb_w/2+0.8 mm", "pcb_w/2-0.8 mm", "pcb_y-0.1 mm", "tube_od", "z_rear-1 mm", "z_pcb+4 mm")
    .box(H, "cut", "-4 mm", "4 mm", "-3 mm", "tube_od", "z_sleeve-2 mm", "z_sleeve")
    .box(H, "cut", "-4 mm", "4 mm", "-3 mm", "4.2 mm", "z_sleeve-1 mm", "z_sleeve+cap_len")
    .box(H, "cut", "-4 mm", "4 mm", "pcb_y-pcb_t-0.1 mm", "tube_od", "z_pcb", "z_sleeve-1 mm")
    // It prints lying on its board side, so the wall between cell and board slopes at 45 degrees.
    .prism(H, "cut", "XY", [["-6.5 mm", "pcb_y"], ["-6.5 mm", "pcb_y-pcb_t-0.1 mm"], ["-4 mm", "pcb_y-pcb_t-2.6 mm"], ["4 mm", "pcb_y-pcb_t-2.6 mm"], ["6.5 mm", "pcb_y-pcb_t-0.1 mm"], ["6.5 mm", "pcb_y"]], "z_bay_r", "z_bay_f")
    .box(H, "cut", "-tube_od/2", "tube_od/2", "pcb_y+chassis_lip", "tube_od", "z_rear-1 mm", "z_sleeve+cap_len+1 mm");
  // Plus sign at the button end of the cell bay.
  d.box(H, "cut", "-1.5 mm", "1.5 mm", "-chassis_d/2-1 mm", "-chassis_d/2+0.6 mm", "z_bay_f+1.6 mm", "z_bay_f+2.4 mm")
    .box(H, "cut", "-0.4 mm", "0.4 mm", "-chassis_d/2-1 mm", "-chassis_d/2+0.6 mm", "z_bay_f+0.5 mm", "z_bay_f+3.5 mm");
  // Raised ring: a cell put in backwards cannot reach the front contact.
  d.add("solid.cylinder", { diameter: "12 mm", base: [0, "cell_y", "z_bay_f-guard_h"], axis: "Z", height: "guard_h+0.5 mm", ...d.how(H, "join") })
    .add("solid.cylinder", { diameter: "7 mm", base: [0, "cell_y", "z_bay_f-guard_h-1 mm"], axis: "Z", height: "guard_h+1 mm", ...d.how(H, "cut") });
  if (!plus) for (const s of [1, -1]) d.rod(H, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");
  else {
    // One M2 screw from the cartridge's arm. Behind the cell the chassis is hollow, which keeps plastic away from the antenna.
    d.rod(H, "cut", "screw_pilot", [0, "-tube_od/2", "z_pin"], [0, 1, 0], "tube_od/2-3.4 mm")
      .cyl(H, "cut", "cell_d+0.3 mm", "z_rear+2.5 mm", "z_bay_r-2.5 mm", 0, "cell_y")
      .box(H, "cut", "-tube_od/2", "tube_od/2", "-tube_od/2", "-5.5 mm", "z_rear+2.5 mm", "z_bay_r-2.5 mm")
      .box(H, "cut", "-cell_d/2-0.15 mm", "cell_d/2+0.15 mm", "-6 mm", "cell_y", "z_rear+2.5 mm", "z_bay_r-2.5 mm");
    d.box(H, "cut", "-5 mm", "5 mm", "pcb_y-0.1 mm", "tube_od", "z_pcb-1 mm", "z_sleeve+2.5 mm"); // the display tail comes down here
    // Pocket for the charger's thermistor. A soft plug behind it is held in by the tube, so it cannot come loose.
    const on = (r) => [`(${r})*cos(ntc_a)`, `cell_y+(${r})*sin(ntc_a)`, "z_ntc"], out = ["cos(ntc_a)", "sin(ntc_a)", 0];
    d.rod(H, "cut", "ntc_d", on("cell_d/2-1 mm"), out, "8 mm")
      .box(H, "cut", "6 mm", "tube_od/2", "0.2 mm", "2.4 mm", "z_ntc", "z_ntc+12 mm"); // its wires run forward
    d.rod("Thermistor (bought)", "new", "2.4 mm", on("cell_d/2+0.02 mm"), out, "ntc_t");
    d.rod("Thermistor plug", "new", "ntc_d-0.3 mm", on("cell_d/2+ntc_t+0.05 mm"), out, "ntc_plug");
  }

  // Tail plug: seals the rear and holds the charging coil behind a thin floor.
  const T = "Tail plug";
  d.cyl(T, "new", "plug_d", "-tube_len", "-tube_len+tail_len")
    .cyl(T, "join", "tube_od", "-tube_len-tail_cap", "-tube_len")
    .cyl(T, "cut", "coil_rx_d+0.2 mm", "-tube_len-tail_cap+floor_t", "-tube_len+tail_len+1 mm");
  for (const z of ["z_ring3", "z_ring4"]) d.groove(T, z, 1);
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(T, "cut", "2.2 mm", [`(plug_d/2+1 mm)*${cx}`, `(plug_d/2+1 mm)*${cy}`, "z_screw_r"], [`-${cx}`, `-${cy}`, "0"], "dimple+1 mm");

  // Pressure vent, facing away from the button.
  d.rod(T, "cut", "vent_patch_d", [0, "-tube_od/2+vent_recess", "z_vent"], [0, -1, 0], "vent_recess+1 mm")
    .rod(T, "cut", "vent_hole_d", [0, "-tube_od/2-1 mm", "z_vent"], [0, 1, 0], "tube_od/2-coil_rx_d/2+2 mm");

  // Tube: bought, only cut to length and drilled.
  const U = plus ? "Tube plus (bought)" : "Tube (bought)";
  d.ring(U, "new", "tube_od", "tube_id", "-tube_len", "0 mm")
    .rod(U, "cut", "2.2 mm", ["-tube_od", 0, "z_screw_f"], [1, 0, 0], "2*tube_od");
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(U, "cut", "screw_pilot", ["0 mm", "0 mm", "z_screw_r"], [cx, cy, "0"], "tube_od");

  d.cyl("Cell 14500 (bought)", "new", "cell_d", "z_cell-cell_len+1 mm", "z_cell-1 mm", 0, "cell_y").cyl("Cell 14500 (bought)", "join", "5.5 mm", "z_cell-1.5 mm", "z_cell", 0, "cell_y");
  d.cyl("Receiver coil (bought)", "new", "coil_rx_d", "-tube_len-tail_cap+floor_t", "-tube_len-tail_cap+floor_t+coil_rx_t");
  if (plus) return d;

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
    .rod(G, "join", "8 mm", [0, "btn_y+0.2 mm", "z_hall"], [0, 1, 0], "magnet_t+magnet_pot+0.8 mm")
    .rod(G, "cut", "magnet_d+0.1 mm", [0, "btn_y-1 mm", "z_hall"], [0, 1, 0], "magnet_t+magnet_pot+1 mm");
  for (const s of [1, -1])
    d.rod(G, "cut", "2.2 mm", [`${s}*tube_od/4`, 0, "z_screw_f"], [s, 0, 0], "tube_od")
      .rod(G, "cut", "4.2 mm", [`${s}*(tube_od/2+0.15 mm+0.8 mm)`, 0, "z_screw_f"], [s, 0, 0], "tube_od");

  d.box("Handle board", "new", "-pcb_w/2", "pcb_w/2", "pcb_y-pcb_t", "pcb_y", "z_pcb-pcb_len", "z_pcb");
  return d;
}

export const handleA = () => common(cartridgeA(new Design()));
export const handleB = () => common(cartridgeB(new Design()));

// Version with a display and a joystick. The display lies over the turned motor, on the head side of the
// joystick, so the thumb does not cover it. Both sit behind one dark strip in the grip.
export function handlePlus() {
  const d = new Design({ z_rear: "z_bay_r-2.5 mm-11.5 mm" });
  for (const [name, [expression, comment]] of Object.entries(plusParams)) d.add("parameters.add", { name, expression, comment });
  common(cartridgeA(d, true), true);
  d.box("Handle board plus", "new", "-pcb_w/2", "pcb_w/2", "pcb_y-pcb_t", "pcb_y", "z_pcb+pcb_fwd-plus_pcb_len", "z_pcb+pcb_fwd");
  const O = "Display (bought)"; // glass on the motor's flat side with thin foam tape, tail towards the board
  d.box(O, "new", "-oled_w/2", "oled_w/2", "oled_y", "oled_y+oled_t", "z_oled-oled_l", "z_oled")
    .prism(O, "join", "YZ", [["oled_y", "z_oled-oled_l+0.5 mm"], ["oled_y+0.1 mm", "z_oled-oled_l+0.5 mm"], ["pcb_y+0.2 mm", "z_oled-oled_l-oled_tail"], ["pcb_y+0.1 mm", "z_oled-oled_l-oled_tail"]], "-4.5 mm", "4.5 mm");

  // Grip: round, with a flat face for the strip. It covers the whole clear tube.
  const G = "Grip plus", R = 14.75, [ex, ey, er] = [6.5, 13.7, 2.5], mm = (v) => `${v.toFixed(4)} mm`;
  const a0 = Math.atan2(ey, ex) - Math.acos((R - er) / Math.hypot(ex, ey)); // where the edge radius runs into the round
  const half = [[R * Math.cos(a0), R * Math.sin(a0)], ...Array.from({ length: 9 }, (_, i) => a0 + (Math.PI / 2 - a0) * i / 8).map((a) => [ex + er * Math.cos(a), ey + er * Math.sin(a)])];
  d.cyl(G, "new", "grip_od", "z_grip_p", "0 mm")
    .prism(G, "join", "XY", [...half, ...[...half].reverse().map(([x, y]) => [-x, y])].map((p) => p.map(mm)), "z_grip_p", "0 mm");
  const pill = (body, op, w, y0, y1, zr, zf) => { // rounded slot along the handle
    const T = `${body} pill ${++d.n}`;
    d.box(T, "new", `-(${w})/2`, `(${w})/2`, y0, y1, `(${zr})+(${w})/2`, `(${zf})-(${w})/2`);
    for (const z of [`(${zr})+(${w})/2`, `(${zf})-(${w})/2`]) d.rod(T, "join", w, [0, y0, z], [0, 1, 0], `(${y1})-(${y0})`);
    return op === "new" ? d.add("body.rename", { body: T, name: body }) : d.add("solid.combine", { target: body, tools: [T], operation: op, name: T });
  };
  d.cyl(G, "cut", "tube_od+0.3 mm", "z_grip_p-1 mm", "1 mm");
  pill(G, "cut", "strip_w+0.2 mm", "face_y-strip_t", "face_y+1 mm", "z_strip_r-0.1 mm", "z_strip_f+0.1 mm");
  pill(G, "cut", "oled_win", "5 mm", "face_y", "z_oled-oled_lit0-oled_lit-1.5 mm", "z_oled-oled_lit0+1.5 mm");
  d.rod(G, "cut", "stick_od+0.4 mm", [0, "5 mm", "z_stick"], [0, 1, 0], "face_y-strip_t-5 mm")
    .box(G, "cut", "-1.5 mm", "1.5 mm", "5 mm", "tube_od/2+0.9 mm", "z_grip_p-1 mm", "z_stick"); // drain from the joystick to the rear
  for (const s of [1, -1])
    d.rod(G, "cut", "2.2 mm", [`${s}*tube_od/4`, 0, "z_screw_f"], [s, 0, 0], "tube_od")
      .rod(G, "cut", "4.2 mm", [`${s}*(tube_od/2+0.15 mm+0.8 mm)`, 0, "z_screw_f"], [s, 0, 0], "tube_od");
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(G, "cut", "4.2 mm", ["0 mm", "0 mm", "z_screw_r"], [cx, cy, "0"], "tube_od");

  // Dark strip, tinted clear sheet: the display shines through it and the rest looks black.
  const S = "Dark strip";
  pill(S, "new", "strip_w", "face_y-strip_t", "face_y", "z_strip_r", "z_strip_f");
  d.rod(S, "cut", "hub_d+2*stick_travel+0.2 mm", [0, "5 mm", "z_stick"], [0, 1, 0], "tube_od");

  // Joystick, TPU: slides any way and presses in on three curved arms.
  const J = "Joystick", at = (y) => [0, y, "z_stick"], Y = [0, 1, 0];
  d.rod(J, "new", "hub_d", at("stick_y"), Y, "stick_h");
  for (const b0 of [0, 120, 240]) {
    const p = (r, a) => { const t = (b0 + a) * Math.PI / 180; return [`${(r * Math.cos(t)).toFixed(3)} mm`, `z_stick+(${(r * Math.sin(t)).toFixed(3)} mm)`]; };
    const arc = (r, from, to) => Array.from({ length: 9 }, (_, i) => p(r, from + (to - from) * i / 8));
    // From the stem outwards, round by about 85 degrees, then out to the flange.
    d.prism(J, "join", "XZ", [p(3, 0), ...arc(4.5, 13, 95), p(6.6, 95), p(6.6, 84), ...arc(5.5, 82, 0), p(5.5, -3), p(3, -20)], "stick_y", "stick_y+stick_t");
  }
  const K = "Joystick flange";
  d.rod(K, "new", "stick_od", at("stick_y"), Y, "stick_t").rod(K, "cut", "stick_id", at("stick_y-1 mm"), Y, "stick_t+2 mm")
    .add("solid.combine", { target: J, tools: [K], operation: "join", name: K })
    .rod(J, "cut", "mag6_d+0.1 mm", at("stick_y-1 mm"), Y, "mag6_y+mag6_t-stick_y+1 mm")
    .add("solid.sphere", { diameter: "30 mm", center: at("stick_y+stick_h+14.6 mm"), operation: "cut", targets: [J], name: "Thumb dish" });
  d.rod("Joystick magnet (bought)", "new", "mag6_d", at("mag6_y"), Y, "mag6_t");

  // Fills the gap between the round tube and the flat joystick flange. Trapped by the grip.
  const A = "Joystick seat";
  d.rod(A, "new", "stick_od", at("8 mm"), Y, "stick_y-0.05 mm-8 mm").rod(A, "cut", "stick_id", at("7 mm"), Y, "tube_od")
    .cyl(A, "cut", "tube_od+0.1 mm", "z_stick-10 mm", "z_stick+10 mm");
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

export function mouldB() {
  const d = new Design();
  // Core stands on its disc; the cup drops over it and the shaft pin centres it.
  const K = "Mould B core";
  d.cyl(K, "new", "26 mm", "z_boss-4 mm", "z_boss");
  bootCore(d, K, "join");
  const Q = "Mould B cup";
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
  // The rim stays upright until it has covered the corners of the board pocket.
  d.cyl(D, "new", "dock_d", "0 mm", "dock_pcb_z+dock_pcb_t+1.6 mm")
    .cone(D, "join", "dock_d", "40 mm", "dock_pcb_z+dock_pcb_t+1.6 mm", "dock_h")
    .cyl(D, "join", "tube_od+0.8 mm+2*dock_wall", "dock_h-1 mm", "dock_h+dock_cup")
    .cyl(D, "cut", "tube_od+0.8 mm", "dock_h", "dock_h+dock_cup+1 mm")
    .cyl(D, "cut", "coil_tx_d+0.4 mm", "-1 mm", "dock_h-floor_t")
    .box(D, "cut", "-dock_d/2+3.3 mm", "-dock_d/2+3.3 mm+dock_pcb_l+0.6 mm", "-dock_pcb_w/2-0.3 mm", "dock_pcb_w/2+0.3 mm", "-1 mm", "dock_pcb_z+dock_pcb_t")
    .box(D, "cut", "-dock_d/2-1 mm", "-dock_d/2+4 mm", "-4.9 mm", "4.9 mm", "dock_pcb_z-3.7 mm", "dock_pcb_z+0.1 mm")
    .cyl(D, "cut", "dock_d-6 mm", "-1 mm", "dock_lid_t")
    // Thermal switch, lying against the edge of the coil.
    .box(D, "cut", "-tsw_w/2", "tsw_w/2", "coil_tx_d/2-4 mm", "coil_tx_d/2-4 mm+tsw_l", "-1 mm", "dock_h-floor_t-coil_tx_t");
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
  d.box("Thermal switch (bought)", "new", "-tsw_w/2+0.25 mm", "tsw_w/2-0.25 mm", "coil_tx_d/2-3.5 mm", "coil_tx_d/2-4.5 mm+tsw_l", "dock_h-floor_t-coil_tx_t-tsw_h", "dock_h-floor_t-coil_tx_t");
  d.cyl("Transmitter coil (bought)", "new", "coil_tx_d", "dock_h-floor_t-coil_tx_t", "dock_h-floor_t");
  return d;
}

// Nine pins for finding a head's real socket, printed lying on a flat.
// Holes near the pin count the diameter step, holes at the far end count the flats step.
export const gaugeBNames = [];
for (const i of [-1, 0, 1]) for (const j of [-1, 0, 1]) gaugeBNames.push([`Gauge B ${(3 + i / 10).toFixed(1)} x ${(2.2 + j / 10).toFixed(1)}`, i, j]);
export function gaugeB() {
  const d = new Design();
  gaugeBNames.forEach(([N, i, j], k) => {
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

// Centres the handle on a bought round charger. It stands on the table around the charger,
// and its 45 degree walls print without support. The tail rests directly on the charger.
export function chargerRing() {
  const d = new Design(), G = "Charger ring", w = "2*ring_wall";
  d.cyl(G, "new", `chg_d+1 mm+${w}`, "0 mm", "chg_h+2 mm")
    .cone(G, "join", `chg_d+1 mm+${w}`, `tube_od+0.8 mm+${w}`, "chg_h+2 mm", "z_ring_top")
    .cyl(G, "join", `tube_od+0.8 mm+${w}`, "z_ring_top", "z_ring_top+7 mm")
    .cyl(G, "cut", "chg_d+1 mm", "-1 mm", "chg_h+2 mm")
    .cone(G, "cut", "chg_d+1 mm", "tube_od+0.8 mm", "chg_h+2 mm", "z_ring_top")
    .cyl(G, "cut", "tube_od+0.8 mm", "z_ring_top-1 mm", "z_ring_top+8 mm")
    // Cable opening, and three windows to see that nothing lies on the charger.
    .box(G, "cut", "-8 mm", "8 mm", "-chg_d", "0 mm", "-1 mm", "chg_h-1 mm");
  for (const [x, y] of [["26 mm", "0 mm"], ["-13 mm", "22.5 mm"], ["-13 mm", "-22.5 mm"]]) d.cyl(G, "cut", "18 mm", "chg_h+3 mm", "z_ring_top+8 mm", x, y);
  return d;
}

// ---------- printing ----------
// Joins finished STL files side by side on one plate.
const plate = { name: "first-print", bed: 170, gap: 5, parts: ["gauge-a", "gauge-b", "bench-rig", "neck-a", "seal-plug-1", "seal-plug-2", "fit-block", "motor-shim", "motor-shim-2", "slotted-rocker", "slot-crank", "slotted-rocker", "slot-crank", "crank-gauge", "shaft-collar", "shaft-collar", "bearing-spacer", "bearing-spacer", "glued-rocker", "link", "glued-crank"] };
function writePlate() {
  let x = 0, y = 0, row = 0;
  const all = plate.parts.map((part) => {
    const t = readFileSync(join(out, "stl", `${part}.stl`)).subarray(80), n = t.readUInt32LE(0), tri = Buffer.from(t.subarray(4, 4 + n * 50));
    const lo = [Infinity, Infinity, Infinity], hi = [-Infinity, -Infinity, -Infinity], spots = [];
    for (let i = 0; i < n; i++) for (let v = 1; v < 4; v++) for (let a = 0; a < 3; a++) {
      const o = i * 50 + v * 12 + a * 4, c = tri.readFloatLE(o);
      lo[a] = Math.min(lo[a], c); hi[a] = Math.max(hi[a], c); spots.push([o, a, c]);
    }
    if (x && x + hi[0] - lo[0] > plate.bed) { x = 0; y += row + plate.gap; row = 0; }
    for (const [o, a, c] of spots) tri.writeFloatLE(c - lo[a] + [x, y, 0][a], o);
    x += hi[0] - lo[0] + plate.gap; row = Math.max(row, hi[1] - lo[1]);
    return tri;
  });
  const head = Buffer.alloc(84), body = Buffer.concat(all);
  head.write("OpenToothbrush first print, millimetres"); head.writeUInt32LE(body.length / 50, 80);
  writeFileSync(join(out, "stl", `${plate.name}.stl`), Buffer.concat([head, body]));
  console.log(`built ${plate.name} plate, ${plate.bed} x ${Math.ceil(y + row)} mm`);
}

// Print orientation per part: the world direction that points up on the printer.
const up = [0, 0, 1], down = [0, 0, -1];
const shared = { Chassis: [0, -1, 0], "Tail plug": up, Grip: up };
export const designs = {
  "handle-a": handleA, "handle-b": handleB, "handle-plus": handlePlus, dock, "charger-ring": chargerRing, "bench-rig": () => benchRig(), "bench-rig-slot": benchRigSlot, "crank-gauge": crankGauge, "metal-parts": metalParts, "fit-tests": fitTests,
  "mould-a": mouldA, "mould-b": mouldB, "gauge-a": gaugeA, "gauge-b": gaugeB,
};
export const prints = {
  "handle-a": { "Cartridge A": down, "Neck A": up, Rocker: up, Link: up, Crank: up, "Bearing spacer": up, "Motor shim": up, "Motor shim 2": up, ...shared },
  "handle-b": { "Cartridge B": down, "Front B": down, "Seal retainer": up, "Motor spacer": up },
  dock: { Dock: up, "Dock lid": up },
  "charger-ring": { "Charger ring": up },
  "bench-rig": { "Bench rig": [0, 1, 0], "Glued rocker": up, "Glued crank": up, "Shaft collar": up },
  "crank-gauge": { "Crank gauge": up },
  "bench-rig-slot": { "Slotted rocker": up, "Slot crank": up },
  "metal-parts": {},
  "handle-plus": { "Cartridge plus": down, "Chassis plus": [0, -1, 0], "Grip plus": up, Joystick: [0, 1, 0], "Joystick seat": [0, -1, 0], "Thermistor plug": [Math.cos(Math.PI / 6), 0.5, 0] },
  "fit-tests": { "Seal plug 1": up, "Seal plug 2": up, "Fit block": up },
  "mould-a": { "Mould A core": up, "Mould A cup": down },
  "mould-b": { "Mould B core": up, "Mould B cup": down },
  "gauge-a": Object.fromEntries(gaugeANames.map(([n]) => [n, up])),
  "gauge-b": Object.fromEntries(gaugeBNames.map(([n]) => [n, up])),
};
const mesh = { chord: 0.02, flat_faces: "compact", curved_faces: "chord" };
const slug = (s) => s.toLowerCase().replace(/ /g, "-");

if (isMain) {
  for (const f of ["step", "stl", "design"]) mkdirSync(join(out, f), { recursive: true });
  // The designs do not depend on each other, so they build side by side.
  await Promise.all(Object.entries(designs).filter(([f]) => !only.length || only.includes(f)).map(async ([file, make]) => {
    const design = join(out, "design", `${file}.sc`);
    await make().run(file, ["--quiet", "--save", design, "--out", join(out, "step", `${file}.step`)]);
    // Turn each printed part to its print direction and export it alone.
    const steps = [];
    if (file.startsWith("gauge")) steps.push({ command: "file.export", params: { path: join(out, "stl", `${file}.stl`), ...mesh } });
    else for (const [body, dir] of Object.entries(prints[file])) {
      if (dir[0]) steps.push({ command: "solid.move", params: { bodies: [body], axis: [0, 0, 1], angle: 90 - Math.atan2(dir[1], dir[0]) * 180 / Math.PI, name: `Straighten ${body}` } });
      if (dir[2] < 0) steps.push({ command: "solid.move", params: { bodies: [body], axis: [1, 0, 0], angle: 180, name: `Turn ${body}` } });
      if (dir[1] < 0) steps.push({ command: "solid.move", params: { bodies: [body], axis: [1, 0, 0], angle: -90, name: `Turn ${body}` } });
      if (dir[1] > 0) steps.push({ command: "solid.move", params: { bodies: [body], axis: [1, 0, 0], angle: 90, name: `Turn ${body}` } });
      steps.push({ command: "file.export", params: { path: join(out, "stl", `${slug(body)}.stl`), bodies: [body], ...mesh } });
    }
    if (file === "metal-parts") for (const body of ["Crank", "Link", "Rocker"]) steps.push({ command: "file.export", params: { path: join(out, "step", `${slug(body)}.step`), bodies: [body] } });
    if (!steps.length) return;
    await solidcraft(["run", "-", "--in", design, "--quiet"], JSON.stringify({ commands: steps }));
    console.log("built", file);
  }));
  if (!only.length) writePlate();
}
