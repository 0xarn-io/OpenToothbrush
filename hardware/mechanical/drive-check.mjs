// Cartridge A's crank drive on paper: torque, motor current, forces and wear.
//   node drive-check.mjs
// Sizes come from params.json. Every other input is listed here with where it comes from.
import { readFileSync } from "node:fs";
const p = JSON.parse(readFileSync(new URL("params.json", import.meta.url), "utf8"));
const mm = (n) => parseFloat(p[n][0]) / 1000;
const r = mm("crank_r"), R = mm("rocker_r"), L = mm("link_l"), Y = mm("ob_y"), pin = mm("link_pin_d"), tLink = mm("link_t");

const f = 70, w = 2 * Math.PI * f; // Hz, docs/02
const motor = { v: 3, rpm: 6223, i0: 0.08, ohm: [1.5, 1.7] }; // seller of the FF-180SH-2290: 6,223 rpm, 80 mA, 1.8 A stalled. Winding: 3 V / 1.8 A, and 10 % less
const kt = (motor.v - motor.i0 * 1.6) / (motor.rpm * Math.PI / 30); // N m per A
const loop = 0.4; // ohm, driver, shunt and wires, assumed
const contact = 4.3e-3; // m, 2/3 of an assumed 6.5 mm brush radius
const cases = { light: { force: 1.0, mu: 0.1 }, normal: { force: 1.5, mu: 0.3 }, hard: { force: 2.5, mu: 0.5 } }; // N; friction is an assumption
const boot = 0.4e6 * 2 * Math.PI * (2.2e-3) ** 3 * 0.8e-3 / mm("boot_a_free"); // N m per rad, thin sleeve, soft silicone (0.4 MPa assumed)
const inertia = 1.2e-8; // kg m2, assumed: 1 g of moving head at 3.5 mm
const muPin = 0.3; // dry plastic on steel, assumed

const wrap = (a) => Math.atan2(Math.sin(a), Math.cos(a));
const N = 3600, pose = [];
for (let k = 0; k < N; k++) {
  const a = 2 * Math.PI * k / N, cx = r * Math.cos(a), cy = r * Math.sin(a), D = Math.hypot(cx, cy - Y);
  const q = (R * R - L * L + D * D) / (2 * D), h = Math.sqrt(R * R - q * q);
  const px = (cx * q + (cy - Y) * h) / D, py = Y + ((cy - Y) * q - cx * h) / D;
  pose.push({ rock: Math.atan2(py - Y, px), link: Math.atan2(cy - py, cx - px), arm: Math.abs(px * (cy - py) - (py - Y) * (cx - px)) / L });
}
const at = (k) => pose[(k + N) % N], step = 2 * Math.PI / N;
const mean0 = (Math.max(...pose.map((x) => x.rock)) + Math.min(...pose.map((x) => x.rock))) / 2;
const rate = (k, n) => wrap(at(k + 1)[n] - at(k - 1)[n]) / (2 * step);
const ratioMax = Math.max(...pose.map((_, k) => Math.abs(rate(k, "rock"))));

