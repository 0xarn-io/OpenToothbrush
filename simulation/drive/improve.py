"""How the present drive was chosen: changes to the first one (commit 3237c9d), one at a time and together.
Writes improve.json, about a minute.

Every idea is judged without firmware settings: which voltage and current hold 70 swings a second,
and how fast the brush turns with the cell's whole voltage (never counted above 70).
"""
import json, math, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import mujoco
import numpy as np
import drive, mj
from run import CASES, load

BASE = drive.load_params(crank_r=1.2, rocker_r=3, link_l=5.5)  # the first drive, with bronze bushes
SWING = math.degrees(drive.Drive(BASE).swing)
BALL = 0.01  # assumed: ball bearing, as friction on the shaft's surface, seals and grease included


def sized(r, L, target=SWING, **more):
    """Drive with crank throw r and link L, and the rocker arm that gives the target swing."""
    lo, hi = 1.55 * r, 6.0
    f = lambda R: math.degrees(drive.Drive({**BASE, "crank_r": r, "rocker_r": R, "link_l": L}).swing)
    for _ in range(18):
        m = (lo + hi) / 2
        try: big = f(m) > target or math.isnan(f(m))
        except ValueError: big = True
        lo, hi = (m, hi) if big else (lo, m)
    return {"crank_r": r, "rocker_r": round((lo + hi) / 2, 2), "link_l": L, **more}


def fits(d):
    """Does the moving linkage stay inside the window of today's cartridge? 0.3 mm to spare."""
    th = np.linspace(0, 2 * np.pi, 181); k = d.kin(th)
    px, py = d.R * k["nR"][0], d.Y + d.R * k["nR"][1]
    side = d.p["motor_a_t"] / 2 + 0.1 - 0.3; bore = d.p["tube_id"] / 2 - 0.3
    pin = d.p["link_pin_d"]
    ok = (abs(px) + 2.3).max() < side and (np.hypot(px, py) + 2.3).max() < bore and d.r + 2.2 < side
    return bool(ok and d.r + pin / 2 + 0.9 <= d.p["crank_od"] / 2 and d.p["crank_od"] / 2 < side and d.R >= 3 and d.L >= 4.4)


