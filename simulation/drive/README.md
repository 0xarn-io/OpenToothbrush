# Crank drive simulation

Cartridge A's motor, crank, link and rocker, simulated with the motor's speed and torque limits,
moving masses, friction, brushing load and the firmware's own voltage control.
**Nothing here has been measured.** The friction figures are assumptions, and they matter most.

![The drive in slow motion, with shaft angle, speed, pin force and motor current](img/drive.gif)

## Results

For the present drive: crank throw 1.6 mm, rocker 3.93 mm, link 4.8 mm and ball bearings on the brush shaft (CAD commit
99bacb2), with the FF-180SH-2290 motor, a 3.2 V cell and the voltage control of firmware commit 5978270.

| | No brush | Normal: 1.5 N, friction 0.3 | Hard: 2.5 N, friction 0.5 |
|---|---:|---:|---:|
| Brush speed, swings a second | 71 | 69 | **64** |
| Same with the cell at 2.9 V | 71 | 69 | 56 |
| Same with the cell at 2.8 V | 71 | 69 | 53 |
| Motor current | 0.19 A | 0.34 A | **0.65 A** |
| Peak pin force, ideal pins | 1.4 N | 1.9 N | 2.7 N |
| Voltage needed to hold 70 | 2.3 V | 2.6 V | 3.3 V |

- **The linkage is sound.** The shaft swings 48.8 degrees. The angle between link and rocker stays
  between 72 and 128 degrees, so it never gets near a position where it would lock.
- **Hard pressing still slows it a little.** Holding 70 needs 3.3 V, slightly more than the cell has.
  It started from all 12 crank positions tried, at 2.1 V.

![Speed and current against pressing force](img/pressing.png)

- **Current shows drag, not force.** 2.4 N, where Oral-B warns, reads about 0.27, 0.45 or 0.63 A depending
  on how slippery the bristles are.
- The firmware's 0.9 A stop is reached at about 3.8 N on a draggy brush, and not within 6 N on a normal one.

![Speed against voltage, and pin force in a jam](img/speed-and-jam.png)

- **A sudden jam puts 33 to 100 N on the pins,** against 2 to 3 N in use. That is up to 180 N on the rear pair of ball
  bearings, about 130 N with middle guesses. Sellers list about 73 N at rest for each bearing, so a jam may dent them. The jammed motor
  draws about 1.5 A, above the firmware's immediate stop at 1.2 A.

## Do loose parts knock?

The pins have 0.1 mm of play, and the slotted rocker on the bench rig has a 0.1 mm gap. `knock.py` compares them at
70 swings a second:

| Highest force on a pin or slot wall | Normal | Hard |
|---|---:|---:|
| Present drive, link with 0.1 mm play | 10 N | 12 N |
| Slotted rocker, 0.05 mm gap | 6 N | 9 N |
| Slotted rocker, 0.1 mm gap | 9 N | 11 N |
| Slotted rocker, 0.2 mm gap | 13 N | 15 N |

The slotted rocker does knock, but no harder than the link. The parts meet at about 0.3 m/s. A smaller gap helps,
until it binds. These forces depend on an assumed stiffness of 200 N/mm, and change by up to about 40% between 100 and 300. Noise is not
calculated.

## How this drive was chosen

![The first linkage, the present one, and a slotted rocker](img/compare.gif)

In the first drive (crank 1.2, rocker 3.0, link 5.5 mm, bronze bushes) only 40% of the motor's effort reached the
bristles when you pressed hard. The rest went to the motor's own bearings under side load (17%), the two pins (15%),
the shaft bushes (10%), the motor's idle drag (10%) and the shaft seal (7%). Most of this shrinks when the pins push less
hard, which longer arms do.

Hard pressing, from `improve.py`. Unlike the first table, this gives the motor the cell's whole voltage, so
it compares the mechanics and not the firmware. The swing is 48.8 degrees except where stated.

