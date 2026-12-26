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
const shape = JSON.parse(readFileSync(join(here, "shape.json"), "utf8")).stations;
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
// Overrides may use parameters that come later in the files, so each one goes after those it names.
function order(all, own) {
  const out = {}, visit = (n) => {
    if (n in out || !(n in all)) return;
    for (const m of String(own[n] ?? all[n][0]).match(/[a-z_][a-z_0-9]*/gi) ?? []) if (m !== n) visit(m);
    out[n] = all[n];
  };
  Object.keys(all).forEach(visit);
  return out;
}
class Design {
  constructor(own = {}, more = {}) {
    this.commands = [];
    this.n = 0;
    for (const [name, [expression, comment]] of Object.entries(order({ ...params, ...more }, own)))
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
  ring(body, op, dOut, dIn, z0, z1, x = 0, y = 0) {
    const tool = `tool${++this.n}`;
    this.cyl(tool, "new", dOut, z0, z1, x, y).cyl(tool, "cut", dIn, `(${z0})-1 mm`, `(${z1})+1 mm`, x, y);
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
  // Rounded rectangle about x = 0: half width, bottom, top, corner radius. Without z1 it only draws the outline.
  rrect(body, op, [x, y0, y1, r], z0, z1) {
    const name = `${body} outline ${++this.n}`;
    this.add("sketch.create", { plane: "XY", offset: z0, name }).add("sketch.rectangle.rounded", { p0: [`-(${x})`, y0], p1: [x, y1], radius: r }).add("sketch.finish", {});
    if (z1 !== undefined) this.add("solid.extrude", { sketch: name, distance: `(${z1})-(${z0})`, ...this.how(body, op) });
    return z1 === undefined ? name : this;
  }
  // Rounded rectangle in the front face: half width, rear end, head end, corner radius, from y0 to y1.
  face(body, op, [x, z0, z1, r], y0, y1) {
    const name = `${body} face ${++this.n}`;
    this.add("sketch.create", { plane: "XZ", offset: y0, name }).add("sketch.rectangle.rounded", { p0: [`-(${x})`, `-(${z1})`], p1: [x, `-(${z0})`], radius: r }).add("sketch.finish", {});
    return this.add("solid.extrude", { sketch: name, distance: `(${y1})-(${y0})`, ...this.how(body, op) });
  }
  // The curved outside of the resin handle between the given heights (numbers, in mm), cut flat at the front.
  outside(body, op, zs) {
    const T = op === "new" ? body : `outside${++this.n}`, sections = zs.map((z, i) => {
      const name = `${T} section ${++this.n}`;
      this.add("sketch.create", { plane: "XY", offset: z, name }).add("sketch.spline.fit_point", { points: section(z), periodic: true }).add("sketch.finish", {});
      return { sketch: name };
    });
    this.add("solid.loft", { sections, operation: "new", body_name: T, name: `${T} outside` });
    this.box(T, "cut", "-30 mm", "30 mm", "flat_y", "40 mm", `${zs[0] - 1} mm`, `${zs.at(-1) + 1} mm`);
    return op === "new" ? this : this.add("solid.combine", { target: body, tools: [T], operation: op, name: `${body} outside` });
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

// Cross-section of the outside at height z: 48 points, evenly spaced, from shape.json.
const between = (z, c) => { // smooth curve through the stations that never overshoots them
  const x = shape.map((s) => s[0]), y = shape.map((s) => s[c]), n = x.length, h = [], s = [], m = [];
  for (let i = 0; i < n - 1; i++) { h.push(x[i + 1] - x[i]); s.push((y[i + 1] - y[i]) / h[i]); }
  for (let i = 0; i < n; i++) {
    if (i === 0 || i === n - 1) { m.push(s[Math.min(i, n - 2)]); continue; }
    const a = 2 * h[i] + h[i - 1], b = h[i] + 2 * h[i - 1];
    m.push(s[i - 1] * s[i] > 0 ? (a + b) / (a / s[i - 1] + b / s[i]) : 0);
  }
  const i = Math.max(0, Math.min(n - 2, x.findIndex((v) => v >= z) - 1)), t = (z - x[i]) / h[i];
  return (2 * t ** 3 - 3 * t ** 2 + 1) * y[i] + (t ** 3 - 2 * t ** 2 + t) * h[i] * m[i] + (3 * t ** 2 - 2 * t ** 3) * y[i + 1] + (t ** 3 - t ** 2) * h[i] * m[i + 1];
};
function section(z, count = 48) {
  const [a, front, back, mid, nf, nb] = [1, 2, 3, 4, 5, 6].map((c) => between(z, c)), fine = [];
  for (let i = 0; i <= 2880; i++) {
    const t = i / 1440 * Math.PI, c = Math.cos(t), s = Math.sin(t), e = 2 / (s >= 0 ? nf : nb);
    fine.push([a * Math.sign(c) * Math.abs(c) ** e, mid + (s >= 0 ? front - mid : mid - back) * Math.sign(s) * Math.abs(s) ** e]);
  }
  const at = [0]; for (let i = 1; i < fine.length; i++) at.push(at[i - 1] + Math.hypot(fine[i][0] - fine[i - 1][0], fine[i][1] - fine[i - 1][1]));
  return Array.from({ length: count }, (_, k) => { const p = fine[at.findIndex((l) => l >= at.at(-1) * k / count)]; return p.map((v) => +v.toFixed(4)); });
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
function cartridgeA(d) {
  const C = "Cartridge A", y = "ob_y";
  const wx = "(motor_a_t/2+0.1 mm)", wn = "5.6 mm", wh = "(crank_od/2+0.5 mm)", ze = "z_sleeve+cap_len";
  const mirrored = (half) => [...half, ...[...half].reverse().map(([x, z]) => [`-${x}`, z])];
  d.cyl(C, "new", "plug_d", "z_sleeve", "0 mm")
    .cyl(C, "join", "tube_od", "0 mm", "ob_face");
  d
    // Window for motor and linkage, open at both sides and at the rear. The two arms thicken at
    // 45 degrees towards their ends, where the chassis collar and its pins sit: no support needed.
    .prism(C, "cut", "XZ", mirrored([[wx, "z_plug_a"], [wx, ze], [wn, `${ze}-(${wx}-${wn})`], [wn, "z_sleeve-1 mm"]]), "-tube_od", "tube_od")
    // Plate the motor face rests on, on 45 degree brackets so that it prints without support.
    .box(C, "join", "-motor_a_t/2-0.2 mm", "motor_a_t/2+0.2 mm", "-6.4 mm", "6.4 mm", "z_motor_a", `z_motor_a+2 mm+(${wx}-${wh})`)
    .prism(C, "cut", "XZ", mirrored([[wx, `z_motor_a+2 mm+(${wx}-${wh})`], [wh, "z_motor_a+2 mm"]]), "-6.5 mm", "6.5 mm")
    .cyl(C, "cut", "crank_od+1 mm", "z_motor_a-1 mm", "z_motor_a+3 mm")
    .box(C, "cut", "-crank_od/2-0.5 mm", "crank_od/2+0.5 mm", "0 mm", "tube_od", "z_motor_a-1 mm", "z_motor_a+3 mm");
  d.cyl(C, "cut", "motor_d+motor_gap", "z_sleeve-1 mm", "z_sleeve+cap_len+1 mm")
    .cyl(C, "cut", "rod_a_d+0.4 mm", "z_plug_a-1 mm", "ob_face+1 mm", 0, y)
    .cyl(C, "cut", "seal_a_bore", "ob_face-3 mm", "ob_face-1.5 mm", 0, y)
    .cyl(C, "cut", "bush_od+0.05 mm", "z_plug_a-1 mm", "ob_face-3 mm", 0, y);
  for (const z of ["z_ring1", "z_ring2"]) d.groove(C, z, -1);
  for (const s of [1, -1]) d.rod(C, "cut", "screw_pilot", [`${s}*(plug_d/2+1 mm)`, 0, "z_screw_f"], [-s, 0, 0], "screw_grip+1 mm");
  for (const s of [1, -1]) d.rod(C, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");
  for (const [x, yy] of neckScrews) d.cyl(C, "cut", "screw_pilot", "ob_face-7 mm", "ob_face+1 mm", x, yy);

  neckA(d);
  bootA(d, "Boot A (silicone)");
  driveA(d);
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
function common(d) {
  // Chassis: carries the cell and board, plugs into the cartridge behind the motor.
  const H = "Chassis", front = "z_pcb";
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
  for (const s of [1, -1]) d.rod(H, "cut", "pin_d+0.15 mm", ["-tube_od/2", `${s}*pin_y`, "z_pin"], [1, 0, 0], "tube_od");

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
  const U = "Tube (bought)";
  d.ring(U, "new", "tube_od", "tube_id", "-tube_len", "0 mm")
    .rod(U, "cut", "2.2 mm", ["-tube_od", 0, "z_screw_f"], [1, 0, 0], "2*tube_od");
  for (const [cx, cy] of [["1", "0"], ["cos(120 deg)", "sin(120 deg)"], ["cos(240 deg)", "sin(240 deg)"]])
    d.rod(U, "cut", "screw_pilot", ["0 mm", "0 mm", "z_screw_r"], [cx, cy, "0"], "tube_od");

  d.cyl("Cell 14500 (bought)", "new", "cell_d", "z_cell-cell_len+1 mm", "z_cell-1 mm", 0, "cell_y").cyl("Cell 14500 (bought)", "join", "5.5 mm", "z_cell-1.5 mm", "z_cell", 0, "cell_y");
  d.cyl("Receiver coil (bought)", "new", "coil_rx_d", "-tube_len-tail_cap+floor_t", "-tube_len-tail_cap+floor_t+coil_rx_t");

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

// ---------- the handle with display, touch surface and force strip ----------
// The body is one resin print, closed at the tail. Everything else slides in from the head end on the
// cartridge, and one pair of O-rings on its plug seals the body. Sizes are here and in params-plus.json.
const plusSizes = {
  tube_od: "28 mm", // only a size larger than every part here, for cuts that go right through
  // Rocker with a short hub, to leave room for the gears behind it.
  rocker_t: "4.6 mm", z_plug_a: "-20.5 mm", // rear bearing, at the end of the force strip
  // From the head end: crank, plate with two bearings, ring gear, end of the motor's shaft.
  z_tip: "z_plate_r-1.9 mm", z_motor_a: "z_tip-m130_shaft",
  z_sleeve: "z_motor_r-m130_rear-0.6 mm", z_bay_f: "z_sleeve-2.9 mm",
  z_ring1: "-8 mm", z_ring2: "-11.5 mm",
  under_y: "motor_y-m130_t/2-0.3 mm",
  cell_y: "-1.1 mm", pcb_w: "17 mm", pcb_y: "6.25 mm+1 mm", z_rear: "z_bay_r-1.5 mm",
};
// Outlines, all offsets of the two inside shapes: in front of the battery (a) and around it (b).
const outline = (s, by = "0 mm") => [`in_${s}_x-(${by})`, `in_${s}_bot+(${by})`, `in_${s}_top-(${by})`, `in_${s}_r-(${by})`];
const steps = (a, b, n) => Array.from({ length: n + 1 }, (_, i) => +(a + (b - a) * i / n).toFixed(3));
const plusNeckScrews = [["7.6 mm", "-6 mm"], ["-7.6 mm", "-6 mm"], ["7 mm", "5.9 mm"], ["-7 mm", "5.9 mm"]];

export function handlePlus() {
  const d = new Design(plusSizes, plusParams);
  plusCartridge(d);
  plusChassis(d);
  plusBody(d);
  return d;
}

// Sealed front: plug with the shaft, the force strip and the motor holder.
function plusCartridge(d) {
  plusDrive(d);
  const C = "Cartridge plus", y = "shaft_y", R = "tube_od", fit = outline("a", "in_gap");
  d.rrect(C, "new", fit, "z_sleeve+0.3 mm", "0.5 mm").outside(C, "join", [0, 1, 2])
    // Two pockets between two side arms: one for rocker and crank, one for the ring gear. The plate between them holds
    // the gear's bearings, and the last plate holds the motor by the bump around its shaft.
    .box(C, "cut", "-side_in", "side_in", `-${R}`, R, "z_plate_f", "z_plug_r")
    .box(C, "cut", "-side_in", "side_in", "gear_y-7.3 mm", R, "z_motor_a+1.5 mm", "z_plate_r")
    .cyl(C, "cut", "ring_od+0.6 mm", "z_motor_a+1.5 mm", "z_plate_r", "gear_x", "gear_y")
    .box(C, "cut", "side_in-0.1 mm", R, "shaft_y-0.1 mm", "shaft_y+9 mm", "z_foot-0.6 mm", "z_rocker+0.5 mm") // the rocker leans to this side
    .cyl(C, "cut", "slot_brg_d+0.05 mm", "z_plate_r-1 mm", "z_plate_f+1 mm", "gear_x", "gear_y")
    .cyl(C, "cut", "m130_front_d+0.15 mm", "z_motor_a-1 mm", "z_motor_a+3 mm", 0, "motor_y")
    .box(C, "cut", `-${R}`, R, "pcb_y-pcb_t-0.1 mm", R, "z_sleeve-5 mm", "z_plug_r") // the board
    // Behind the plate only an arm below the motor stays. The motor's terminal block drops into a pocket in it, so the
    // motor comes out together with the holder. The arm bends down to let it in, and cannot bend inside the body.
    .box(C, "cut", `-${R}`, R, "under_y", R, "z_sleeve-5 mm", "z_motor_a")
    .box(C, "cut", "7 mm", R, `-${R}`, R, "z_sleeve-5 mm", "z_motor_a-3 mm").box(C, "cut", `-${R}`, "-7 mm", `-${R}`, R, "z_sleeve-5 mm", "z_motor_a-3 mm")
    .box(C, "cut", "-4.7 mm", "4.7 mm", "under_y-1.45 mm", R, "z_motor_r-0.3 mm", "z_motor_r+5.6 mm")
    .box(C, "cut", `-${R}`, R, "under_y-1.45 mm", R, "z_motor_r+1.6 mm", "z_motor_r+5.6 mm")
    // Way for the gauge's wires up to the right edge of the board. The motor's wires go up behind
    // the motor and run along the left edge.
    .box(C, "cut", "side_in-0.1 mm", R, "4 mm", R, "z_plug_r-9 mm", "z_plug_r-5.3 mm")
    // Shaft: bearings go in from the front, and the seal bush glued in after them closes the hole.
    .cyl(C, "cut", "bush_od+0.05 mm", "ob_face-3 mm-bush_l", "ob_face+1 mm", 0, y)
    .cyl(C, "cut", "4.4 mm", "z_plug_r-1 mm", "ob_face", 0, y).cyl(C, "cut", "5.3 mm", "z_plug_r-1 mm", "z_plug_a+bush_l+5.6 mm", 0, y)
    // Force strip: glued in at the front, free behind.
    .box(C, "cut", "-bar_w/2-0.1 mm", "bar_w/2+0.1 mm", "strip_y-0.08 mm", "strip_y+bar_t+0.08 mm", "z_plug_r-1 mm", "z_bar_f+0.1 mm")
    .box(C, "cut", "-bar_w/2-0.4 mm", "bar_w/2+0.4 mm", "strip_y-0.5 mm", "strip_y+bar_t+3 mm", "z_plug_r-1 mm", "z_bar_free")
    // Bearing block at the end of the strip. Its two ears catch on the ledges below them.
    .cyl(C, "cut", "9.2 mm", "z_plug_r-1 mm", "z_plug_a+5.8 mm", 0, y)
    .box(C, "cut", "-2 mm", "2 mm", `-${R}`, y, "z_plug_r-1 mm", "z_plug_a+5.8 mm") // the bore comes out below, behind the rings
    .box(C, "cut", "-4.6 mm", "4.6 mm", y, "strip_y", "z_plug_r-1 mm", "z_plug_a+5.8 mm")
    .box(C, "cut", "-7 mm", "7 mm", "strip_y-0.8 mm-block_play", "strip_y+bar_t+3 mm", "z_plug_r-1 mm", "z_plug_a+5.8 mm")
    // Screw from above: the stop when the brush is pressed too hard. Turned down until it touches, then back an eighth of a turn.
    .rod(C, "cut", "screw_pilot", [0, "strip_y+bar_t", "z_plug_a+2.75 mm"], [0, 1, 0], R)
    // Pressure vent, hidden under the neck. Its membrane sticks to the plug's face.
    .cyl(C, "cut", "vent_patch_d", "ob_face-0.8 mm", "ob_face+1 mm", 0, "vent_y")
    .cyl(C, "cut", "2 mm", "z_plug_r-1 mm", "ob_face", "2.6 mm", "vent_y+0.6 mm");
  for (const z of ["z_ring1", "z_ring2"]) {
    const T = `${C} ring ${z}`;
    d.box(T, "new", `-${R}`, R, `-${R}`, R, `${z}-groove_w/2`, `${z}+groove_w/2`).rrect(T, "cut", outline("a", "groove_in"), `${z}-3 mm`, `${z}+3 mm`)
      .add("solid.combine", { target: C, tools: [T], operation: "cut", name: T });
  }
  for (const s of [1, -1]) d.rod(C, "cut", "screw_pilot", [`${s}*(in_a_x+1 mm)`, "2.5 mm", "z_screw_f"], [-s, 0, 0], "screw_grip+1 mm");
  for (const [x, yy] of plusNeckScrews) d.cyl(C, "cut", "screw_pilot", "ob_face-7 mm", "ob_face+1 mm", x, yy);

  const S = "Seal bush"; // holds the 3 x 1 mm O-ring against the front bearing
  d.cyl(S, "new", "bush_od-0.05 mm", "ob_face-3 mm", "ob_face", 0, y).cyl(S, "cut", "rod_a_d+0.4 mm", "ob_face-4 mm", "ob_face+1 mm", 0, y)
    .cyl(S, "cut", "seal_a_bore", "ob_face-4 mm", "ob_face-1.5 mm", 0, y);

  const B = "Force strip (cut from bar)", K = "Bearing block", b0 = "z_plug_a", b1 = "z_plug_a+5.5 mm";
  d.box(B, "new", "-bar_w/2", "bar_w/2", "strip_y", "strip_y+bar_t", "z_bar_r", "z_bar_f");
  d.cyl(K, "new", "8.6 mm", b0, b1, 0, y)
    .box(K, "join", "-4.3 mm", "4.3 mm", y, "strip_y", b0, b1)
    .box(K, "join", "-6.7 mm", "6.7 mm", "strip_y-0.8 mm", "strip_y+bar_t+1.3 mm", b0, b1)
    .box(K, "cut", "-bar_w/2-0.05 mm", "bar_w/2+0.05 mm", "strip_y-0.03 mm", "strip_y+bar_t+0.05 mm", `${b0}-1 mm`, `${b1}+1 mm`)
    .cyl(K, "cut", "bush_od+0.05 mm", `${b0}-1 mm`, `${b1}-0.5 mm`, 0, y).cyl(K, "cut", "5.2 mm", b0, `${b1}+1 mm`, 0, y);
  // Glued on the shaft in front of the rear bearing: with the rocker behind it, the shaft can move neither way.
  d.cyl("Shaft stop", "new", "4.8 mm", "z_plug_a+bush_l+0.1 mm", "z_plug_a+bush_l+5.1 mm", 0, y).cyl("Shaft stop", "cut", "rod_a_d+0.1 mm", "z_plug_a+bush_l", "z_plug_a+bush_l+6 mm", 0, y);
  d.box("Strain gauge (bought)", "new", "-3.85 mm", "3.85 mm", "strip_y+bar_t", "strip_y+bar_t+0.1 mm", "z_bar_free-9.5 mm", "z_bar_free-0.3 mm");

  const N = "Neck plus";
  d.outside(N, "new", [2.05, 3, 4, 5.2, 6.5, 8, 9.5, 11, 12.5, 15])
    .cyl(N, "cut", "boot_a_flange+0.4 mm", "ob_face-1 mm", "ob_face+boot_a_t-boot_a_nip", 0, y)
    .cyl(N, "cut", "ob_neck_d-2*neck_wall", "ob_face", "z_neck+1 mm", 0, y)
    // Air way from the vent to the front edge.
    .cyl(N, "cut", "vent_patch_d", "ob_face-1 mm", "ob_face+0.8 mm", 0, "vent_y").box(N, "cut", "-1.5 mm", "1.5 mm", "vent_y", R, "ob_face-1 mm", "ob_face+0.8 mm");
  for (const [x, yy] of plusNeckScrews) d.cyl(N, "cut", "2.3 mm", "ob_face-1 mm", "ob_face+neck_base+1 mm", x, yy).cyl(N, "cut", "4.2 mm", "ob_face+neck_base-1.4 mm", "z_neck+1 mm", x, yy);
  // Drain slots at the foot of the neck, so water does not stay around the boot.
  d.box(N, "cut", "-1 mm", "1 mm", "-tube_od", y, "ob_face+neck_base-0.6 mm", "ob_face+neck_base+3 mm")
    .box(N, "cut", "-ob_neck_d", "ob_neck_d", "shaft_y-1 mm", "shaft_y+1 mm", "ob_face+neck_base", "ob_face+neck_base+3 mm");
  bootA(d, "Boot A (silicone)", 0, y);
}

// Ring gear with 22 teeth on the inside, for a bought pinion with 9. The outline in ring-22t.json is the path of the
// pinion's teeth plus 0.12 mm on each side: the teeth of a standard ring gear would hit such a small pinion.
const ringTeeth = JSON.parse(readFileSync(join(here, "ring-22t.json"), "utf8"));
function ringGear(d, G, z0, z1, x, y) {
  d.cyl(G, "new", "ring_od", z0, z1, x, y);
  const n = G + " teeth";
  d.prism(n, "new", "XY", ringTeeth.map(([a, b]) => [`${a} mm`, `${b} mm`]), "0 mm", `(z_tip+0.4 mm)-(${z0})+1 mm`)
    .add("solid.move", { bodies: [n], translate: [x, y, `(${z0})-1 mm`], name: `${n} moved` })
    .add("solid.combine", { target: G, tools: [n], operation: "cut", name: n });
}

// Print these first: the ring's teeth on their own, and three cups that go on the motor's front. In each the ring turns at
// another distance from the motor's shaft: 0.1 mm less than planned (one notch), as planned (two) and 0.1 mm more (three).
export function gearTest() {
  const d = new Design(plusSizes, plusParams);
  d.cyl("Test ring", "new", "ring_od", "0 mm", "3.2 mm", 0, -22);
  d.prism("Test teeth", "new", "XY", ringTeeth.map(([a, b]) => [`${a} mm`, `${b - 22} mm`]), "-1 mm", "4 mm")
    .add("solid.combine", { target: "Test ring", tools: ["Test teeth"], operation: "cut", name: "Teeth" });
  [-0.1, 0, 0.1].forEach((off, k) => {
    const C = `Gear cup ${k + 1}`, x = `${(k - 1) * 24} mm`;
    d.cyl(C, "new", "18 mm", "0 mm", "5.4 mm", x, 0)
      .cyl(C, "cut", "ring_od+0.3 mm", "2.2 mm", "8 mm", x, 0) // the ring turns in here
      .cyl(C, "cut", "m130_front_d+0.15 mm", "-1 mm", "5 mm", `${x}+gear_c+(${off} mm)`, 0); // the motor's front bump
    for (let i = 0; i <= k; i++) d.box(C, "cut", `${x}-10 mm`, `${x}-8.2 mm`, `${(i - k / 2) * 3} mm-0.5 mm`, `${(i - k / 2) * 3} mm+0.5 mm`, "-1 mm", "8 mm");
  });
  // Arm to measure when the pinion slips on the motor's shaft: clamped on the pinion, with a weight on a thread at 50 mm.
  const A = "Slip arm";
  d.cyl(A, "new", "11 mm", "0 mm", "2.8 mm", -25, 20).box(A, "join", "-25 mm", "28 mm", "17 mm", "23 mm", "0 mm", "2.8 mm").box(A, "join", "-29.5 mm", "-20.5 mm", "24 mm", "31 mm", "0 mm", "5.6 mm")
    .cyl(A, "cut", "5.5 mm", "-1 mm", "4 mm", -25, 20).box(A, "cut", "-25.6 mm", "-24.4 mm", "20 mm", "32 mm", "-1 mm", "6 mm")
    .rod(A, "cut", "1.6 mm", [-30, 28, 2.8], [1, 0, 0], "5 mm").rod(A, "cut", "2.2 mm", [-25, 28, 2.8], [1, 0, 0], "6 mm")
    .cyl(A, "cut", "1.5 mm", "-1 mm", "4 mm", 25, 20);
  return d;
}

// Motor to brush shaft: pinion, ring gear with teeth on the inside, crank, slotted rocker.
function plusDrive(d) {
  const M = "Motor 130 (bought)", y = "shaft_y", R = "Shaft A", O = "Slotted rocker", w = "7.7 mm";
  d.cyl(M, "new", "m130_w", "z_motor_r", "z_motor_a", 0, "motor_y")
    .box(M, "cut", "-tube_od", "tube_od", "motor_y+m130_t/2", "tube_od", "z_motor_r-1 mm", "z_motor_a+1 mm").box(M, "cut", "-tube_od", "tube_od", "-tube_od", "motor_y-m130_t/2", "z_motor_r-1 mm", "z_motor_a+1 mm")
    .cyl(M, "join", "m130_front_d", "z_motor_a-0.5 mm", "z_motor_a+1.7 mm", 0, "motor_y").cyl(M, "join", "10 mm", "z_motor_r-m130_rear+1.3 mm", "z_motor_r+0.5 mm", 0, "motor_y")
    .cyl(M, "join", "motor_shaft_a_d", "z_motor_a-0.5 mm", "z_tip", 0, "motor_y").cyl(M, "join", "motor_shaft_a_d", "z_motor_r-m130_rear", "z_motor_r", 0, "motor_y")
    .box(M, "join", "-4.25 mm", "4.25 mm", "motor_y-m130_t/2-1.4 mm", "motor_y", "z_motor_r", "z_motor_r+5.1 mm")
    .box(M, "join", "-8 mm", "8 mm", "motor_y-m130_t/2-1.2 mm", "motor_y-m130_t/2-1 mm", "z_motor_r+2.4 mm", "z_motor_r+4.4 mm");
  // The pinion, cut to 3 mm, is only pressed on, and slips when the drive jams. The motor's bump and the hub in the
  // ring gear, 0.3 mm away on either side, keep it in place. It is drawn as a plain disc as wide as the ring's
  // teeth leave free, because its teeth are not measured.
  d.cyl("Pinion (bought)", "new", "3.6 mm", "z_tip-pinion_back-pinion_t", "z_tip-pinion_back", 0, "motor_y").cyl("Pinion (bought)", "cut", "motor_shaft_a_d", "z_tip-9 mm", "z_tip+1 mm", 0, "motor_y");
  // Ring gear, open to the rear. A hub around its shaft reaches in beside the motor's shaft, for a longer glue joint.
  ringGear(d, "Ring gear", "z_tip-pinion_back-pinion_t-0.2 mm", "z_plate_r-0.3 mm", "gear_x", "gear_y");
  d.cyl("Ring gear", "join", "3 mm", "z_plate_r-0.4 mm", "z_plate_r", "gear_x", "gear_y"); // touches only the inner ring of the bearing
  d.cyl("Ring gear", "join", "hub_d", "z_tip-pinion_back+0.3 mm", "z_plate_r-0.4 mm", "gear_x", "gear_y").cyl("Ring gear", "cut", "link_pin_d", "z_tip-pinion_back", "z_plate_r+1 mm", "gear_x", "gear_y");
  d.cyl("Gear bearings (bought)", "new", "slot_brg_d", "z_plate_r", "z_plate_f", "gear_x", "gear_y").cyl("Gear bearings (bought)", "cut", "link_pin_d", "z_plate_r-1 mm", "z_plate_f+1 mm", "gear_x", "gear_y");
  d.cyl("Gear shaft", "new", "link_pin_d", "z_face-14 mm", "z_face", "gear_x", "gear_y"); // dowel pin 2 x 14 mm

  // Crank with a bought 2 x 6 mm dowel pin and a small bearing on it. The two holes are joined and filled with epoxy.
  const K = "Slot crank", B = "Crank bearing (bought)", px = "gear_x+slot_r*cos(crank_a)", py = "gear_y+slot_r*sin(crank_a)", top = "z_foot+slot_t-0.3 mm";
  d.cyl(K, "new", "slot_od", "z_plate_f+0.3 mm", "z_face", "gear_x", "gear_y").cyl(K, "join", "3 mm", "z_plate_f", "z_plate_f+0.4 mm", "gear_x", "gear_y")
    .cyl(K, "join", "3 mm", "z_face-0.1 mm", "z_face+0.3 mm", px, py)
    .cyl(K, "cut", "link_pin_d", "z_plate_f-1 mm", "z_face+1 mm", "gear_x", "gear_y").cyl(K, "cut", "link_pin_d", `${top}-6 mm`, "z_rocker", px, py)
    .bar(K, "cut", ["gear_x", "gear_y"], [px, py], "1 mm", "slot_r", `${top}-6 mm`, "7 mm");
  d.cyl("Slot crank pin", "new", "link_pin_d", `${top}-6 mm`, top, px, py);
  d.cyl(B, "new", "slot_brg_d", "z_face+0.3 mm", "z_face+0.3 mm+slot_brg_t", px, py).cyl(B, "cut", "link_pin_d", "z_face-1 mm", "z_rocker+1 mm", px, py);

  // Rocker: as on the bench rig, but leaning towards the crank.
  const D = `sqrt((${px})^2+(${py}-shaft_y)^2)`, on = (r) => [`(${px})/(${D})*(${r})`, `${y}+(${py}-shaft_y)/(${D})*(${r})`], far = "5.5 mm+slot_r", near = "5.5 mm-slot_r", ceil = "z_foot+slot_t";
  d.cyl(O, "new", w, "z_foot", "z_rocker", 0, y).cyl(O, "join", w, "z_foot", "z_rocker", ...on(far)).bar(O, "join", ["0 mm", y], on(far), w, far, "z_foot", "slot_floor+slot_t")
    .cyl(O, "join", "rocker_hub", "z_rocker-0.5 mm", "z_rocker+rocker_t", 0, y).cyl(O, "join", "race_d", "z_rocker+rocker_t-0.1 mm", "z_rocker+rocker_t+race_h", 0, y)
    .cyl(O, "cut", "rod_a_d+0.1 mm", "z_rocker-1.2 mm", "z_rocker+rocker_t+1 mm", 0, y)
    .box(O, "join", "rod_a_d/2-shaft_flat+0.05 mm", "rod_a_d/2+0.3 mm", `${y}-1.4 mm`, `${y}+1.4 mm`, "z_rocker-1.2 mm", "z_rocker+rocker_t")
    .cyl(O, "cut", "slot_brg_d+slot_gap", "z_foot-1 mm", ceil, ...on(near)).cyl(O, "cut", "slot_brg_d+slot_gap", "z_foot-1 mm", ceil, ...on(far))
    .bar(O, "cut", on(near), on(far), "slot_brg_d+slot_gap", "2*slot_r", "z_foot-1 mm", "slot_t+1 mm")
    .ring(O, "cut", "30 mm", "22.8 mm", "z_foot-1 mm", "z_rocker+0.1 mm", 0, y); // its end follows the swing, for room to the body

  d.cyl(R, "new", "rod_a_d", "z_rocker-1.1 mm", "z_neck", 0, y).cyl(R, "join", "ob_shaft_d", "z_neck-0.5 mm", "z_neck+ob_shaft_len", 0, y)
    .box(R, "cut", "-rod_a_d", "rod_a_d", `${y}+ob_flat_t-ob_shaft_d/2`, `${y}+rod_a_d`, "z_neck+ob_shaft_len-ob_flat_len", "z_neck+ob_shaft_len+1 mm")
    .box(R, "cut", "rod_a_d/2-shaft_flat", "rod_a_d", `${y}-rod_a_d`, `${y}+rod_a_d`, "z_rocker-2 mm", "z_rocker+rocker_t");
  for (const [n, z] of [["Bearings front", "ob_face-3 mm-bush_l"], ["Bearings rear", "z_plug_a"]]) d.cyl(n, "new", "bush_od", z, `${z}+bush_l`, 0, y).cyl(n, "cut", "rod_a_d", `${z}-1 mm`, `${z}+bush_l+1 mm`, 0, y);
}

// Carries the cell and the board, with the display module on the board.
// Bench rig for the handle's own motor holder: an open stand with the same room as inside the body. The holder is fixed
// with the same two side screws, so the real parts are tested, and the motor is changed as in the handle.
export function plusRig() {
  const d = new Design(plusSizes, plusParams), T = "Rig stand", W = "in_a_x+3 mm", z0 = "z_motor_r-6 mm", z1 = "-0.05 mm";
  plusCartridge(d);
  d.box(T, "new", `-(${W})`, W, "in_a_bot-4 mm", "5 mm", z0, z1).box(T, "join", "-24 mm", "24 mm", "in_a_bot-4 mm", "in_a_bot-0.8 mm", z0, z1)
    .rrect("Rig room", "new", outline("a"), "z_motor_r-7 mm", "1 mm").add("solid.combine", { target: T, tools: ["Rig room"], operation: "cut", name: "Room" });
  for (const s of [1, -1]) {
    d.rod(T, "cut", "2.2 mm", [`${s}*8 mm`, "2.5 mm", "z_screw_f"], [s, 0, 0], "12 mm");
    for (const z of ["-14 mm", "z_motor_r+8 mm"]) d.rod(T, "cut", "4.2 mm", [`${s}*19.5 mm`, "in_a_bot-5 mm", z], [0, 1, 0], "6 mm"); // to screw it to a plank
  }
  return d;
}

function plusChassis(d) {
  const H = "Chassis plus", bay = (z0, z1) => d.cyl(H, "cut", "cell_d+0.3 mm", z0, z1, 0, "cell_y")
    .box(H, "cut", "-cell_d/2-0.15 mm", "cell_d/2+0.15 mm", "-tube_od", "cell_y", z0, z1);
  d.rrect(H, "new", outline("b", "in_gap"), "z_rear", "z_sleeve").rrect(H, "join", outline("a", "in_gap"), "z_bay_f+0.2 mm", "z_sleeve");
  bay("z_bay_r", "z_bay_f");
  d.cyl(H, "cut", "4 mm", "z_sleeve-1.4 mm", "z_sleeve+1 mm", 0, "motor_y") // the end of the motor's shaft
    // Board slot with two narrow lips, and an opening below it for wires.
    .box(H, "cut", "-pcb_w/2-0.1 mm", "pcb_w/2+0.1 mm", "pcb_y-pcb_t-0.1 mm", "pcb_y+0.1 mm", "z_bay_r-0.1 mm", "z_sleeve+1 mm")
    .box(H, "cut", "-pcb_w/2+0.8 mm", "pcb_w/2-0.8 mm", "pcb_y-0.1 mm", "tube_od", "z_rear-1 mm", "z_sleeve+1 mm")
    .box(H, "cut", "-tube_od/2", "tube_od/2", "pcb_y+0.8 mm", "tube_od", "z_rear-1 mm", "z_sleeve+1 mm")
    .prism(H, "cut", "XY", [["-7 mm", "pcb_y"], ["-7 mm", "pcb_y-pcb_t-0.1 mm"], ["-5 mm", "pcb_y-pcb_t-2.1 mm"], ["5 mm", "pcb_y-pcb_t-2.1 mm"], ["7 mm", "pcb_y-pcb_t-0.1 mm"], ["7 mm", "pcb_y"]], "z_bay_r", "z_bay_f")
    // Plus sign at the button end of the cell bay.
    .box(H, "cut", "-10 mm", "-7 mm", "-4 mm", "-3.4 mm", "z_bay_f-3 mm", "z_bay_f-2 mm");
  // Raised ring: a cell put in backwards cannot reach the front contact.
  d.cyl(H, "join", "12 mm", "z_bay_f-guard_h", "z_bay_f+0.5 mm", 0, "cell_y")
    .cyl(H, "cut", "7 mm", "z_bay_f-guard_h-1 mm", "z_bay_f", 0, "cell_y");
  // Pocket for the charger's thermistor. A soft plug behind it is held in by the body, so it cannot come loose.
  const on = (r) => [`(${r})*cos(ntc_a)`, `cell_y+(${r})*sin(ntc_a)`, "z_ntc"], out = ["cos(ntc_a)", "sin(ntc_a)", 0];
  d.rod(H, "cut", "ntc_d", on("cell_d/2-1 mm"), out, "9 mm")
    .box(H, "cut", "8 mm", "tube_od/2", "0.6 mm", "2.8 mm", "z_ntc", "z_ntc+12 mm"); // its wires run forward
  d.rod("Thermistor (bought)", "new", "2.4 mm", on("cell_d/2+0.02 mm"), out, "ntc_t");
  d.rod("Thermistor plug", "new", "ntc_d-0.3 mm", on("cell_d/2+ntc_t+0.05 mm"), out, "ntc_plug");
  d.cyl("Cell 14500 (bought)", "new", "cell_d", "z_cell-cell_len+1 mm", "z_cell-1 mm", 0, "cell_y").cyl("Cell 14500 (bought)", "join", "5.5 mm", "z_cell-1.5 mm", "z_cell", 0, "cell_y");

  d.box("Handle board plus", "new", "-pcb_w/2", "pcb_w/2", "pcb_y-pcb_t", "pcb_y", "z_board-plus_pcb_len", "z_board");
  // The bought display module, its plug taken off. Its small parts face the board, on foam tape.
  const O = "Display module (bought)", face = "oled_y+oled_t";
  d.box(O, "new", "-oled_w/2", "oled_w/2", `${face}-2.78 mm`, `${face}-1.43 mm`, "z_oled-oled_l", "z_oled")
    .box(O, "join", "-8.55 mm", "8.55 mm", `${face}-1.45 mm`, face, "z_oled-40.3 mm", "z_oled-4.5 mm")
    .box(O, "join", "-4.65 mm", "4.65 mm", `${face}-2.78 mm`, `${face}-0.7 mm`, "z_oled-oled_l-1.5 mm", "z_oled-41.5 mm")
    .box(O, "join", "-7 mm", "7 mm", `${face}-4.28 mm`, `${face}-2.7 mm`, "z_oled-38 mm", "z_oled-4 mm");
}

// What the outside carries: the room inside the body, and the clear window over display and touch sensor.
// Outline of the window's pocket, made smaller by the given amount all round.
const inWindow = (by) => [`win_x-(${by})`, `z_win_r+(${by})`, `z_win_f-(${by})`, `win_r-(${by})`];

// Clear window, cured into its pocket. The pockets are tools that the body is cut with.
// One clear sheet over the display and the touch area, dark from behind. Nothing passes through it. A hollow and
// raised marks let the thumb find the touch area without looking. The touch sensor is glued to its back.
function clearWindow(d, W, gap) {
  const R = "touch_r", y = "flat_y-0.1 mm-touch_deep+touch_r";
  d.face(W, "new", inWindow(gap), "flat_y-0.1 mm-win_t", "flat_y-0.1 mm")
    .add("solid.cylinder", { diameter: `2*${R}`, base: [0, y, "z_ok-touch_len/2"], axis: "Z", height: "touch_len", ...d.how(W, "cut") });
  for (const s of ["+", "-"]) d.add("solid.sphere", { diameter: `2*${R}`, center: [0, y, `z_ok${s}touch_len/2`], ...d.how(W, "cut") });
  const up = (x0, z0, dia, top) => d.rod(W, "join", dia, [x0, "flat_y-win_t+0.4 mm", z0], [0, 1, 0], `win_t-0.5 mm-(${top})`);
  up(0, "z_ok", "2 mm", "touch_deep-0.35 mm");
  for (const [x, z, down] of [[0, 1, 0.46], [0, -1, 0.46], [1, 0, 0.35], [-1, 0, 0.35]]) {
    const at = (k) => [x ? `${x}*4.7 mm` : `${k} mm`, x ? `z_ok+${k} mm` : `z_ok+(${z})*6.4 mm`], top = `${down} mm-0.22 mm`;
    for (const k of [-1, 1]) up(...at(k), "0.7 mm", top);
    d.box(W, "join", x ? `${x}*4.7 mm-0.35 mm` : "-1 mm", x ? `${x}*4.7 mm+0.35 mm` : "1 mm", "flat_y-win_t+0.4 mm", `flat_y-0.1 mm-(${top})`, x ? "z_ok-1 mm" : `z_ok+(${z})*6.4 mm-0.35 mm`, x ? "z_ok+1 mm" : `z_ok+(${z})*6.4 mm+0.35 mm`);
  }
}
function windowPocket(d) {
  d.face("Window pocket", "new", inWindow("0 mm"), "flat_y-0.1 mm-win_t", "flat_y+4 mm")
    // An opening for the display, and a recess for the touch board. That board is wider than the window: it is glued
    // under the edge of the body, and the window is glued on it.
    .face("Window pocket", "join", ["win_x-win_ledge", "z_ok", "z_win_f-win_ledge", "2 mm"], "in_a_top-3.4 mm", "flat_y-win_t")
    .face("Window pocket", "join", ["touch_w/2+0.2 mm", "z_ok+touch_up-touch_l-0.2 mm", "z_ok+touch_up+0.2 mm", "0.4 mm"], "in_b_top-4 mm", "flat_y-0.1 mm-win_t");
}
function windowParts(d) { clearWindow(d, "Window", "0.1 mm"); windowPocket(d); }

// Open cup with the real window joint, to find leaks before a whole body is printed.
export function testCup() {
  const d = new Design(plusSizes, plusParams), C = "Test cup", f = "z_win_f+4 mm", r = "z_win_r-4 mm";
  d.box(C, "new", "-13 mm", "13 mm", "-14.5 mm", "flat_y", r, f)
    .box(C, "cut", "-10 mm", "10 mm", "-15 mm", "in_b_top", `${r}+2 mm`, `${f}-2 mm`).box(C, "cut", "-10 mm", "10 mm", "0 mm", "in_a_top", "z_oled-40.7 mm", `${f}-2 mm`);
  windowPocket(d);
  d.add("solid.combine", { target: C, tools: ["Window pocket"], operation: "cut", name: "Pocket" });
  clearWindow(d, "Test window 0.1", "0.1 mm"); clearWindow(d, "Test window 0.2", "0.2 mm");
  return d;
}

function plusBody(d) {
  // Room inside the body: high over the display's glass, lower over the rear end of its board, lowest under the pad.
  const V = "Room";
  d.rrect(V, "new", outline("a"), "z_oled-40.7 mm", "1 mm");
  for (const [top, z0, z1] of [["in_c_top", "z_oled-oled_l-2.3 mm", "z_oled-40.7 mm"], ["in_b_top", "z_bay_f-0.3 mm", "z_oled-oled_l-2.3 mm"]]) {
    const T = `Room up to ${top}`;
    d.rrect(T, "new", outline("a"), z0, z1).box(T, "cut", "-tube_od", "tube_od", top, "tube_od", `${z0}-1 mm`, `${z1}+1 mm`)
      .add("solid.combine", { target: V, tools: [T], operation: "join", name: T });
  }
  d.rrect(V, "join", outline("b"), "z_tail+tail_floor", "z_bay_f-0.3 mm");
  // Charging coil in a shallow pocket in the back of the body, under the grip. The brush charges lying down.
  d.rod("Receiver coil (bought)", "new", "coil_d", [0, "core_bot+coil_pocket-0.05 mm-coil_t", "z_coil"], [0, 1, 0], "coil_t");
  windowParts(d);
  // Touch board, with its chip on the back.
  d.box("Touch board", "new", "-touch_w/2", "touch_w/2", "flat_y-0.15 mm-win_t-touch_t", "flat_y-0.15 mm-win_t", "z_ok+touch_up-touch_l", "z_ok+touch_up");

  // Body: one closed resin part, open only at the head end, and under the window.
  const B = "Body", G = "Grip plus", core = (by) => [`core_x+(${by})`, `core_bot-(${by})`, `core_top+(${by})`, `core_r+(${by})`],
    back = (by) => [`core_x+(${by})`, `core_bot-(${by})`, `core_bot+7 mm+(${by})`, `core_rb+(${by})`];
  d.outside(B, "new", [-88.5, -80, -70, -58, -45, -34, -24, -15, -9, -4.5, -2, -0.05]).rrect(B, "join", core("0 mm"), "z_tail", "z_seam+2 mm")
    .rrect(B, "join", back("0 mm"), "z_tail", "z_seam+1 mm") // squarer at the back, so that the coil's pocket fits
    .rrect(B, "join", core("0.3 mm"), "z_tail+6 mm", "z_tail+8 mm") // low ridge that keeps the grip on
    .add("solid.combine", { target: B, tools: ["Room", "Window pocket"], operation: "cut", name: "Hollow the body" });
  // Coil pocket, filled with epoxy, and a groove for its two wires. They enter the body through one hole behind the cell.
  d.rod(B, "cut", "coil_d+0.6 mm", [0, "core_bot-1 mm", "z_coil"], [0, 1, 0], "coil_pocket+1 mm")
    .box(B, "cut", "-core_x-1 mm", "core_x+1 mm", "core_bot-1 mm", "core_bot+coil_pocket", "z_coil-5 mm", "z_coil+5 mm") // open at both sides, instead of a paper-thin rim
    .box(B, "cut", "-1.5 mm", "1.5 mm", "core_bot-1 mm", "core_bot+coil_pocket", "z_wires-0.8 mm", "z_coil")
    .rod(B, "cut", "1.6 mm", [0, "core_bot-1 mm", "z_wires"], [0, 1, 0], "in_b_bot-core_bot+2 mm");
  for (const s of [1, -1]) d.rod(B, "cut", "2.2 mm", [`${s}*8 mm`, "2.5 mm", "z_screw_f"], [s, 0, 0], "12 mm").rod(B, "cut", "4.2 mm", [`${s}*(in_a_x+1.3 mm)`, "2.5 mm", "z_screw_f"], [s, 0, 0], "12 mm");
  // Soft grip, printed in TPU and pushed on from the rear.
  d.outside(G, "new", [-144.8, -140, -137, -131, -124, -114, -105, -97, -91.5, -88.7]).rrect(G, "cut", core("0.05 mm"), "z_tail-2 mm", "z_seam+1 mm").rrect(G, "cut", back("0.05 mm"), "z_tail-2 mm", "z_seam+1 mm")
    .rrect(G, "cut", core("0.35 mm"), "z_tail+5.8 mm", "z_tail+8.2 mm");
  d.add("solid.fillet", { body: G, edges: [[...section(-144.8)[0], -144.8]], radius: "0.8 mm", name: "Soft edge at the tail" });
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
export function chargerRing(G = "Charger ring", own = {}) {
  const d = new Design(own), w = "2*ring_wall";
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
// first-print is for a filament printer. The resin plates fit the 200 x 125 mm platform of a Formlabs Form Studio 1.
const drive = ["bearing-block", "shaft-stop", "shaft-stop", "slotted-rocker-plus", "slotted-rocker-plus", "slot-crank-plus", "slot-crank-plus"];
const plates = [
  { name: "first-print", bed: 170, gap: 5, parts: ["gauge-a", "gauge-b", "rig-stand", "cartridge-plus", "neck-plus", "fit-block", ...drive] },
  { name: "resin-1-gear-test", bed: 180, gap: 5, parts: ["gear-cup-1", "gear-cup-2", "gear-cup-3", "test-ring", "slip-arm"] },
  { name: "resin-2-bench-rig", bed: 185, gap: 5, parts: ["rig-stand", "cartridge-plus", "neck-plus", "ring-gear", "ring-gear", ...drive] },
  { name: "resin-3-gauges", bed: 185, gap: 5, parts: ["gauge-a", "gauge-b", "fit-block"] },
];
function writePlate(plate) {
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
  head.write(`OpenToothbrush ${plate.name}, millimetres`); head.writeUInt32LE(body.length / 50, 80);
  writeFileSync(join(out, "stl", `${plate.name}.stl`), Buffer.concat([head, body]));
  console.log(`built ${plate.name} plate, ${plate.bed} x ${Math.ceil(y + row)} mm`);
}

// Print orientation per part: the world direction that points up on the printer.
const up = [0, 0, 1], down = [0, 0, -1];
const shared = { Chassis: [0, -1, 0], "Tail plug": up, Grip: up };
export const designs = {
  "handle-a": handleA, "handle-b": handleB, "handle-plus": handlePlus, "test-cup": testCup, "gear-test": gearTest, "rig-plus": plusRig, dock, "charger-ring": () => chargerRing(), "bench-rig": () => benchRig(), "bench-rig-slot": benchRigSlot, "crank-gauge": crankGauge, "metal-parts": metalParts, "fit-tests": fitTests,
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
  "handle-plus": { Body: up, "Neck plus": up, "Cartridge plus": down, "Chassis plus": up, "Seal bush": up, "Bearing block": up, "Shaft stop": up, "Slotted rocker": up, "Slot crank": up, "Ring gear": up, "Grip plus": up, Window: [0, 1, 0], "Thermistor plug": up },
  "test-cup": Object.fromEntries(["Test cup", "Test window 0.1", "Test window 0.2"].map((n) => [n, [0, 1, 0]])),
  "rig-plus": { "Rig stand": [0, 1, 0] },
  "gear-test": { "Test ring": up, "Gear cup 1": up, "Gear cup 2": up, "Gear cup 3": up, "Slip arm": up },
  "fit-tests": { "Seal plug 1": up, "Seal plug 2": up, "Fit block": up },
  "mould-a": { "Mould A core": up, "Mould A cup": down },
  "mould-b": { "Mould B core": up, "Mould B cup": down },
  "gauge-a": Object.fromEntries(gaugeANames.map(([n]) => [n, up])),
  "gauge-b": Object.fromEntries(gaugeBNames.map(([n]) => [n, up])),
};
const mesh = { chord: 0.02, flat_faces: "compact", curved_faces: "chord" };
// The handle's crank and rocker differ from the bench rig's, so their files have their own names.
const fileName = (file, body) => file === "handle-plus" && /^Slot/.test(body) ? `${slug(body)}-plus` : slug(body);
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
      steps.push({ command: "file.export", params: { path: join(out, "stl", `${fileName(file, body)}.stl`), bodies: [body], ...mesh } });
    }
    if (file === "metal-parts") for (const body of ["Crank", "Link", "Rocker"]) steps.push({ command: "file.export", params: { path: join(out, "step", `${slug(body)}.step`), bodies: [body] } });
    if (!steps.length) return;
    await solidcraft(["run", "-", "--in", design, "--quiet"], JSON.stringify({ commands: steps }));
    console.log("built", file);
  }));
  if (!only.length) plates.forEach(writePlate);
}
