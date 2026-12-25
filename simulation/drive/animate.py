"""Slow-motion film of the MuJoCo model, with the forces and current it computes. Writes img/drive.mp4 and .gif."""
from pathlib import Path
import matplotlib; matplotlib.use("Agg")
import imageio.v2 as imageio
import matplotlib.pyplot as plt
import mujoco
import numpy as np
import drive, mj

HERE = Path(__file__).parent; (HERE / "img").mkdir(exist_ok=True)
INK, SOFT, GRID, BLUE = "#191919", "#666666", "#e7e7e7", "#257de0"
d = drive.Drive(); N = 120; START = 400.0
load = 1.5 * d.i["brush_mu"] * d.i["brush_radius"] + d.i["seal_torque"]
shots, rows, st = [], [], {}


def grab(m, x, t, s):
    if t < START: return
    if "r" not in st:
        st["r"] = mujoco.Renderer(m, 800, 800); cam = st["cam"] = mujoco.MjvCamera()
        cam.lookat[:] = 0.5, -3, d.p["z_link"] + 2; cam.distance = 36; cam.azimuth = 200; cam.elevation = -28
        st["next"] = 2 * np.pi * np.ceil(s["th"] / (2 * np.pi))
    rows.append((s["th"], s["psi"], s["vpsi"], s["fC"], s["amp"], t))
    if s["th"] >= st["next"] and len(shots) < N:
        st["r"].update_scene(x, st["cam"]); shots.append((st["r"].render().copy(), s["th"])); st["next"] += 2 * np.pi / N


mj.run(d, load, law="firmware", ms=START + 40, frames=grab)
a = np.array(rows); t0 = shots[0][1]; sel = (a[:, 0] >= t0) & (a[:, 0] <= t0 + 2 * np.pi); a = a[sel]
hz = 1000 / (a[-1, 5] - a[0, 5]); deg = np.degrees(a[:, 0] - t0)
panels = [("Brush shaft angle, degrees", np.degrees(a[:, 1] - d.mid)), ("Brush shaft speed, rad/s", a[:, 2] * 1000),
          ("Force on the crank pin, N", a[:, 3]), ("Motor current, A", a[:, 4])]
plt.rcParams.update({"font.family": "Segoe UI", "font.size": 11, "text.color": INK, "axes.labelcolor": SOFT, "xtick.color": SOFT, "ytick.color": SOFT, "axes.edgecolor": GRID})
fig = plt.figure(figsize=(12.8, 7.2), dpi=100, facecolor="white")
ax = fig.add_axes([0.02, 0.09, 0.52, 0.80]); ax.axis("off"); im = ax.imshow(shots[0][0])
fig.text(0.02, 0.94, "Motor, crank, link and rocker, simulated in MuJoCo", fontsize=16, weight="semibold")
fig.text(0.02, 0.905, f"Normal brushing, 1.5 N, {hz:.0f} turns a second, shown about {hz*N/30:.0f} times slower. Friction and load are assumed.", color=SOFT)
for x, y, c, s in [(0.02, 0.045, "#cc4038", "crank on the motor shaft"), (0.21, 0.045, "#d9a640", "link"), (0.265, 0.045, "#3373bf", "rocker on the brush shaft"), (0.445, 0.045, "#f28c33", "pointer")]:
    fig.text(x, y, "■", color=c, fontsize=13); fig.text(x + 0.016, y + 0.001, s, color=SOFT)
cur = []
for n, (title, v) in enumerate(panels):
    b = fig.add_axes([0.60, 0.745 - n * 0.222, 0.375, 0.145]); b.plot(deg, v, color=BLUE, lw=2)
    b.set_title(title, loc="left", fontsize=11.5, color=INK); b.set_xlim(0, 360); b.set_xticks(range(0, 361, 90)); b.grid(color=GRID, lw=.8); b.set_axisbelow(True)
    lo, hi = min(0, v.min()), v.max(); b.set_ylim(lo - .08 * (hi - lo), hi + .12 * (hi - lo))
    for s in ("top", "right", "left", "bottom"): b.spines[s].set_visible(False)
    b.tick_params(length=0)
    if n < 3: b.set_xticklabels([])
    else: b.set_xlabel("Crank angle, degrees")
    cur.append((b.axvline(0, color=SOFT, lw=1), b.plot([0], [v[0]], "o", ms=8, color=BLUE, mec="white", mew=2)[0], v))
out = []
for img, th in shots:
    im.set_data(img); q = np.degrees(th - t0)
    for line, dot, v in cur:
        line.set_xdata([q, q]); dot.set_data([q], [np.interp(q, deg, v)])
    fig.canvas.draw(); out.append(np.asarray(fig.canvas.buffer_rgba())[..., :3].copy())
imageio.mimsave(HERE / "img/drive.mp4", out * 4, fps=30, quality=8, macro_block_size=16)
from PIL import Image
small = [Image.fromarray(f).resize((960, 540), Image.LANCZOS).quantize(96, dither=Image.Dither.NONE) for f in out[::2]]
small[0].save(HERE / "img/drive.gif", save_all=True, append_images=small[1:], duration=67, loop=0, optimize=True)
