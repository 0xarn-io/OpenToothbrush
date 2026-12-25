"""The crank drive of cartridge A: sizes, inputs, and an exact rigid-body solution.

One degree of freedom (the crank angle), solved from Newton's laws with no simulator.
Units everywhere: mm, g, ms, N, N mm, V, A. (1 g mm/ms2 = 1 N, 1 rad/ms = 1000 rad/s.)
"""
import json, math, re
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[2]
PARAMS = ROOT / "hardware/mechanical/params.json"
SNAPSHOT = Path(__file__).parent / "params-used.json"  # copy the saved results were made with


def load_params(path=None, **override):
    path = path or (PARAMS if PARAMS.exists() else SNAPSHOT)
    raw = {k: v[0] for k, v in json.loads(Path(path).read_text("utf8")).items()}
    raw.update({k: str(v) for k, v in override.items()})
    done, env = {}, {"sqrt": math.sqrt, "cos": lambda a: math.cos(math.radians(a)), "sin": lambda a: math.sin(math.radians(a))}

    def get(name):
        if name not in done:
            text = re.sub(r"\b(mm|deg)\b", "", raw[name])
            names = set(re.findall(r"[a-z_]\w*", text)) - env.keys()
            done[name] = float(eval(text, {"__builtins__": {}}, env | {n: get(n) for n in names}))
        return done[name]

    for k in raw:
        get(k)
    return done


def load_inputs(**override):
    d = {k: v[0] for k, v in json.loads((Path(__file__).parent / "inputs.json").read_text("utf8")).items() if k[0] != "_"}
    unknown = override.keys() - d.keys()
    if unknown:
        raise KeyError(unknown)
    return d | override


def flat_part(discs, bars, holes, thick, density, about, step=0.02):
    """Mass and inertia of a flat part made of discs, straight bars and holes."""
    pts = np.array([[x, y] for x, y, _ in discs])
    reach = max(d for *_, d in discs)
    gx = np.arange(pts[:, 0].min() - reach, pts[:, 0].max() + reach, step)
    gy = np.arange(pts[:, 1].min() - reach, pts[:, 1].max() + reach, step)
    X, Y = np.meshgrid(gx, gy)
    solid = np.zeros(X.shape, bool)
    for x, y, d in discs:
        solid |= np.hypot(X - x, Y - y) < d / 2
    for (x0, y0), (x1, y1), w in bars:
        n = math.hypot(x1 - x0, y1 - y0); ux, uy = (x1 - x0) / n, (y1 - y0) / n
        s = (X - x0) * ux + (Y - y0) * uy; t = (Y - y0) * ux - (X - x0) * uy
        solid |= (s > 0) & (s < n) & (abs(t) < w / 2)
    for x, y, d in holes:
        solid &= np.hypot(X - x, Y - y) >= d / 2
    dm = step * step * thick * density
    return solid.sum() * dm, ((X - about[0]) ** 2 + (Y - about[1]) ** 2)[solid].sum() * dm