def slot_run(d, load, r, volts=None, hz=70.0, ms=300, dt=0.002):
    """The other mechanism: a small ball bearing on the crank pin runs in a slotted rocker. No link.
    The slot reaches past the brush shaft, so the slotted plate lies behind the shaft's end, in the plane
    of today's link, joined to a hub on the shaft. The bushes therefore see the same overhang as today."""
    i, g, t = d.i, 5.5, 2.5
    m_f, J_f = drive.flat_part([(0, 0, 6.4), (g + r + 2.5, 0, 0.01)], [((0, 0), (g + r + 2.5, 0), 8.0)], [(0, 0, 3.0)], t, i["rocker_density"], (0, 0))
    x0, x1 = g - r - 2.5, g + r + 2.5
    # Take the slot itself away again.
    m_s = (x1 - x0) * 5 * t * i["rocker_density"]; J_s = m_s * (((x0 + x1) / 2) ** 2 + ((x1 - x0) ** 2 + 25) / 12)
    hub = math.pi * 3.2**2 * d.p["rocker_t"] * i["rocker_density"]
    Jr = J_f - J_s + hub * 3.2**2 / 2 + d.J_parts["shaft"] + d.J_parts["head"]
    Jc = d.Jc + 0.35 * r * r
    fl = f'solreffriction="{4*dt} 1" solimpfriction=".999 .999 .001"'
    psi0 = math.atan2(g, r)  # crank starts along +x; the shaft sits at y = -5.5
    m = mujoco.MjModel.from_xml_string(f"""<mujoco><compiler angle="radian" inertiafromgeom="false"/>
      <option timestep="{dt}" gravity="0 0 0" integrator="implicitfast" iterations="50" tolerance="1e-12"><flag contact="disable"/></option>
      <worldbody><body><inertial pos="0 0 0" mass="1" diaginertia="{Jc} {Jc} {Jc}"/><joint name="crank" axis="0 0 1" frictionloss="{d.drag}" {fl}/><site name="c" pos="{r} 0 0"/></body>
      <body pos="0 {-g} 0" quat="{math.cos(psi0/2)} 0 0 {math.sin(psi0/2)}"><inertial pos="0 0 0" mass="1" diaginertia="{Jr} {Jr} {Jr}"/>
        <joint name="rocker" axis="0 0 1" stiffness="{d.boot}" springref="{math.pi/2-psi0}" frictionloss="{load}" {fl}/>
        <body pos="{math.hypot(g, r)} 0 0"><inertial pos="0 0 0" mass="0.1" diaginertia="1 1 1"/><joint name="s" type="slide" axis="1 0 0"/><site name="s"/></body></body></worldbody>
      <equality><connect site1="c" site2="s" solref="{4*dt} 1" solimp=".9999 .9999 .001"/></equality></mujoco>""")
    x = mujoco.MjData(m); w = 2 * math.pi * hz / 1000
    # Matching start speeds: pin velocity split along and across the slot.
    x.qvel[:] = w, w * r * math.cos(psi0) / math.hypot(g, r), w * r * math.sin(psi0)
    fr_b = d.fr_bush; sm = lambda v: math.tanh(v / 0.01)
    wf, integ, V, F = w, 2.8, volts or 2.8, 0.0; n = int(ms / dt); log = np.empty((n, 9))
    for q in range(n):
        wc, wr, vs = x.qvel
        if volts is None:
            wf += (wc - wf) * dt / 15; e = w - wf; integ += 0.15 * e * dt; V = integ + 2 * e
        amp = (V - d.kt * wc) / d.Rt
        a = i["crank_pin_mu"] * 1.0 * F * sm(wc - wr)  # bearing on the 2 mm pin
        x.qfrc_applied[:] = d.kt * amp - a - d.fr_motor * F * sm(wc), a - fr_b * F * sm(wr), -0.02 * F * sm(vs)  # 0.02: rolling along the slot, assumed
        mujoco.mj_step(m, x); F = math.hypot(x.efc_force[0], x.efc_force[1])
        log[q] = q * dt, x.qpos[0], x.qvel[0], amp, x.qpos[1], x.qvel[1], F, F, V
    return {k: log[:, j] for j, k in enumerate("t th w amp psi vpsi fC fQ V".split())} | {"dt": dt}


def job(a):
    name, over, inputs, attrs, case, how = a
    d = drive.Drive({**BASE, **{k: v for k, v in over.items() if k != "slot"}}, **(dict(bush_mu=0.12) | inputs))
    for k, v in attrs.items(): setattr(d, k, getattr(d, k) * v)
    f = load(d, *CASES[case]); law = dict(law="speed", start_hz=70.0) if how == "hold" else dict(law="volts", volts=how)
    if "slot" in over:
        r = slot_run(d, f, over["slot"], None if how == "hold" else how)
    else:
        r = mj.run(d, f, ms=300, **law)
    s = mj.summary(d, r)
    # Slotted rocker: 8 mm wide with a round end, turned as far as it goes.
    s["fits"] = bool((5.5 + over["slot"]) * over["slot"] / 5.5 + 4 < BASE["motor_a_t"] / 2 - 0.2) if "slot" in over else fits(d); s["trans"] = [float(d.trans.min()), float(d.trans.max())]
    return s


def ideas():
    bigger = sized(1.6, 4.8)
    ball = dict(bush_mu=BALL)
    return {
        "first drive": ({}, {}, {}),
        "bigger crank and rocker, same swing": (bigger, {}, {}),
        "smaller swing, 42 degrees": (sized(1.2, 5.5, 42.0), {}, {}),
        "1.5 mm pins instead of 2 mm": (dict(link_pin_d=1.5), {}, {}),
        "ball bearings on the brush shaft": ({}, ball, {}),
        "ball bearing in the link, crank end": ({}, dict(crank_pin_mu=BALL), {}),
        "outer support for the crank pin": ({}, {}, dict(fr_motor=0.5)),
        "looser shaft seal, 0.5 N mm": ({}, dict(seal_torque=0.5), {}),
        "quicker winding, 7,500 rpm at 3 V": ({}, dict(motor_rpm=7500, motor_ohm=1.67 * (6223 / 7500) ** 2, motor_i0=0.08 * 7500 / 6223), {}),
        "2:1 gears and a 12,400 rpm motor": ({}, dict(motor_ohm=1.67 / 4, rotor_inertia=600, motor_i0=0.16), dict(kt=0.93, fr_motor=0.5)),
        "bearing in a slotted rocker, no link": (dict(slot=2.27), dict(crank_pin_mu=BALL), {}),
        "A: bigger crank and rocker + ball bearings on the shaft": (bigger, ball, {}),
        "B: A + 1.5 mm pins": ({**bigger, "link_pin_d": 1.5}, ball, {}),
        "C: A + ball bearing in the link": (bigger, dict(bush_mu=BALL, crank_pin_mu=BALL), {}),
        "D: slotted rocker + ball bearings on the shaft": (dict(slot=2.27), dict(crank_pin_mu=BALL, bush_mu=BALL), {}),
    }


