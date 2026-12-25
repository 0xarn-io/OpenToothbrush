"""The same drive as a MuJoCo model: separate bodies, joined only by pin constraints.

Nothing about the linkage's motion is given to MuJoCo. The motion, the speed ripple and the pin
forces come out of its solver, so agreement with drive.py checks both.
pins="tight": ideal pins. pins="loose": each pin sits in its hole with the real play and a springy
contact, so knocks at every reversal are included.
"""
import math
import mujoco
import numpy as np


def xml(d, pins="tight", play=None, dt=0.002, contact_k=None, view=False):
    p, i = d.p, d.i
    k0 = d.kin(np.float64(0.0))
    C, phi, psi = k0["C"], float(k0["phi"]), float(k0["psi"])
    G = C - d.L / 2 * k0["nL"]
    zl, zr, zc, zm = p["z_link"], p["z_rocker"], p["z_crank"], p["z_motor_a"]
    tl, tr, tc = p["link_t"], p["rocker_t"], p["crank_t"]
    pr = p["link_pin_d"] / 2
    zend = p["z_neck"] + p["ob_shaft_len"]
    play = i["pin_play"] if play is None else play
    kc = 2 * (contact_k or i["pin_stiffness"])  # two pins in series
    cyl = lambda x, y, z0, z1, r, rgba, extra="": f'<geom type="cylinder" pos="{x} {y} {(z0+z1)/2}" size="{r} {(z1-z0)/2}" rgba="{rgba}" {extra}/>'
    bar = lambda x, l, w, z0, z1, rgba: f'<geom type="box" pos="{x} 0 {(z0+z1)/2}" size="{l/2} {w/2} {(z1-z0)/2}" rgba="{rgba}"/>'
    steel, brass, red, blue = ".72 .74 .78 1", ".85 .65 .25 1", ".80 .25 .22 1", ".20 .45 .75 1"
    tight = f"""<equality>
      <connect name="crank_pin" site1="c1" site2="c2" solref="{4*dt} 1" solimp=".9999 .9999 .001"/>
      <connect name="rocker_pin" site1="p1" site2="p2" solref="{4*dt} 1" solimp=".9999 .9999 .001"/>
      <joint name="jam" joint1="rocker" active="false" solref="{4*dt} 1" solimp=".9999 .9999 .001"/></equality>"""
    # The pin is free inside its hole; beyond half the play the wall pushes back.
    cd = 2 * 0.15 * math.sqrt(kc * d.ml)
    loose = f"""<tendon>
      <spatial name="crank_pin" springlength="0 {max(play,1e-6)/2}" stiffness="{kc}" damping="{cd}" width="0.001"><site site="c1"/><site site="c2"/></spatial>
      <spatial name="rocker_pin" springlength="0 {max(play,1e-6)/2}" stiffness="{kc}" damping="{cd}" width="0.001"><site site="p1"/><site site="p2"/></spatial></tendon>
      <equality><joint name="jam" joint1="rocker" active="false" solref="{4*dt} 1" solimp=".9999 .9999 .001"/></equality>"""
    fl = f'solreffriction="{4*dt} 1" solimpfriction=".999 .999 .001"'
    scenery = f"""
      <geom type="box" pos="0 0 {zm-p['motor_a_len']/2}" size="{p['motor_a_t']/2} {p['motor_a_w']/2} {p['motor_a_len']/2}" rgba=".55 .57 .6 1"/>
      {cyl(0, d.Y, p['z_plug_a'], p['z_plug_a']+p['bush_l'], p['bush_od']/2, ".6 .4 .2 .3")}
      {cyl(0, d.Y, p['ob_face']-3-p['bush_l'], p['ob_face']-3, p['bush_od']/2, ".6 .4 .2 .3")}""" if view else ""
    zt = p["z_plug_a"] + p["bush_l"] + 1.5  # pointer that makes the shaft's turning visible, drawing only
    pointer = bar(4.5, 6, 1.6, zt, zt + 1.6, ".95 .55 .20 1") + cyl(0, 0, zt, zt + 1.6, 2.4, ".95 .55 .20 1") if view else ""
    return f"""<mujoco model="cartridge A crank drive (mm, g, ms)">
  <compiler angle="radian" inertiafromgeom="false"/>
  <option timestep="{dt}" gravity="0 0 0" integrator="implicitfast" iterations="50" tolerance="1e-12"><flag contact="disable"/></option>
  <visual><global offwidth="1280" offheight="960"/><quality shadowsize="4096"/><headlight ambient=".45 .45 .45" diffuse=".5 .5 .5"/><map znear=".01" zfar="50"/></visual>
  <statistic center="0 -2 {zl}" extent="20"/>
  <asset><texture type="skybox" builtin="flat" rgb1="1 1 1" rgb2="1 1 1" width="16" height="16"/></asset>
  <worldbody>
    <light pos="20 30 40" dir="-.4 -.5 -.8" diffuse=".5 .5 .5"/>{scenery}
    <body name="crank">
      <inertial pos="0 0 {zc}" mass="1" diaginertia="{d.Jc} {d.Jc} {d.Jc}"/>
      <joint name="crank" type="hinge" axis="0 0 1" frictionloss="{d.drag}" {fl}/>
      {cyl(0, 0, zm, zc, 1, steel)}{cyl(0, 0, zc, zc+tc, p['crank_od']/2, red)}
      {cyl(C[0], C[1], zc+tc, zl+tl+.6, pr, steel)}
      <site name="c1" pos="{C[0]} {C[1]} {zl+tl/2}" size=".05" rgba="0 0 0 0"/>
    </body>
    <body name="link" pos="{G[0]} {G[1]} 0" quat="{math.cos(phi/2)} 0 0 {math.sin(phi/2)}">
      <inertial pos="0 0 {zl}" mass="{d.ml}" diaginertia="{d.Jl} {d.Jl} {d.Jl}"/>
      <joint name="lx" type="slide" axis="{math.cos(phi)} {-math.sin(phi)} 0"/>
      <joint name="ly" type="slide" axis="{math.sin(phi)} {math.cos(phi)} 0"/>
      <joint name="link" type="hinge" axis="0 0 1"/>
      {bar(0, d.L, 4.4, zl, zl+tl, brass)}{cyl(d.L/2, 0, zl, zl+tl, 2.2, brass)}{cyl(-d.L/2, 0, zl, zl+tl, 2.2, brass)}
      <site name="c2" pos="{d.L/2} 0 {zl+tl/2}" size=".05" rgba="0 0 0 0"/>
      <site name="p2" pos="{-d.L/2} 0 {zl+tl/2}" size=".05" rgba="0 0 0 0"/>
    </body>
    <body name="rocker" pos="0 {d.Y} 0" quat="{math.cos(psi/2)} 0 0 {math.sin(psi/2)}">
      <inertial pos="0 0 {zr}" mass="1" diaginertia="{d.Jr} {d.Jr} {d.Jr}"/>
      <joint name="rocker" type="hinge" axis="0 0 1" stiffness="{d.boot}" springref="{d.mid-psi}" {fl}/>
      {bar(d.R/2, d.R, 4.6, zr, zr+tr, blue)}{cyl(0, 0, zr, zr+tr, p['rocker_hub']/2, blue)}{cyl(d.R, 0, zr, zr+tr, 2.3, blue)}
      {cyl(d.R, 0, zl-.3, zr, pr, steel)}{cyl(0, 0, zr+tr, zend, p['rod_a_d']/2, steel)}{pointer}
      <site name="p1" pos="{d.R} 0 {zl+tl/2}" size=".05" rgba="0 0 0 0"/>
    </body>
  </worldbody>
  {tight if pins == "tight" else loose}
  <actuator><general name="motor" joint="crank" gainprm="{d.kt/d.Rt}" biastype="affine" biasprm="0 0 {-d.kt**2/d.Rt}"/></actuator>
</mujoco>"""