class Drive:
    """Everything the two models share: geometry, masses, motor and friction."""

    def __init__(self, params=None, **inputs):
        p = self.p = params or load_params()
        i = self.i = load_inputs(**inputs)
        self.r, self.R, self.L, self.Y = p["crank_r"], p["rocker_r"], p["link_l"], p["ob_y"]
        rs, rb, ps = i["steel_density"], i["rocker_density"], p["link_pin_d"]
        # Motor. All FF-180 windings are taken to have the same quality kt^2/R as the reference one.
        w0 = i["motor_rpm"] * 2 * math.pi / 60e3
        self.Rw = i["motor_ohm"]
        self.kt = (i["motor_volts"] - i["motor_i0"] * self.Rw) / w0  # N mm/A, also V per rad/ms
        self.Rt = self.Rw + i["driver_ohm"]
        self.drag = self.kt * i["motor_i0"]
        # Crank with its pin, plus rotor.
        pin_m = math.pi * ps**2 / 4 * (p["link_t"] + 0.3) * rs
        disc_m = math.pi * p["crank_od"] ** 2 / 4 * (p["crank_t"] + p.get("crank_hub", 0)) * rs
        self.Jc = i["rotor_inertia"] + disc_m * p["crank_od"] ** 2 / 8 + pin_m * self.r**2
        # Link.
        h = ps + i["pin_play"]; L = self.L; w = 4.4
        self.ml, self.Jl = flat_part([(-L / 2, 0, w), (L / 2, 0, w)], [((-L / 2, 0), (L / 2, 0), w)],
                                     [(-L / 2, 0, h), (L / 2, 0, h)], p["link_t"], i["link_density"], (0, 0))
        # Rocker with its pin, shaft and head, about the shaft.
        R = self.R
        self.m_rock, Jro = flat_part([(0, 0, p["rocker_hub"]), (R, 0, 4.6)], [((0, 0), (R, 0), 4.6)],
                         [(0, 0, p["rod_a_d"]), (R, 0, ps)], p["rocker_t"], rb, (0, 0))
        rpin = math.pi * ps**2 / 4 * (p["rocker_t"] + p["link_t"] + 0.3) * rs
        self.shaft_len = p["z_neck"] + p["ob_shaft_len"] - p["z_rocker"]
        shaft_m = math.pi * p["rod_a_d"] ** 2 / 4 * self.shaft_len * rs
        self.J_parts = dict(rocker=Jro + rpin * R**2, shaft=shaft_m * p["rod_a_d"] ** 2 / 8, head=i["head_inertia"])
        self.Jr = sum(self.J_parts.values())
        # Boot as a thin twisting sleeve.
        self.boot = i["boot_modulus"] * 2 * math.pi * 2.2**3 * p["boot_a_wall"] / p["boot_a_free"]
        # How much the overhang multiplies the pin load on the bearings.
        plane = p["z_link"] + p["link_t"] / 2
        rear, front = p["z_plug_a"] + p["bush_l"] / 2, p["ob_face"] - 3 - p["bush_l"] / 2
        lever = (rear - plane) / (front - rear)
        self.bush_rear, self.bush_front = 1 + lever, lever
        self.overhang = plane - p["z_motor_a"]
        self.motor_front = 1 + self.overhang / i["motor_span"]
        self.motor_rear = self.overhang / i["motor_span"]
        self.fr_pin = i["pin_mu"] * ps / 2
        self.fr_crank = i["crank_pin_mu"] * ps / 2
        self.fr_bush = i["bush_mu"] * p["rod_a_d"] / 2 * (self.bush_rear + self.bush_front)
        self.fr_motor = i["motor_mu"] * 1.0 * (self.motor_front + self.motor_rear)
        th = np.linspace(0, 2 * np.pi, 3601)
        k = self.kin(th)
        self.lo, self.hi = k["psi"].min(), k["psi"].max()
        self.mid, self.swing = (self.lo + self.hi) / 2, self.hi - self.lo
        self.trans = np.degrees(np.arccos(np.clip(np.cos(k["phi"] - k["psi"]), -1, 1)))
        self.ratio = k["dpsi"]

    def kin(self, th):
        """Positions, and first and second derivatives by crank angle."""
        r, R, L, Y = self.r, self.R, self.L, self.Y
        c, s = np.cos(th), np.sin(th)
        Cx, Cy = r * c, r * s
        D2 = Cx**2 + (Cy - Y) ** 2; D = np.sqrt(D2)
        a = (R * R - L * L + D2) / (2 * D); h = np.sqrt(R * R - a * a)
        Px, Py = (Cx * a + (Cy - Y) * h) / D, ((Cy - Y) * a - Cx * h) / D  # from the shaft axis
        psi, phi = np.arctan2(Py, Px), np.arctan2(Cy - Y - Py, Cx - Px)
        nR, nL = np.array([np.cos(psi), np.sin(psi)]), np.array([np.cos(phi), np.sin(phi)])
        tR, tL = np.array([-nR[1], nR[0]]), np.array([-nL[1], nL[0]])
        nC, tC = np.array([c, s]), np.array([-s, c])
        dot = lambda u, v: u[0] * v[0] + u[1] * v[1]
        sg = dot(tR, nL)  # sine of the transmission angle
        dpsi = r * dot(tC, nL) / (R * sg)
        dphi = r * dot(tC, nR) / (L * dot(tL, nR))
        e = -r * nC + R * dpsi**2 * nR + L * dphi**2 * nL
        ddpsi = dot(e, nL) / (R * sg)
        ddphi = dot(e, nR) / (L * dot(tL, nR))
        G1 = r * tC - L / 2 * dphi * tL
        G2 = -r * nC - L / 2 * (ddphi * tL - dphi**2 * nL)
        return dict(psi=psi, phi=phi, dpsi=dpsi, dphi=dphi, ddpsi=ddpsi, ddphi=ddphi, G1=G1, G2=G2, nR=nR, nL=nL, tR=tR, tL=tL, C=np.array([Cx, Cy]), dot=dot)

    def forces(self, th, w, Tm, load, fC, fQ, friction=1.0):
        """Crank acceleration and pin forces. fC, fQ: last known pin loads, for friction."""
        k, dot = self.kin(th), None
        dot = k["dot"]; sm = lambda v: np.tanh(v / 0.01)
        vpsi, vphi = k["dpsi"] * w, k["dphi"] * w
        tC = friction * self.fr_crank * fC * sm(w - vphi)          # crank on link
        tP = friction * self.fr_pin * fQ * sm(vphi - vpsi)       # link on rocker
        tB = friction * self.fr_bush * fQ * sm(vpsi)
        tM = friction * self.fr_motor * fC * sm(w) + self.drag * sm(w)
        out = load * sm(vpsi) + self.boot * (k["psi"] - self.mid) + tB
        I = self.Jc + self.Jl * k["dphi"] ** 2 + self.ml * dot(k["G1"], k["G1"]) + self.Jr * k["dpsi"] ** 2
        dI = self.Jl * k["dphi"] * k["ddphi"] + self.ml * dot(k["G1"], k["G2"]) + self.Jr * k["dpsi"] * k["ddpsi"]
        al = (Tm - tM - out * k["dpsi"] - tC * (1 - k["dphi"]) - tP * (k["dphi"] - k["dpsi"]) - dI * w * w) / I
        apsi, aphi = k["ddpsi"] * w * w + k["dpsi"] * al, k["ddphi"] * w * w + k["dphi"] * al
        aG = k["G2"] * w * w + k["G1"] * al
        A = (self.Jr * apsi + out - tP) / self.R                  # Q along the rocker's direction of motion
        B = (self.Jl * aphi - tC + tP) / self.L - self.ml * dot(aG, k["tL"]) / 2
        det = k["tR"][0] * k["tL"][1] - k["tR"][1] * k["tL"][0]
        Q = np.array([(A * k["tL"][1] - B * k["tR"][1]) / det, (B * k["tR"][0] - A * k["tL"][0]) / det])
        FC = self.ml * aG + Q
        return al, np.hypot(*FC), np.hypot(*Q), k, vpsi, apsi

    def run(self, load, law="firmware", volts=None, hz=70.0, turns=30, ms=None, dt=0.01, friction=1.0, cell=None):
        """Drive it until steady. `load`: friction torque at the head plus seal, N mm (array = many cases at once).
        law: 'volts' fixed supply, 'firmware' as cartridge.c, 'speed' finds the voltage that gives `hz`."""
        i = self.i
        load = np.atleast_1d(np.asarray(load, float)); n = load.shape
        hz = np.broadcast_to(np.asarray(hz, float), n)
        cell = i["cell_volts"] if cell is None else cell
        V = np.full(n, 2.1) if volts is None else np.broadcast_to(np.asarray(volts, float), n).copy()
        th, w = np.zeros(n), np.full(n, 2 * np.pi * 0.05)
        fC = fQ = np.zeros(n); If = np.full(n, 0.2); wf = w.copy(); integ = V.copy()
        steps = int((ms or turns * 1000 / 70) / dt); keep = []
        for s in range(steps):
            if law == "firmware":
                V = np.minimum(i["fw_volts"] + np.minimum(i["fw_comp_ohm"] * If, i["fw_boost_max"]), cell)
            elif law == "speed":
                err = 2 * np.pi * hz / 1000 - wf
                integ = integ + 0.15 * err * dt; V = integ + 2 * err
            f = lambda t_, w_: self.forces(t_, w_, self.kt * (V - self.kt * w_) / self.Rt, load, fC, fQ, friction)
            a1, fC, fQ, k, vpsi, apsi = f(th, w)
            amp = (V - self.kt * w) / self.Rt
            keep.append((th, w, amp, k["psi"], vpsi, fC, fQ, V + 0 * w))
            a2 = f(th + w * dt / 2, w + a1 * dt / 2)[0]
            th, w = th + (w + a1 * dt / 2) * dt, w + a2 * dt
            If = If + (amp - If) * dt / 15; wf = wf + (w - wf) * dt / 15
        names = "th w amp psi vpsi fC fQ V".split()
        return dict(zip(names, np.moveaxis(np.array(keep), 1, 0))) | {"dt": dt, "t": np.arange(steps) * dt}

    def steady(self, d, turns=3):
        """Averages and peaks over the last whole turns of each case."""
        out = []
        for c in range(d["th"].shape[1]):
            th = d["th"][:, c]; end = th[-1]
            if d["w"][-3000:, c].mean() < 0.02:
                out.append(dict(stalled=True, hz=0.0, amps=float(d["amp"][-3000:, c].mean()), volts=float(d["V"][-1, c]))); continue
            sel = th > end - 2 * np.pi * turns
            g = lambda n: d[n][sel, c]
            hz = (end - th[sel][0]) / (sel.sum() - 1) / d["dt"] / (2 * np.pi) * 1000
            out.append(dict(stalled=False, hz=float(hz), ripple=float((g("w").max() - g("w").min()) / g("w").mean()),
                            amps=float(g("amp").mean()), amps_peak=float(g("amp").max()), volts=float(g("V").mean()),
                            torque=float(g("amp").mean() * self.kt - self.drag),
                            swing=float(np.degrees(np.ptp(g("psi")))), head_speed=float(abs(g("vpsi")).max() * 1000),
                            pin_mean=float(g("fC").mean()), pin_peak=float(g("fC").max()), rock_peak=float(g("fQ").max())))
        return out