if __name__ == "__main__":
    # 1. Which crank, link and rocker? Same swing, all sizes that fit.
    grid = [("grid", sized(r, L), {}, {}, "hard", "hold") for r in (1.2, 1.4, 1.6, 1.8, 2.0) for L in (4.4, 4.8, 5.2, 5.6, 6.0)]
    jobs, tags = list(grid), [("grid", g[1]) for g in grid]
    sets = {"middle": {}, "low friction": dict(pin_mu=.08, crank_pin_mu=.08, bush_mu=.08, motor_mu=.08, seal_torque=.5),
            "high friction": dict(pin_mu=.25, crank_pin_mu=.25, bush_mu=.2, motor_mu=.2, seal_torque=2)}
    for n, (o, i, a) in ideas().items():
        for s, base in sets.items():
            for case, how in (("hard", "hold"), ("hard", 3.2), ("hard", 2.9), ("normal", "hold")):
                if s != "middle" and (n not in ("first drive", "bearing in a slotted rocker, no link") and n[1] != ":"): continue
                jobs.append((n, o, base | i, a, case, how)); tags.append((n, s, case, how))
    with ProcessPoolExecutor(min(14, os.cpu_count() or 2)) as ex:
        res = list(ex.map(job, jobs, chunksize=2))
    G = [dict(sizes=t[1], **r) for t, r in zip(tags, res) if t[0] == "grid"]
    print("crank link rocker | volts amps pin-peak  link angle  fits")
    for g in sorted(G, key=lambda g: g["amps"]):
        z = g["sizes"]; print(z["crank_r"], z["link_l"], z["rocker_r"], "|", f'{g["volts"]:.2f} {g["amps"]:.2f} {g["pin_peak"]:.2f}  {g["trans"][0]:.0f}-{g["trans"][1]:.0f}  swing {g["swing"]:.1f}', g["fits"])
    out = {}
    for t, r in zip(tags, res):
        if t[0] != "grid": out.setdefault(t[0], {}).setdefault(t[1], {})[f"{t[2]} {t[3]}"] = r
    print("\nhard pressing: hold 70: V, A, pin peak | speed at 3.2 V, 2.9 V | normal: V, A, pin peak | swing")
    for n, by in out.items():
        for s, r in by.items():
            h, c = r["hard hold"], r["normal hold"]
            print(f'{n[:58]:58s} {s:13s} {h["volts"]:.2f} {h["amps"]:.2f} {h["pin_peak"]:.1f} | {min(70, r["hard 3.2"]["hz"]):.0f} {min(70, r["hard 2.9"]["hz"]):.0f} | {c["volts"]:.2f} {c["amps"]:.2f} {c["pin_peak"]:.1f} | {h["swing"]:.1f} fits {h["fits"]}')
    keep = ("volts", "amps", "hz", "swing", "pin_mean", "pin_peak", "fits", "stalled")
    slim = lambda r: {k: r[k] for k in keep if k in r}
    Path(__file__).with_name("improve.json").write_text(json.dumps(dict(grid=[dict(sizes=g["sizes"], trans=g["trans"], **slim(g)) for g in G],
        ideas={n: {s: {k: slim(v) for k, v in r.items()} for s, r in by.items()} for n, by in out.items()}), indent=1, default=float), "utf8")
