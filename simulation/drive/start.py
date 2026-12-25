"""Does the firmware's soft start get the drive going from every crank position? Writes start.json.

The slot's return stroke is quick, so there the motor needs more torque than anywhere in the link drive. The firmware ramps up
in 600 ms, and gives up above 1.2 A for 10 ms or above 0.9 A (averaged) for 300 ms.
"""
import json, math, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np
import drive, mj
from home import home
from knock import slot
from run import load

LOADS = {"150 g, normal": (1.5, .3), "200 g": (2.0, .4), "250 g, slippery": (2.5, .3), "250 g, draggy": (2.5, .5)}
N, RAMP, MS = 12, 600, 1000


def job(a):
    kind, name, cell, n = a; th0 = 2 * math.pi * n / N
    if kind == "slot": d = home(); r, _ = slot(d, load(d, *LOADS[name]), .1, 100, hz=1e-3, ms=MS, dt=.004, th0=th0, ramp=RAMP, cell=cell)
    else: d = drive.Drive(drive.load_params()); r = mj.run(d, load(d, *LOADS[name]), law="firmware", start_hz=0, start_angle=th0, ms=MS, dt=.004, ramp=RAMP, cell=cell)
    step = round(1 / r["dt"]); amp = r["amp"][::step]; avg = h = h2 = s = 0; trip = loose = None; longest = 0
    for t, x in enumerate(amp):
        avg += (x - avg) / 16; h = h + 1 if x > 1.2 else 0; s = s + 1 if avg > .9 else 0; longest = max(longest, h)
        h2 = h2 + 1 if x > 1.5 else 0
        if loose is None and (h2 >= 10 or s >= 300): loose = t  # 1.5 A allowed at once, 0.9 A for 300 ms kept
        if trip is None and (h >= 10 or s >= 300): trip = t
    turned = r["th"][-1] - r["th"][0] > 4 * math.pi
    return dict(turned=bool(turned), started=bool(turned and trip is None), started_1_5=bool(turned and loose is None), peak=float(amp.max()), over_ms=longest)


if __name__ == "__main__":
    todo = [(k, l, c, n) for k in ("slot", "link") for l, c in [(l, 3.2) for l in LOADS] + [("250 g, draggy", 2.9)] for n in range(N)]
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex: res = list(ex.map(job, todo, chunksize=4))
    out = []
    for q in range(0, len(todo), N):
        k, l, c, _ = todo[q]; g = res[q:q + N]
        out.append(dict(drive=k, load=l, cell=c, positions=N, starts=sum(v["started"] for v in g), starts_if_1_5_amps_allowed=sum(v["started_1_5"] for v in g), peak_amps=max(v["peak"] for v in g), longest_over_limit_ms=max(v["over_ms"] for v in g)))
        print(out[-1])
    Path(__file__).with_name("start.json").write_text(json.dumps(out, indent=1), "utf8")
