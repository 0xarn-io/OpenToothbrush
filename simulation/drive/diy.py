"""Can the slotted drive be printed and used? Simulated forces turned into rough stresses. Writes diy.json.

Hand formulas for beams, a pin in a hole and a roller on a flat. Printed layers lie flat in the plate.
"""
import json, math, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
import drive, mj
from knock import slot
from run import CASES, load

P = drive.load_params(); G, R = -P["ob_y"], P["slot_r"]; W = P["slot_brg_d"] + P["slot_gap"]
E = 2100.0  # N/mm2, PETG, assumed; it yields near 45


def job(a):
    kind, k, x = a
    d = drive.Drive(P, bush_mu=.12, crank_pin_mu=.01, rotor_inertia=200 if k == 300 else 150)
    if kind == "jam":
        r, _ = slot(d, load(d, *CASES["normal"]), .1, k, volts=2.65, ms=190, jam_at=150, jam_angle=math.radians(x))
        return float(r["fC"][r["t"] > 150].max())
    r, _ = slot(d, load(d, *CASES[x]), .1, k)
    return mj.summary(d, r, 5)["pin_peak"]


def stress(F, t, width, hole):
    """N/mm2 in: slot wall as a beam (ends half fixed), pin's hole in the crank, bearing rolling on the wall, D-hole on the shaft."""
    wall, span = (width - W) / 2, 2 * R + W
    reach = 0.3 + P["slot_brg_t"] / 2
    return dict(slot_wall=F * span / 6 / (t * wall**2 / 6),
                pin_hole=F / (2 * hole) + 6 * F * (reach + hole / 2) / (2 * hole**2),
                rolling=math.sqrt(F * E / (1 - .4**2) / (math.pi * P["slot_brg_d"] / 2 * P["slot_brg_t"])),
                shaft_glue=F * (G + R) / (math.pi * 3 * P["rocker_t"] * 1.5))


if __name__ == "__main__":
    todo = [("run", k, c) for k in (50, 100, 200) for c in ("normal", "hard")] + [("jam", k, a) for k in (50, 100, 300) for a in range(0, 360, 45)]
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex: res = dict(zip(todo, ex.map(job, todo)))
    F = {"normal": max(res["run", k, "normal"] for k in (50, 100, 200)), "hard": max(res["run", k, "hard"] for k in (50, 100, 200)),
         "jam, printed parts": max(res["jam", k, a] for k in (50, 100) for a in range(0, 360, 45)), "jam, stiff parts": max(res["jam", 300, a] for a in range(0, 360, 45))}
    print("peak forces, N", {k: round(v, 1) for k, v in F.items()}); print({str(k): round(v) for k, v in res.items()})
    out = dict(forces=F, stress={})
    for name, g in {"as drawn: 2.6 mm plate, 8 mm wide, pin 2 mm deep": (2.6, 8.0, 2.0), "stronger: 4 mm plate, 8.5 mm wide, pin 6 mm deep": (4.0, 8.5, 6.0)}.items():
        out["stress"][name] = {c: stress(f, *g) for c, f in F.items()}
        for c, v in out["stress"][name].items(): print(f"{name:52s} {c:20s}", " ".join(f"{k}={x:.0f}" for k, x in v.items()))
    Path(__file__).with_name("diy.json").write_text(json.dumps(out, indent=1), "utf8")
