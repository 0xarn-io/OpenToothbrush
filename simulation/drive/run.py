"""Run every case and write results.json. Takes under a minute on a desktop PC.

    python run.py            sizes from hardware/mechanical/params.json, or the saved copy
    python run.py some.json  sizes from another file
"""
import json, os, shutil, sys
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
import drive, mj

HERE = Path(__file__).parent
CASES = {"no brush": (0, 0), "light": (1.0, "brush_mu_light"), "normal": (1.5, "brush_mu"), "hard": (2.5, "brush_mu_hard")}


def load(d, force, mu):
    mu = d.i[mu] if isinstance(mu, str) else mu
    return force * mu * d.i["brush_radius"] + d.i["seal_torque"]


def both(k, v):
    """One friction figure for both pins, or for the shaft and motor bearings together."""
    return {"pins": dict(pin_mu=v, crank_pin_mu=v), "bearings": dict(bush_mu=v, motor_mu=v)}.get(k, {k: v})


def job(a):
    path, inputs, force, mu, kw = a
    d = drive.Drive(drive.load_params(path), **inputs)
    kw = dict(law="firmware", ms=450) | kw
    r = mj.run(d, load(d, force, mu), **kw)
    if "jam_at" in kw:
        after = r["t"] > r["jammed"]
        return dict(peak=float(max(r["fC"][after].max(), r["fQ"][after].max())), held=float(r["fC"][-2000:].mean()), amps=float(r["amp"][-1]))
    if kw.get("start_hz") == 0:
        return dict(started=bool(r["th"][-1] - r["th"][0] > 4 * np.pi))
    return mj.summary(d, r)


if __name__ == "__main__":
    path = sys.argv[1] if len(sys.argv) > 1 else (str(drive.PARAMS) if drive.PARAMS.exists() else str(drive.SNAPSHOT))
    if Path(path).resolve() != drive.SNAPSHOT.resolve():
        shutil.copyfile(path, drive.SNAPSHOT)
    d = drive.Drive(drive.load_params(path)); jobs, tags = [], []

    def add(tag, force=1.5, mu="brush_mu", inputs=None, **kw):
        tags.append(tag); jobs.append((path, inputs or {}, force, mu, kw))

    for n, (f, mu) in CASES.items():
        for cell in (3.2, 2.9, 2.8):
            add(["case", n, cell], f, mu, cell=cell)
            add(["loose", n, cell], f, mu, cell=cell, pins="loose")
    forces = [0, .5, 1, 1.5, 2, 2.5, 3, 3.5, 4, 5, 6]
    for mu in (.1, .3, .5):
        for f in forces:
            add(["press", mu, f], f, mu)
    for v in (1.2, 1.5, 1.8, 2.1, 2.4, 2.7, 3.0):
        for n in ("no brush", "normal", "hard"):
            add(["volts", n, v], *CASES[n], law="volts", volts=v)
    for play in (0, .05, .1, .2, .3, .4):
        add(["play", play], pins="loose", play=play)
    for a in range(0, 360, 30):
        add(["jam", "middle", a], pins="loose", jam_at=250, jam_angle=np.radians(a), ms=300)
        add(["jam", "worst", a], pins="loose", jam_at=250, jam_angle=np.radians(a), ms=300, contact_k=300, inputs={"rotor_inertia": 200})
        add(["jam", "mild", a], pins="loose", jam_at=250, jam_angle=np.radians(a), ms=300, contact_k=100, inputs={"rotor_inertia": 100})
        for n in ("normal", "hard"):
            add(["start", n, a], *CASES[n], law="volts", volts=2.1, start_hz=0, start_angle=np.radians(a) + 1e-9, ms=300)
    sens = {"seal_torque": (.3, 2), "pins": (.05, .3), "bearings": (.05, .2), "motor_ohm": (1.3, 2.0), "motor_i0": (.05, .15),
            "rotor_inertia": (100, 200), "head_inertia": (4, 30), "boot_modulus": (.1, 1.5), "driver_ohm": (.25, .6)}
    for k, vs in sens.items():
        for v in vs:
            for n in ("normal", "hard"):
                add(["sens", k, v, n], *CASES[n], inputs=both(k, v))
    # Changes worth trying.
    q = 6223 / 7500
    tries = {"as designed": {}, "firmware before 5978270": dict(fw_volts=2.1, fw_comp_ohm=1.4, fw_boost_max=.8), "a quicker winding, 7,500 rpm at 3 V": dict(motor_rpm=7500, motor_ohm=1.67 * q * q, motor_i0=.08 / q, fw_volts=2.06 * q, fw_comp_ohm=1.6 * q * q),
             "less friction in pins and bearings (0.08)": both("pins", .08) | both("bearings", .08), "seal friction 0.3 N mm": dict(seal_torque=.3),
             "only the frictions of drive-check.md": both("pins", .3) | both("bearings", 0) | dict(seal_torque=0)}
    for k, v in tries.items():
        for n in ("normal", "hard"):
            add(["try", k, n], *CASES[n], inputs=v)
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex:
        res = list(ex.map(job, jobs, chunksize=4))
    # Cross-check with the exact solver, and the voltage that holds 70 Hz.
    ls = [load(d, *CASES[n]) for n in CASES]
    exact = d.steady(d.run(ls, law="firmware", dt=.02, ms=450))
    hold = d.steady(d.run(ls, law="speed", dt=.02, ms=450, cell=9))
    d2 = drive.Drive(drive.load_params(path), **tries["only the frictions of drive-check.md"])
    paper = d2.steady(d2.run([load(d2, *CASES[n]) for n in CASES], law="speed", dt=.02, ms=450, cell=9))
    lin = dict(swing=float(np.degrees(d.swing)), trans=[float(d.trans.min()), float(d.trans.max())], ratio=[float(d.ratio.min()), float(d.ratio.max())],
               kt=d.kt, boot=d.boot, J=dict(rotor_and_crank=float(d.Jc), output=float(d.Jr), **{k: float(v) for k, v in d.J_parts.items()}),
               motor_front=d.motor_front, overhang=d.overhang, bush_rear=d.bush_rear, stall_torque=float(3 / d.Rw * d.kt - d.drag))
    out = dict(linkage=lin, exact=dict(zip(CASES, exact)), hold70=dict(zip(CASES, hold)), hold70_paper=dict(zip(CASES, paper)), runs=[dict(tag=t, **r) for t, r in zip(tags, res)])
    (HERE / "results.json").write_text(json.dumps(out, indent=1, default=float).replace("\n   ", " ").replace("\n  }", " }"), "utf8")
    get = lambda *t: [(r["tag"], r) for r in out["runs"] if r["tag"][: len(t)] == list(t)]
    print(json.dumps(lin, default=float))
    fmt = lambda r: " ".join(f"{k}={r[k]:.2f}" for k in ("hz", "amps", "volts", "swing", "pin_mean", "pin_peak") if k in r)
    for n in CASES:
        print("exact ", n, fmt(out["exact"][n])); print("hold70", n, fmt(out["hold70"][n])); print("hold70, only drive-check.md frictions", n, fmt(out["hold70_paper"][n]))
    for g in ("case", "loose", "press", "volts", "play", "sens", "try"):
        for t, r in get(g):
            print(*t, fmt(r))
    for g in ("mild", "middle", "worst"):
        print("jam", g, "peak N by crank angle", [round(r["peak"]) for _, r in get("jam", g)], "held", [round(r["held"]) for _, r in get("jam", g)])
    for n in ("normal", "hard"):
        print("starts from rest,", n, [r["started"] for _, r in get("start", n)])
