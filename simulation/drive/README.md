# Crank drive simulation

Cartridge A's motor, crank, link and rocker, simulated with the motor's speed and torque limits,
moving masses, friction, brushing load and the firmware's own voltage control.
**Nothing here has been measured.** The friction figures are assumptions, and they matter most.

![The drive in slow motion, with shaft angle, speed, pin force and motor current](img/drive.gif)

## Results

With the FF-180SH-2290 motor, a 3.2 V cell and the voltage control of firmware commit 5978270:

| | No brush | Normal: 1.5 N, friction 0.3 | Hard: 2.5 N, friction 0.5 |
|---|---:|---:|---:|
| Brush speed, swings a second | 71 | 67 | **52** |
| Same with the cell at 2.9 V | 71 | 67 | 43 |
| Same with the cell at 2.8 V | 71 | 67 | 39 |
| Motor current | 0.21 A | 0.42 A | **0.83 A** |
| Peak pin force, ideal pins | 1.7 N | 2.5 N | 3.6 N |
| Voltage needed to hold 70 | 2.4 V | 2.8 V | 3.6 V |

- **The linkage is sound.** The shaft swings 48.8 degrees. The angle between link and rocker stays
  between 80 and 129 degrees, so it never gets near a position where it would lock.
- **The motor cannot hold its speed under hard pressing.** That needs 3.6 V, more than the cell has.
  It slows down but does not stall. It started from all 12 crank positions tried, at 2.1 V.
- **Friction in the drive costs about as much as the brushing.** The shaft O-ring and the bearings are
  not in the [paper check](../../hardware/mechanical/drive-check.md). With only that page's frictions, this model
  gives 0.27 A and 0.59 A, close to its 0.26 A and 0.58 A.

![Speed and current against pressing force](img/pressing.png)

- **Current shows drag, not force.** 2.4 N, where Oral-B warns, reads 0.32, 0.56 or 0.80 A depending
  on how slippery the bristles are. A warning set at 0.56 A would come at about 1.5 N on a draggy brush and not
  even at 6 N on a slippery one.
- The firmware's 0.9 A stop is reached at about 2.8 N on a draggy brush and 4.6 N on a normal one.

![Speed against voltage, and pin force in a jam](img/speed-and-jam.png)

- **Speed control works by voltage,** but at 1.8 V or less a hard press stops the brush.
- **A sudden jam puts 37 to 96 N on the pins,** against 2 to 4 N in use. The paper check says 44 to 108 N. A printed
  link breaks near 115 N by that page's estimate. The jammed motor then draws about 1.5 A, above the firmware's
  immediate stop at 1.2 A.
- **Loose pins knock.** The 0.1 mm of play drawn in CAD raises the peak pin force in normal brushing from 2.5 to
  roughly 12 N and takes about 2 degrees off the swing. The force depends on an assumed stiffness, so take it as "several times higher".

## What would help

Hard pressing, one change at a time:

| Change | Speed | Current |
|---|---:|---:|
| As designed | 52 | 0.83 A |
| Pin and bearing friction 0.08 instead of 0.15 and 0.12 | 63 | 0.67 A |
| Shaft seal friction 0.3 instead of 1.0 N mm | 59 | 0.74 A |
| Quicker winding, 7,500 rpm at 3 V, firmware voltages scaled to match | 55 | 0.99 A, trips the stop |

The firmware's earlier settings gave 66 in normal brushing and 43 when pressed hard.

## What to measure first

On the [bench rig](../../hardware/first-print.md), measure current at 70 swings a second in this order: motor alone, with the
linkage, then with a wet brush at 100, 150 and 250 g. The rig has no shaft seal, so compare it with
`seal_torque` set to 0. The seal's drag is measured separately with the fit block. Put the frictions in
`inputs.json` and run again.

## How it works

| File | What it does |
|---|---|
| `inputs.json` | Every input that is not a size, marked seller, derived, assumed and so on |
| `drive.py` | Exact solution of the linkage from Newton's laws, in plain Python |
| `mj.py` | The MuJoCo model: separate bodies held together only by their pins |
| `run.py` | Runs all cases and writes `results.json`, in under a minute |
| `charts.py`, `animate.py` | Draw the pictures |
| `params-used.json` | Copy of the CAD sizes behind these results (`params.json` of commit 3237c9d) |

The two models solve the motion in different ways from the same inputs. In the table's cases they agree within 0.1% on speed with no
brush and 1.2% with hard pressing. They share the motor and friction figures, so this checks the
mechanics, not the assumptions.

```bash
pip install -r requirements.txt
python run.py && python charts.py && python animate.py
```

Sizes come from `hardware/mechanical/params.json` when it is there, otherwise from the saved copy.

**Motor figures from a seller:** 6,223 rpm and 80 mA without load, 1.8 A stalled, all at 3 V.
**Worked out from those:** winding 1.67 ohm, 4.4 mN m per A, 7.5 mN m stall torque.
**Assumed:** rotor inertia, driver resistance (0.4 ohm).

**Left out:** bending of the shaft, bristles that flex before they slide, gears or play inside the head, side
load from the brush on the shaft, motor winding inductance, heat and wear.
