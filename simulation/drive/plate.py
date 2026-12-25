"""Jam stress in the printed slotted plate, by a small 3D finite element model (numpy only). Writes plate.json.

Cube elements. x across the plate, y along the slot, z from the open face up. The hub's end is held still and the bearing pushes one wall.
"""
import itertools, json, os, sys
os.environ.setdefault("OMP_NUM_THREADS", "1")
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import numpy as np

E, NU, F = 2100.0, .4, 54.0  # PETG, assumed; N on the crank pin in a jam (diy.py, printed parts)
G, R, SLOT = 5.5, 2.27, 5.1  # shaft to motor axis, crank throw, slot width

LAM, MU = E * NU / (1 + NU) / (1 - 2 * NU), E / 2 / (1 + NU)
D = np.zeros((6, 6)); D[:3, :3] = LAM; D[range(3), range(3)] += 2 * MU; D[range(3, 6), range(3, 6)] = MU
COR = np.array(list(itertools.product((0, 1), repeat=3)))


def bmat(p, h):
    s = 2 * COR - 1; t = 1 + s * p; g = np.stack([s[:, 0] * t[:, 1] * t[:, 2], s[:, 1] * t[:, 0] * t[:, 2], s[:, 2] * t[:, 0] * t[:, 1]], 1) / 8 * 2 / h
    B = np.zeros((6, 24))
    for i, (x, y, z) in enumerate(g): B[:, 3 * i:3 * i + 3] = [[x, 0, 0], [0, y, 0], [0, 0, z], [y, x, 0], [0, z, y], [z, 0, x]]
    return B


def solve(width, slot_t, floor, yc, n, beam=False):
    """beam: a plain cantilever with a known answer, to test the code."""
    h = width / n; T = slot_t + floor; nz = max(2, round(T / h)); r = width / 2; L = 12.0 if beam else G + R + 2 * r
    ny = round(L / h); y0 = 0 if beam else -r
    i, j, k = np.meshgrid(np.arange(n), np.arange(ny), np.arange(nz), indexing="ij")
    x, y, z = (i + .5) * h - r, (j + .5) * h + y0, (k + .5) * h
    if beam: solid = np.ones_like(x, bool)
    else:
        st = lambda a, b, q: np.hypot(x, y - np.clip(y, a, b)) < q
        solid = st(0, G + R, r) & ~(st(G - R, G + R, SLOT / 2) & (z < slot_t))
    e = np.stack([a[solid] for a in (i, j, k)], 1); S = (n + 1, ny + 1, nz + 1)
    nod = np.stack([np.ravel_multi_index((e + c).T, S) for c in COR], 1); used, nod = np.unique(nod, return_inverse=True); nod = nod.reshape(-1, 8)
    P = np.stack(np.unravel_index(used, S), 1) * h + [-r, y0, 0]
    a = 1 / np.sqrt(3); Ke = sum(bmat(np.array(p), h).T @ D @ bmat(np.array(p), h) for p in itertools.product((-a, a), repeat=3)) * h**3 / 8
    dof = (3 * nod[:, :, None] + np.arange(3)).reshape(-1, 24); N = 3 * len(P)
    if beam: held = P[:, 1] < 1e-9; w = (P[:, 1] > L - 1e-6) * 1.0
    else:
        held = (np.hypot(P[:, 0], P[:, 1]) < 3.2) & (P[:, 2] > nz * h - 1e-6)
        wall = np.abs(P[:, 0] - P[np.abs(P[:, 0] - SLOT / 2).argmin(), 0]) < 1e-6
        w = (wall & (np.abs(P[:, 1] - yc) < .75 * h) & (P[:, 2] < 2.3 + h / 2)) * 1.0
    f = np.zeros(N); f[0::3] = F * w / w.sum(); free = np.repeat(~held, 3)
    A = lambda u: np.bincount(dof.ravel(), (u[dof] @ Ke).ravel(), N) * free
    di = np.bincount(dof.ravel(), np.tile(np.diag(Ke), len(dof)), N)
    u = np.zeros(N); q = f * free; s = q / di; p = s.copy(); rz = q @ s; q0 = np.linalg.norm(q)
    for it in range(6000):
        Ap = A(p); al = rz / (p @ Ap); u += al * p; q -= al * Ap
        if np.linalg.norm(q) < 1e-6 * q0: break
        s = q / di; new = q @ s; p = s + new / rz * p; rz = new
    else: raise RuntimeError("did not converge")
    sig = u[dof] @ (D @ bmat(np.zeros(3), h)).T; C = P[nod].mean(1)
    if beam: return u[0::3][w > 0].mean(), F * L**3 / (3 * E * (T * width**3 / 12)) * (1 + 3 * E * width**2 * 1.2 / (12 * MU * L**2))
    away = np.hypot(C[:, 0] - SLOT / 2, C[:, 1] - yc) > .6  # the bearing's own contact spot is a separate figure
    xx, yy, zz, xy, yz, zx = sig.T; vm = np.sqrt(((xx - yy)**2 + (yy - zz)**2 + (zz - xx)**2) / 2 + 3 * (xy**2 + yz**2 + zx**2))
    b = np.where(away, vm, 0).argmax()
    return dict(peak=float(vm[b]), at=[round(float(v), 1) for v in C[b]], split=float(zz[away].max()), p999=float(np.quantile(vm[away], .999)), moves=float(np.abs(u[0::3][w > 0]).mean()))


if __name__ == "__main__":
    if "--test" in sys.argv: print("cantilever, model and formula:", *(np.round(solve(4.0, 4.0, 0, 0, n, beam=True), 3) for n in (6, 12, 20))); sys.exit()
    shapes = {"open slot, 2.6 mm plate": (8.0, 2.6, 0), "open slot, 4 mm plate": (8.5, 4.0, 0), "closed slot, 2.6 + 1.4 mm": (8.5, 2.6, 1.4)}
    todo = [(s, yc, n) for s in shapes for yc in (G - R, G, G + R) for n in (30, 40)]
    with ProcessPoolExecutor(min(6, os.cpu_count() or 2)) as ex: res = list(ex.map(solve, *zip(*[(*shapes[s], yc, n) for s, yc, n in todo])))
    out = {f"{s}, bearing at {yc:.2f}, {n} cells": v for (s, yc, n), v in zip(todo, res)}
    for k, v in out.items(): print(k, {a: np.round(b, 2).tolist() for a, b in v.items()})
    Path(__file__).with_name("plate.json").write_text(json.dumps(out, indent=1), "utf8")