| Change | Current at 70 swings | Speed, 3.2 V cell | Speed, 2.9 V cell |
|---|---:|---:|---:|
| First drive | 0.83 A | 54 | 43 |
| 1.5 mm pins instead of 2 mm | 0.79 A | 57 | 46 |
| Looser shaft seal, 0.5 N mm | 0.77 A | 58 | 47 |
| Outer support for the crank pin | 0.76 A | 59 | 48 |
| Bigger crank and rocker | 0.73 A | 61 | 50 |
| Ball bearing in the link | 0.73 A | 61 | 50 |
| Smaller swing, 42 degrees | 0.70 A | 64 | 53 |
| Ball bearings on the brush shaft | 0.70 A | 63 | 52 |
| Quicker motor winding | 0.99 A | 70 | 59 |
| 2:1 gears and a 12,400 rpm motor | 0.88 A | 70 | 70 |
| **A, now in the CAD: bigger crank and rocker, ball bearings on the shaft** | **0.65 A** | **67** | **56** |
| C: A, plus a ball bearing in the link | 0.59 A | 70 | 61 |
| D: slotted rocker, ball bearings on pin and shaft | 0.55 A | 70 | 64 |

**D is on the bench rig as an option.** It has the fewest parts, but its return stroke peaks about 40% faster than the link's.

With low or high friction assumed everywhere, C and D still beat A, and A still beats the first drive. The gears and
quicker winding were only estimated from the same motor size. They hold speed by drawing more current, not less.

## Can it be simpler?

Yes, with the slotted rocker. From `simplify.py`, pressing hard with the cell's whole voltage. "Parts" counts the crank, pins, link,
rocker, cross-pin, bearings and spacer, "to make" those that cannot be bought or cut from rod:

| Drive | Parts | To make | Current at 70 | Speed, 3.2 V | Speed, 2.9 V |
|---|---:|---:|---:|---:|---:|
| Link, 4 ball bearings (in the CAD) | 11 | 4 | 0.65 A | 67 | 56 |
| Link, 2 bronze bushes | 8 | 3 | 0.73 A | 61 | 50 |
| **Slot, ball bearing on the crank pin, 2 bronze bushes** | **7** | **2** | **0.61 A** | **70** | **60** |
| Slot, bare greased pin, 2 bronze bushes | 6 | 2 | 0.65 A | 68 | 57 |
| The same, but the pin runs dry | 6 | 2 | 0.70 A | 64 | 51 |

The bare pin rubs along the slot instead of rolling, so it should wear faster. How fast is not calculated. The slotted rocker is
one stepped part, easy to print but harder to make in metal than a flat link. Its return stroke is quicker than its
forward stroke. Try it on the bench rig before dropping the link.

In the CAD it fits the cartridge at 24 crank angles, 0.66 mm inside the window at full swing. Keeping the printed spacer is advised, because it
makes the front bush easy to seat. That adds one part to make. In the handle, the flat for the brush head must be filed about 31 degrees round,
because the middle of the swing moves.

## Made at home

The rule is: printed parts, common bought parts and hand tools only. That favours the slotted rocker. In the link drive a steel pin turns inside a
printed hole and wears it, which is why that link has to be metal. In the slotted drive the only parts moving against
plastic roll on a ball bearing.

| Printed | Bought | Cut from rod by hand |
|---|---|---|
| Crank, slotted rocker, spacer | Motor, one MR52ZZ bearing, two 3 x 6 x 5 mm bronze bushes, M2 screw and nut, epoxy | 3 mm brush shaft, 2 mm crank pin |

The rig's parts need to be stronger for daily use. Rough stresses from `diy.py`, in N/mm2, for PETG that yields near 45 (assumed):

| | Force | Slot wall | Pin's hole in the crank | Bearing rolling on the slot |
|---|---:|---:|---:|---:|
| As drawn for the rig, normal brushing | 9 N | 15 | 19 | 33 |
| As drawn, sudden jam | 54 N | **95** | **116** | 83 |
| Stronger, normal brushing | 9 N | 7 | 4 | 33 |
| Stronger, hard pressing | 12 N | 10 | 6 | 39 |
| Stronger, sudden jam | 54 N | **45** | 25 | 83 |