console.log(`motor: ${(kt * 1000).toFixed(1)} mN m per A; at 3.0 V held still ${motor.ohm.map((o) => `${(3 / o).toFixed(1)} A, ${((3 / o - motor.i0) * kt * 1000).toFixed(1)} mN m`).join(" to ")}`);
console.log(`swing ${((Math.max(...pose.map((x) => x.rock)) - Math.min(...pose.map((x) => x.rock))) * 57.2958).toFixed(1)} deg; boot ${(boot * 0.425 * 1000).toFixed(2)} mN m at the ends`);
console.log("case    head mN m  motor mN m   amps   volts needed   link N mean/peak   crank hole PV MPa m/s   crank/rocker hole slide m per 2 min");
const out = {};
for (const [name, c] of Object.entries(cases)) {
  const head = c.mu * c.force * contact;
  let work = 0, sum = 0, peak = 0, wearC = 0, wearR = 0, slideC = 0, slideR = 0;
  for (let k = 0; k < N; k++) {
    const v = rate(k, "rock"), acc = (rate(k + 1, "rock") - rate(k - 1, "rock")) / (2 * step) * w * w;
    const T = head * Math.sign(v) + boot * (at(k).rock - mean0) + inertia * acc;
    const F = Math.abs(T) / at(k).arm;
    const turnC = Math.abs(1 - rate(k, "link")) * pin / 2 * step, turnR = Math.abs(rate(k, "link") - v) * pin / 2 * step;
    work += T * v * step + muPin * F * (turnC + turnR);
    sum += F; peak = Math.max(peak, F); wearC += F * turnC; wearR += F * turnR; slideC += turnC; slideR += turnR;
  }
  const Tm = work / (2 * Math.PI), i = motor.i0 + Tm / kt;
  const o = out[name] = { mean: sum / N, peak, wearC: wearC * f, wearR: wearR * f };
  console.log(`${name.padEnd(8)}${(head * 1000).toFixed(1).padStart(6)}${(Tm * 1000).toFixed(2).padStart(12)}${i.toFixed(2).padStart(9)}   ${motor.ohm.map((x) => (kt * w + i * (x + loop)).toFixed(1)).join(" to ")}${o.mean.toFixed(1).padStart(12)} / ${peak.toFixed(1)}${(o.wearC / (pin * tLink) / 1e6).toFixed(2).padStart(16)}${(slideC * f * 120).toFixed(0).padStart(20)} / ${(slideR * f * 120).toFixed(0)}`);
}
// Wear: volume = k x force x distance, spread over pin diameter x link thickness.
// The wear rates are assumed. We found no source we could confirm for a printed hole on a steel pin.
const area = pin * tLink * 1e6, wall = 1.15;
console.log("\nhole growth in the link, mm (normal case)         per 2 min   per 10 h   hours to 0.2 mm");
for (const [what, k] of [["bad: 5e-4 mm3/N m", 5e-4], ["middle: 1e-4", 1e-4], ["good: 1e-5", 1e-5]])
  for (const [end, q] of [["crank", out.normal.wearC], ["rocker", out.normal.wearR]])
    console.log(`${`${what}, ${end} end`.padEnd(48)}${(k * q * 120 / area).toFixed(4)}${(k * q * 36000 / area).toFixed(2).padStart(10)}${(0.2 * area / (k * q) / 3600).toFixed(1).padStart(12)}`);
console.log(`wall around the link holes: ${wall} mm`);
// A jam: motor torque, then the spinning rotor stopping dead.
const stall = (3 / motor.ohm[0] - motor.i0) * kt, rotor = [1e-7, 2e-7]; // kg m2, assumed
const k = [1e5, 3e5]; // N/m, assumed stiffness of link, rocker and motor shaft together
console.log(`\njam: steady link force ${(stall / r).toFixed(0)} N square to the crank, about ${(stall / r / Math.sin(0.35)).toFixed(0)} N at 20 deg to it; sudden stop ${Math.sqrt(rotor[0] * w * w * k[0]).toFixed(0)} to ${Math.sqrt(rotor[1] * w * w * k[1]).toFixed(0)} N`);
const net = (4.4 - 2.1) * tLink * 1000;
console.log(`link net section ${net.toFixed(1)} mm2 breaks near ${(net * 25).toFixed(0)} N (printed PETG at an assumed 25 MPa)`);
const J = 80, T = J * R;
console.log(`rocker: ${((R - mm("rod_a_d") / 2 - pin / 2) * 1000).toFixed(2)} mm of plastic between its two holes; an ${J} N jam presses the cross-pin into the hub at about ${(T / (2 * 2.35e-3) / (1e-3 * 1.7e-3) / 1e6).toFixed(0)} MPa`);
