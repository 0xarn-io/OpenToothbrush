"""How hard do loose parts knock? The present drive's pins against the slotted rocker. Writes knock.json.

A pin is free inside its gap; the wall then pushes back like a stiff, slightly damped spring. That
stiffness is assumed, so trust the comparison and not the newtons.
"""
import json, math, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import mujoco
import numpy as np
import drive, mj
from run import CASES, load


def slot(d, f, gap, k, hz=70.0, ms=400, dt=0.002, volts=None, plain=None, jam_at=None, jam_angle=0.0, th0=0.0, ramp=0, cell=3.2):
    """Crank and slotted rocker as two MuJoCo bodies that touch only through the slot walls.
    plain: friction figure for a bare 2 mm pin sliding in the slot, instead of a ball bearing."""
    p, i = d.p, d.i; r, g, t = p["slot_r"], -p["ob_y"], p["slot_t"]; rb = i["rocker_density"]
    a, b = g - r, g + r
    _, J0 = drive.flat_part([(0, 0, 8), (b, 0, 8)], [((0, 0), (b, 0), 8)], [(q, 0, 5.1) for q in np.linspace(a, b, 60)], t, rb, (0, 0))
    Jr = J0 + math.pi * 3.2**2 * p["rocker_t"] * rb * 3.2**2 / 2 + d.J_parts["shaft"] + d.J_parts["head"]
    Jr = getattr(d, "slot_J", Jr)  # home.py works it out for the drive as drawn now
    Jc = d.Jc + 0.35 * r * r; fl = f'solreffriction="{4*dt} 1" solimpfriction=".999 .999 .001"'
    m = mujoco.MjModel.from_xml_string(f"""<mujoco><compiler angle="radian" inertiafromgeom="false"/>
      <option timestep="{dt}" gravity="0 0 0" integrator="implicitfast" iterations="50" tolerance="1e-12"><flag contact="disable"/></option>
      <worldbody><body><inertial pos="0 0 0" mass="1" diaginertia="{Jc} {Jc} {Jc}"/><joint name="crank" axis="0 0 1" frictionloss="{d.drag}" {fl}/></body>
      <body pos="0 {-g} 0"><inertial pos="0 0 0" mass="1" diaginertia="{Jr} {Jr} {Jr}"/><joint name="rocker" axis="0 0 1" stiffness="{d.boot}" springref="0" frictionloss="{f}" {fl}/></body></worldbody></mujoco>""")
    x = mujoco.MjData(m); w = 2 * math.pi * hz / 1000; C0 = np.array([r * math.cos(th0), r * math.sin(th0) + g]); psi0 = math.atan2(C0[1], C0[0]) - math.pi / 2
    x.qpos[:] = th0, psi0; x.qvel[:] = w, w * r * (C0[1] * math.sin(th0) + C0[0] * math.cos(th0)) / (C0 @ C0)
    c = 0.3 * math.sqrt(k * Jr / g**2); sm = lambda v: math.tanh(v / 0.01)
    wf, integ, V, N, If = w, 2.6, 2.6, 0.0, 0.0; n = int(ms / dt); log = np.empty((n, 9)); hits = []
    for q in range(n):
        th, ps = x.qpos; wc, wr = x.qvel
        if jam_at is not None and q * dt > jam_at and (th - jam_angle) % (2 * math.pi) < 1.5 * wc * dt:
            m.dof_frictionloss[1] = 1e5; jam_at = None  # the brush stops dead
        wf += (wc - wf) * dt / 15; e = w - wf; integ += 0.15 * e * dt; V = volts or integ + 2 * e
        if ramp: V = min(i["fw_volts"] + min(i["fw_comp_ohm"] * If, i["fw_boost_max"]), cell) * min(1, q * dt / ramp)  # the firmware's soft start
        amp = (V - d.kt * wc) / d.Rt; If += (amp - If) * dt / 15
        Cx, Cy = r * math.cos(th), r * math.sin(th); vx, vy = -Cy * wc, Cx * wc
        ux, uy = -math.sin(ps), math.cos(ps)  # along the slot
        rho = Cx * ux + (Cy + g) * uy; y = -Cx * uy + (Cy + g) * ux; vy_ = -vx * uy + vy * ux - rho * wr; vs = vx * ux + vy * uy
        over = abs(y) - gap / 2; s = math.copysign(1, y)
        F = max(0.0, k * over + c * vy_ * s) if over > 0 else 0.0
        if F > 0 and N == 0: hits.append((q * dt, abs(vy_)))
        N = F; fx, fy = -uy * s * F, ux * s * F  # pin on slot wall
        fs = 0.02 * F * sm(vs); a_ = i["crank_pin_mu"] * F * sm(wc - wr)
        x.qfrc_applied[0] = d.kt * amp - (Cx * fy - Cy * fx) - a_ - d.fr_motor * F * sm(wc) - fs * (Cx * uy - Cy * ux)
        x.qfrc_applied[1] = s * F * rho + a_ - d.fr_bush * F * sm(wr)
        if plain is not None:  # undo the bearing's friction and rub the pin's surface on the wall
            slip = -plain * F * sm(vs - s * (wc - wr)); fx, fy = slip * ux, slip * uy
            px, py = Cx - s * uy, Cy + s * ux  # where pin and wall touch
            x.qfrc_applied[0] += a_ + fs * (Cx * uy - Cy * ux) + px * fy - py * fx - d.fr_motor * (math.hypot(1, plain) - 1) * F
            x.qfrc_applied[1] += -a_ - (px * fy - (py + g) * fx)
        mujoco.mj_step(m, x); log[q] = q * dt, x.qpos[0], x.qvel[0], amp, x.qpos[1], x.qvel[1], F, F, V
    R = {kk: log[:, j] for j, kk in enumerate("t th w amp psi vpsi fC fQ V".split())} | {"dt": dt}
    last = [v for t_, v in hits if t_ > ms - 5000 / hz]
    return R, (max(last) if last else 0.0)


def job(a):
    kind, gap, k, case = a
    d = drive.Drive(drive.load_params(), **(dict(crank_pin_mu=0.01) if kind == "slot" else {})); f = load(d, *CASES[case])
    if kind == "slot": r, v = slot(d, f, gap, k)
    else: r, v = mj.run(d, f, law="speed", start_hz=70.0, pins="loose", play=gap, contact_k=k, ms=400), None
    s = mj.summary(d, r, turns=5)
    return dict(kind=kind, gap=gap, stiffness=k, case=case, peak=max(s["pin_peak"], s["rock_peak"]), mean=s["pin_mean"], swing=s["swing"], amps=s["amps"], volts=s["volts"], hit_speed=v)


if __name__ == "__main__":
    jobs = [(kind, g, k, c) for kind in ("link", "slot") for c in ("normal", "hard") for g, k in ((0, 200), (.05, 200), (.1, 200), (.2, 200), (.1, 100), (.1, 300))]
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex: out = list(ex.map(job, jobs))
    for o in out: print(" ".join(f"{k}={v:.2f}" if isinstance(v, float) else f"{k}={v}" for k, v in o.items()))
    Path(__file__).with_name("knock.json").write_text(json.dumps(out, indent=1, default=float), "utf8")