def run(d, load, volts=None, law="volts", ms=300, pins="tight", play=None, dt=0.002, friction=True, cell=None,
        contact_k=None, jam_at=None, jam_angle=0.0, start_hz=60.0, start_angle=0.0, every=1, frames=None, ramp=0):
    """Simulate from a running start. `load` is friction at the head plus seal, N mm.
    jam_at: after this many ms, lock the brush shaft solid when the crank next passes jam_angle.
    frames(model, data, t): called every step if given."""
    m = mujoco.MjModel.from_xml_string(xml(d, pins, play, dt, contact_k, view=frames is not None))
    x = mujoco.MjData(m); i = d.i; cell = i["cell_volts"] if cell is None else cell
    jc, jl, jr = (m.joint(n).id for n in ("crank", "link", "rocker"))
    vc, vl, vr = (m.jnt_dofadr[j] for j in (jc, jl, jr))
    qx, qy, ql, qr = (m.jnt_qposadr[m.joint(n).id] for n in ("lx", "ly", "link", "rocker"))
    m.dof_frictionloss[vr] = load
    k0 = d.kin(np.float64(0.0)); w = 2 * np.pi * start_hz / 1000; psi0 = float(k0["psi"])
    if start_angle:
        k1 = d.kin(np.float64(start_angle)); shift = (k1["C"] - d.L / 2 * k1["nL"]) - (k0["C"] - d.L / 2 * k0["nL"])
        x.qpos[m.jnt_qposadr[jc]], x.qpos[ql], x.qpos[qr] = start_angle, k1["phi"] - k0["phi"], k1["psi"] - k0["psi"]
        x.qpos[qx], x.qpos[qy] = shift; k0 = k1
    x.qvel[vc], x.qvel[vl], x.qvel[vr] = w, k0["dphi"] * w, k0["dpsi"] * w
    x.qvel[qx], x.qvel[qy] = k0["G1"] * w
    s = {n: m.site(n).id for n in ("c1", "c2", "p1", "p2")}
    eqj = m.eq("jam").id; tight = pins == "tight"
    if not tight:
        tC, tP = m.tendon("crank_pin").id, m.tendon("rocker_pin").id
        kc, cd, gap = m.tendon_stiffness[tC][0] if np.ndim(m.tendon_stiffness[tC]) else m.tendon_stiffness[tC], m.tendon_damping[tC], m.tendon_lengthspring[tC, 1]
        cd = cd[0] if np.ndim(cd) else cd
    sm = lambda v: math.tanh(v / 0.01)
    If, V = 0.2, volts or i["fw_volts"]; n = int(ms / dt); log = np.empty((n // every, 9)); fC = fP = 0.0
    fric = (d.fr_crank, d.fr_bush, d.fr_motor, d.fr_pin) if friction else (0.0,) * 4; jammed = False
    wf, integ = w, 2.8
    for q in range(n):
        wc, wl, wr = x.qvel[vc], x.qvel[vl], x.qvel[vr]
        if law == "firmware":
            V = min(i["fw_volts"] + min(i["fw_comp_ohm"] * If, i["fw_boost_max"]), cell) * (min(1, q * dt / ramp) if ramp else 1)
        elif law == "speed":  # find the voltage that holds start_hz
            wf += (wc - wf) * dt / 15; err = 2 * math.pi * start_hz / 1000 - wf; integ += 0.15 * err * dt; V = integ + 2 * err
        amp = (V - d.kt * wc) / d.Rt; If += (amp - If) * dt / 15
        x.ctrl[0] = V
        a, b = fric[0] * fC * sm(wc - wl), fric[3] * fP * sm(wl - wr)
        x.qfrc_applied[vc] = -a - fric[2] * fC * sm(wc)
        x.qfrc_applied[vl] = a - b
        x.qfrc_applied[vr] = b - fric[1] * fP * sm(wr)
        if jam_at is not None and not jammed and q * dt > jam_at and (x.qpos[vc] - jam_angle) % (2 * np.pi) < wc * dt * 1.5:
            m.eq_data[eqj, 0] = x.qpos[qr]; x.eq_active[eqj] = 1; jammed = q * dt
        mujoco.mj_step(m, x)
        if tight:
            e = x.efc_force[:6]; fC, fP = math.hypot(e[0], e[1]), math.hypot(e[3], e[4])
        else:
            f = lambda t: max(0.0, kc * (x.ten_length[t] - gap) + cd * x.ten_velocity[t]) if x.ten_length[t] > gap else 0.0
            fC, fP = f(tC), f(tP)
        if frames is not None:
            frames(m, x, q * dt, dict(amp=amp, fC=fC, fQ=fP, V=V, th=x.qpos[0], psi=x.qpos[qr] + psi0, vpsi=x.qvel[vr]))
        if q % every == 0 and q // every < len(log):
            log[q // every] = q * dt, x.qpos[0], x.qvel[vc], amp, x.qpos[qr] + psi0, x.qvel[vr], fC, fP, V
    r = {k: log[:, j] for j, k in enumerate("t th w amp psi vpsi fC fQ V".split())}
    r["dt"] = dt * every; r["jammed"] = jammed
    return r


def summary(d, r, turns=3):
    """Same figures as Drive.steady, from the last whole turns."""
    one = {k: (v[:, None] if isinstance(v, np.ndarray) and k != "t" else v) for k, v in r.items()}
    if one["w"][-3000:].mean() < 0.02:
        return dict(stalled=True, hz=0.0, amps=float(r["amp"][-3000:].mean()), volts=float(r["V"][-1]))
    return d.steady(one, turns)[0]