"Stronger" means a 4 mm plate that is 8.5 mm wide, and the crank pin glued 6 mm deep instead of 2 mm, beside the motor shaft. A hard jam may
still crack the rocker or dent the slot. If the parts turn out stiffer than assumed, the jam force could be about twice as high.

**The slot redrawn for the rig** (CAD commit 54035dd) is 2.6 mm deep with a 1.4 mm floor that ties the walls together. A small
finite element model (`plate.py`) of a 54 N jam gives:

| Plate | Highest stress, N/mm2 | Pulling the layers apart, N/mm2 |
|---|---:|---:|
| Open slot, 4 mm | 80 to 100, in one small corner by the hub; about 50 around it | 44 to 54 |
| **Slot with a floor, 2.6 + 1.4 mm** | **35 to 40** | **about 18** |

So the floor helps, and the new plate stays below the assumed 45 in that jam, with little to spare. In brushing it sees under 10.
With 102 N, if parts are stiffer than assumed, it would reach 70 to 75 and could crack. The corner figures still rise with finer cells.

**The movement, run again with those parts** (`home.py`, `start.py`). The printed parts are lighter than the brass ones used in the comparison above,
but the 8 mm hub puts the slot further behind the bushes, so they rub more:

| | Earlier slotted model | As drawn now |
|---|---:|---:|
| Current at 70 Hz, normal / hard | 0.36 / 0.61 A | 0.34 / 0.63 A |
| Speed pressing hard, 3.2 V / 2.9 V | 70 / 60 Hz | 68 / 58 Hz |
| Knocking peak at 0.1 mm gap, normal | 9 N | 7 N |
| Sudden jam, printed / stiffer parts | 54 / 102 N | 52 / 101 N |

**Starting is the weak point.** The slot's quick return stroke needs up to 1.45 A of motor torque at the hardest load, twice its average.
With the firmware's soft start it gets going from all 12 crank positions at 150 g, at 200 g, and at 250 g on a slippery surface. Pressed with 250 g on a
draggy surface, the firmware's 1.2 A limit stops it from nearly every position. The link drive starts from all of them.
The brush also restarts after its pause every 30 s, so this can happen in use. Allowing 1.5 A while starting cures it in the model.

- **No holes drilled in steel:** glue the rocker to a flat filed on the brush shaft, instead of the 1 mm cross-pin. The glue carries
  about 2 N/mm2 in use and 8 in a jam.
- **Unknown: wear of the slot.** The bearing passes over the same plastic millions of times a year. Only a long run on the rig can show how long it lasts.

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
| `improve.py` | Compares changes to the first drive and writes `improve.json` |
| `knock.py` | Compares knocking in the link and the slotted rocker, writes `knock.json` |
| `simplify.py` | Compares drives with fewer parts, writes `simplify.json` |
| `diy.py` | Rough strength of printed parts, writes `diy.json` |
| `plate.py` | Jam stress in the slotted plate, writes `plate.json` |
| `home.py`, `start.py` | The home-made drive as drawn now, and whether it starts; write `home.json` and `start.json` |
| `charts.py`, `animate.py`, `compare.py` | Draw the pictures |
| `params-used.json` | Copy of the CAD sizes behind these results (`params.json` of commit 54035dd) |

The two models solve the motion in different ways from the same inputs. In the table's cases they agree within 0.1% on speed with no
brush and less than 1% with hard pressing. They share the motor and friction figures, so this checks the
mechanics, not the assumptions.

```bash
pip install -r requirements.txt
python run.py && python charts.py && python animate.py
python improve.py && python compare.py && python knock.py && python simplify.py && python diy.py && python plate.py && python home.py && python start.py
```

Sizes come from `hardware/mechanical/params.json` when it is there, otherwise from the saved copy.

**Motor figures from a seller:** 6,223 rpm and 80 mA without load, 1.8 A stalled, all at 3 V.
**Worked out from those:** winding 1.67 ohm, 4.4 mN m per A, 7.5 mN m stall torque.
**Assumed:** rotor inertia, driver resistance (0.4 ohm).

**Left out:** bending of the shaft, bristles that flex before they slide, gears or play inside the head, side
load from the brush on the shaft, motor winding inductance, heat and wear.
