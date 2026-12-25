"""The home-made drive as drawn for the bench rig now: printed crank and rocker, two bronze bushes. Writes home.json.

It differs from the slotted drive in simplify.py in three ways: the parts are light plastic, the plate is thicker, and the
hub is 8 mm long, so the slot sits further behind the bushes and presses harder on them.
"""
import json, math, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
import drive, mj
from knock import slot
from run import CASES, load

RIG = dict(rocker_t=8.0, crank_grip=6.9, crank_t=10.4)  # rigSizes in hardware/mechanical/build.mjs
PETG = 0.00127  # g/mm3


def home(**inputs):
    p = drive.load_params(**RIG); d = drive.Drive(p, **(dict(bush_mu=.12, crank_pin_mu=.01) | inputs)); i = d.i
    foot = p["z_rocker"] - p["slot_floor"] - p["slot_t"]; face = foot - .5
    plane = face + .3 + p["slot_brg_t"] / 2  # middle of the bearing
    rear, front = p["z_plug_a"] + p["bush_l"] / 2, p["ob_face"] - 3 - p["bush_l"] / 2
    d.lever = (rear - plane) / (front - rear); d.bush_rear, d.bush_front = 1 + d.lever, d.lever
    over = (plane - p["z_motor_a"]) / i["motor_span"]
    d.fr_bush = i["bush_mu"] * p["rod_a_d"] / 2 * (1 + 2 * d.lever); d.fr_motor = i["motor_mu"] * (1 + 2 * over)
    crank = math.pi * p["slot_od"]**2 / 4 * (face - p["z_crank"]) * PETG * p["slot_od"]**2 / 8
    d.Jc = i["rotor_inertia"] + crank + math.pi * 8 * i["steel_density"] * p["slot_r"]**2  # 2 x 8 mm dowel
    g, r, w = -p["ob_y"], p["slot_r"], p["slot_w"]; body = [(0, 0, w), (g + r, 0, w)], [((0, 0), (g + r, 0), w)]
    slotted = [(q, 0, p["slot_brg_d"] + p["slot_gap"]) for q in np.linspace(g - r, g + r, 60)]
    part = lambda holes, t: drive.flat_part(*body, holes, t, PETG, (0, 0))[1]
    hub = math.pi * (p["rocker_hub"] / 2)**4 / 2 * p["rocker_t"] * PETG
    d.slot_J = part(slotted, p["slot_t"]) + part([], p["slot_floor"]) + hub + d.J_parts["shaft"] + d.J_parts["head"]
    return d


def job(a):
    kind, case, x, k = a; d = home(rotor_inertia=200 if k == 300 else 150); f = load(d, *CASES[case])
    if kind == "jam":
        r, _ = slot(d, f, .1, k, volts=2.65, ms=190, jam_at=150, jam_angle=x); return dict(peak=float(r["fC"][r["t"] > 150].max()))
    r, _ = slot(d, f, 0 if kind == "volts" else x, k, volts=x if kind == "volts" else None); s = mj.summary(d, r, 5)
    sel = r["th"] > r["th"][-1] - 10 * math.pi; w, v, F = (r[q][sel] for q in ("w", "vpsi", "fC"))
    # Energy check: what the motor gives against what brush, bearings and slot take, per radian of crank.
    psi, th = r["psi"][sel], r["th"][sel]; C = d.p["slot_r"] * np.array([np.cos(th), np.sin(th)])
    vs = d.p["slot_r"] * w * (np.sin(th) * np.sin(psi) + np.cos(th) * np.cos(psi))
    out = (f * abs(v) + F * (.02 * abs(vs) + d.fr_crank * 0 + d.i["crank_pin_mu"] * abs(w - v) + d.fr_motor * w + d.fr_bush * abs(v)) + d.drag * w).mean() / w.mean()
    given = d.kt * (r["amp"][sel] * w).mean() / w.mean()
    return dict(hz=s["hz"], amps=s["amps"], volts=s["volts"], peak=s["pin_peak"], swing=s["swing"], given=given, taken=float(out))


if __name__ == "__main__":
    d = home(); print(f"rear bush carries {d.bush_rear:.2f} x the pin load, front {d.bush_front:.2f}; inertia crank side {d.Jc:.0f}, brush side {d.slot_J:.1f} g mm2")
    todo = [("speed", c, 0, 200) for c in CASES] + [("volts", c, v, 200) for c in ("normal", "hard") for v in (3.2, 2.9, 2.8)] \
        + [("speed", c, .1, k) for c in ("normal", "hard") for k in (50, 100, 200)] + [("speed", c, .2, 200) for c in ("normal", "hard")] \
        + [("jam", "normal", a, k) for k in (50, 100, 300) for a in np.linspace(0, 2 * math.pi, 8, endpoint=False)]
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex: res = list(ex.map(job, todo))
    for t, v in zip(todo, res): print(t[0], t[1], round(float(t[2]), 2), t[3], {k: round(x, 3) for k, x in v.items()})
    Path(__file__).with_name("home.json").write_text(json.dumps([dict(kind=t[0], case=t[1], x=float(t[2]), stiffness=t[3], **v) for t, v in zip(todo, res)], indent=1), "utf8")
