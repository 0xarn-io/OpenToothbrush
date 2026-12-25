"""Draw the charts in img/ from results.json."""
import json
from pathlib import Path
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = Path(__file__).parent; R = json.loads((HERE / "results.json").read_text("utf8"))
INK, SOFT, GRID, CRIT = "#191919", "#666666", "#e7e7e7", "#dc3c3d"
HUE = ["#257de0", "#f47230", "#00b894"]
plt.rcParams.update({"font.family": ["Segoe UI", "DejaVu Sans"], "font.size": 11, "text.color": INK, "axes.labelcolor": SOFT, "xtick.color": SOFT, "ytick.color": SOFT})


def get(*t): return [r for r in R["runs"] if r["tag"][: len(t)] == list(t)]


def style(ax, title, x):
    ax.set_title(title, loc="left", fontsize=12.5, color=INK, pad=10); ax.set_xlabel(x); ax.grid(color=GRID, lw=.8); ax.set_axisbelow(True); ax.tick_params(length=0)
    for s in ax.spines.values(): s.set_visible(False)


fig, (a, b) = plt.subplots(1, 2, figsize=(12.5, 5), dpi=160)
for mu, c, word in ((.1, HUE[0], "slippery, 0.1"), (.3, HUE[1], "normal, 0.3"), (.5, HUE[2], "draggy, 0.5")):
    rows = get("press", mu); x = [r["tag"][2] for r in rows]
    a.plot(x, [r["hz"] for r in rows], "-o", color=c, lw=2, ms=6, mec="white", mew=1, label=word); b.plot(x, [r["amps"] for r in rows], "-o", color=c, lw=2, ms=6, mec="white", mew=1)
    end = rows[-1]
    a.annotate(word, (x[-1], end["hz"]), xytext=(8, 0), textcoords="offset points", va="center"); b.annotate(word, (x[-1], end["amps"]), xytext=(8, 0), textcoords="offset points", va="center")
b.axhline(.9, color=CRIT, lw=1.5, ls="--"); b.text(0, .92, "firmware stop, 0.9 A", color=INK, fontsize=10)
b.axvline(2.4, color=SOFT, lw=1, ls=":"); b.text(2.45, .06, "2.4 N, where\nOral-B warns", color=SOFT, fontsize=10)
style(a, "Brush speed, swings a second", "Pressing force, N"); style(b, "Motor current, A", "Pressing force, N")
a.set_ylim(0, 80); b.set_ylim(0, 1.5)
for x in (a, b): x.set_xlim(-.2, 7.3); x.set_xticks(range(7))
a.legend(title="Bristle friction", loc="lower left", frameon=False)
fig.suptitle("Pressing harder, with the firmware's own voltage control (its current stop switched off here)", x=.01, ha="left", fontsize=14, weight="semibold"); fig.tight_layout()
fig.savefig(HERE / "img/pressing.png"); plt.close(fig)

fig, (a, b) = plt.subplots(1, 2, figsize=(12.5, 4.6), dpi=160)
for n, c in (("no brush", HUE[0]), ("normal", HUE[1]), ("hard", HUE[2])):
    rows = get("volts", n); x = [r["tag"][2] for r in rows]
    a.plot(x, [r["hz"] for r in rows], "-o", color=c, lw=2, ms=6, mec="white", mew=1, label=n); a.annotate(n, (x[-1], rows[-1]["hz"]), xytext=(8, 0), textcoords="offset points", va="center")
a.legend(frameon=False, loc="upper left"); a.set_xlim(1.1, 3.35); style(a, "Brush speed at a fixed voltage, swings a second", "Voltage to the motor and driver, V")
g = [("mild", HUE[0], "light rotor, soft parts"), ("middle", HUE[1], "middle guess"), ("worst", HUE[2], "heavy rotor, stiff parts")]
for n, c, word in g:
    rows = get("jam", n); b.plot([r["tag"][2] for r in rows], [r["peak"] for r in rows], "-o", color=c, lw=2, ms=6, mec="white", mew=1, label=word)
b.axhline(115, color=CRIT, lw=1.5, ls="--"); b.text(0, 118, "a printed link breaks near 115 N (drive-check.md)", fontsize=10)
b.set_ylim(0, 135); b.set_xticks(range(0, 361, 90)); b.legend(frameon=False, loc="lower left", ncols=3, fontsize=9.5, columnspacing=1); style(b, "Highest pin force when the brush is stopped dead, N", "Crank angle at the jam, degrees")
fig.tight_layout(); fig.savefig(HERE / "img/speed-and-jam.png")
