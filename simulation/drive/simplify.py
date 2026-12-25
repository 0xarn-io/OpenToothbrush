"""How few parts will do? Compares the present drive with simpler ones. Writes simplify.json."""
import json, os
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import drive, mj
from knock import slot
from run import CASES, load

BRONZE = 0.12
# name: slotted?, friction of a bare pin in the slot (None = ball bearing), friction of the shaft's bearings
IDEAS = {"link, 4 ball bearings (CAD)": (False, None, .01), "link, 2 bronze bushes": (False, None, BRONZE),
         "slot + pin bearing, 4 ball bearings": (True, None, .01), "slot + pin bearing, 2 bronze bushes": (True, None, BRONZE),
         "slot + bare pin, 2 bronze bushes": (True, .15, BRONZE), "slot + bare dry pin (0.3), 2 bronze bushes": (True, .3, BRONZE)}


def job(a):
    name, case, volts, gap = a; slotted, plain, bush = IDEAS[name]
    d = drive.Drive(drive.load_params(), bush_mu=bush, **(dict(crank_pin_mu=.01) if slotted else {})); f = load(d, *CASES[case])
    if slotted: r, _ = slot(d, f, gap, 200, volts=volts, plain=plain)
    elif gap: r = mj.run(d, f, law="speed", start_hz=70.0, pins="loose", play=gap, ms=400)
    else: r = mj.run(d, f, law="volts" if volts else "speed", volts=volts, start_hz=70.0, ms=400)
    return mj.summary(d, r, 5)


if __name__ == "__main__":
    todo = [(n, *t) for n in IDEAS for t in (("normal", None, 0), ("hard", None, 0), ("hard", 3.2, 0), ("hard", 2.9, 0), ("normal", None, .1))]
    with ProcessPoolExecutor(min(12, os.cpu_count() or 2)) as ex: res = dict(zip(todo, ex.map(job, todo)))
    out = {}
    for n in IDEAS:
        g = lambda *t: res[(n, *t)]
        out[n] = o = dict(normal_amps=g("normal", None, 0)["amps"], hard_amps=g("hard", None, 0)["amps"], hard_volts=g("hard", None, 0)["volts"],
                          hz_full=min(70, g("hard", 3.2, 0)["hz"]), hz_low=min(70, g("hard", 2.9, 0)["hz"]), knock=g("normal", None, .1)["pin_peak"], swing=g("normal", None, 0)["swing"])
        print(f"{n:44s}", " ".join(f"{k}={v:.2f}" for k, v in o.items()))
    Path(__file__).with_name("simplify.json").write_text(json.dumps(out, indent=1), "utf8")
