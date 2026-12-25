"""Moving drawing of three drives, to scale and seen along the tube. Motion only. Writes img/compare.gif."""
import math
from pathlib import Path
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Circle, FancyBboxPatch
from PIL import Image
import drive
from improve import BASE, sized

INK, SOFT, LINE = "#191919", "#666666", "#c2c2c2"; RED, GOLD, BLUE, STEEL = "#cc4038", "#d9a640", "#3373bf", "#c9ccd1"
plt.rcParams.update({"font.family": ["Segoe UI", "DejaVu Sans"], "font.size": 11, "text.color": INK})
now, big = drive.Drive(BASE), drive.Drive({**BASE, **sized(1.6, 4.8)}); r2 = 2.27


def capsule(ax, a, b, w, color, z, alpha=1):
    a, b = np.array(a), np.array(b); n = math.hypot(*(b - a)); t = math.degrees(math.atan2(*(b - a)[::-1]))
    p = FancyBboxPatch((0, 0), n, 0, boxstyle=f"round,pad={w/2}", fc=color, ec="white", lw=1, alpha=alpha, zorder=z)
    p.set_transform(matplotlib.transforms.Affine2D().rotate_deg(t).translate(*a) + ax.transData); ax.add_patch(p)


def dot(ax, c, d, color, z, ec="white"): ax.add_patch(Circle(c, d / 2, fc=color, ec=ec, lw=1, zorder=z))


frames = []
for f in range(48):
    th = 2 * math.pi * f / 48
    fig, axs = plt.subplots(1, 3, figsize=(12, 5), dpi=80)
    for ax, title, sub in zip(axs, ("First drive", "Now: bigger crank and rocker", "Slotted rocker, no link"),
                              ("crank 1.2 mm, rocker 3.0 mm", f"crank 1.6 mm, rocker {big.R:.1f} mm", "crank 2.27 mm, small ball bearing on its pin")):
        ax.set_xlim(-11, 11); ax.set_ylim(-11, 11); ax.set_aspect("equal"); ax.axis("off")
        ax.set_title(f"{title}\n", fontsize=13); ax.text(0, 11.4, sub, ha="center", color=SOFT)
        ax.add_patch(Circle((0, 0), 10.5, fc="white", ec=LINE, lw=2)); S = np.array([0, -5.5])
    for ax, d in zip(axs, (now, big)):
        k = d.kin(np.float64(th)); C = k["C"]; P = S + d.R * k["nR"]
        dot(ax, (0, 0), 8, RED, 1); dot(ax, (0, 0), 2, STEEL, 2); capsule(ax, C, P, 4.4, GOLD, 3); capsule(ax, S, P, 4.6, BLUE, 4); dot(ax, S, 3, STEEL, 5); dot(ax, P, 2, STEEL, 5); dot(ax, C, 2, STEEL, 5)
    ax = axs[2]; C = r2 * np.array([math.cos(th), math.sin(th)]); u = (C - S) / np.hypot(*(C - S))
    dot(ax, (0, 0), 8.6, RED, 1); dot(ax, (0, 0), 2, STEEL, 2); capsule(ax, S, S + u * (5.5 + r2), 8, BLUE, 3); capsule(ax, S + u * (5.5 - r2), S + u * (5.5 + r2), 5, "white", 4); dot(ax, C, 5, STEEL, 5); dot(ax, C, 2, "#8a8f98", 6); ax.add_patch(Circle(S, 1.5, fc="none", ec=INK, lw=1.3, ls="--", zorder=7))
    fig.text(.5, .03, "Seen along the tube (grey circle, 21 mm). Red turns with the motor, blue rocks the brush shaft. Dashed: the shaft ends in front of the slot.", ha="center", color=SOFT)
    fig.subplots_adjust(left=.01, right=.99, top=.86, bottom=.08, wspace=.02)
    fig.canvas.draw(); frames.append(Image.fromarray(np.asarray(fig.canvas.buffer_rgba())[..., :3].copy()).quantize(64, dither=Image.Dither.NONE)); plt.close(fig)
out = Path(__file__).parent / "img"
frames[0].save(out / "compare.gif", save_all=True, append_images=frames[1:], duration=60, loop=0, optimize=True)
