# Will cartridge A's crank drive survive?

A calculation, not a test. Run `node drive-check.mjs` to repeat it with other numbers.

**Answer: make the link and the rocker from metal for any brush you use.** Printed ones
are fine for the bench rig and the first few hours of testing.

- **Link: metal.** The crank pin turns inside its hole 70 times a second, about 53 m of
  sliding in a two-minute brushing. We expect a printed hole to wear loose. How soon is
  very uncertain: 1.9 to 95 hours of running, or about four weeks to four years at four
  minutes a day. Cut it from 2 mm brass or steel, with holes 4.8 mm apart, and grease it.
- **Rocker: metal.** 1.4 mm of plastic separates its two holes. In normal use the load
  is small, but a sudden jam could press the cross-pin through it.
- **Motor: fine for normal brushing, but it slows down under hard pressing.** The
  [simulation](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-mysyok/simulation/drive) adds the friction of the shaft seal and
  bearings, which this page leaves out. It gives 0.34 A in normal use and 0.65 A at 70 Hz when
  pressing hard. With a normal cell hard pressing slows the brush to about 67 Hz, if the firmware gives
  the motor the whole cell voltage.
- **Crank: metal** for use, for example brass with a steel pin. The printed one holds on with a
  screw in a plastic thread and is for the bench only.

Use different metals for a pin and its hole, for example a steel pin in brass.

**Keep the pin holes tight and greased.** In the simulation 0.1 mm of play makes the pins knock,
with several times the normal force. The crank pin sits 9.7 mm in front of the motor, so
the motor's front bearing carries about 1.4 times the pin's force. A shorter metal crank would help.

## Why these sizes

The [simulation compared several drives](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-mysyok/simulation/drive#a-better-drive).
We took its recommendation: a crank throw of 1.6 mm instead of 1.2, a 3.93 mm rocker, a 4.8 mm link,
and ball bearings instead of bronze bushes on the brush shaft. The swing stays 48.8 degrees. Hard
pressing then needs 0.65 A instead of 0.83 A.

**Limit of the bearings:** a sudden jam puts about 70 N on the pins, which is about 130 N on the rear
pair. Makers rate one MR63ZZ at [74 N](https://www.nsk.com/engineering/mr63mc3p6-apn.html) at rest,
148 N for the pair if they share it evenly. A jam could dent them and make them rough, but not free the
shaft. A 3 x 6 x 5 mm bronze bush fits the same hole if that turns out to be a problem.

## Numbers

At 70 Hz, from [`drive-check.mjs`](drive-check.mjs):

| Case | Brush force, friction | Torque at the head | Motor current | Voltage needed at the driver | Link force, peak |
|---|---|---:|---:|---:|---:|
| Light | 1.0 N, 0.1 | 0.4 mN m | 0.12 A | 2.2 V | 0.2 N |
| Normal | 1.5 N, 0.3 | 1.9 mN m | 0.25 A | 2.4 to 2.5 V | 0.7 N |
| Hard | 2.5 N, 0.5 | 5.4 mN m | **0.54 A** | 3.0 to 3.1 V | 1.8 N |
| Shaft held still, 3.0 V | | | 1.8 to 2.0 A | | about 15 N |

- These are the lowest figures to expect, because seal and bearing friction are left out.
- The electronics notes plan for no more than about 0.6 A. Normal brushing stays under it. Hard
  pressing goes above it in the simulation.
- The firmware stops above 0.9 A after 0.3 s. A very hard press with
  draggy bristles may reach that.
- A sudden jam also has to stop the spinning rotor. That could put 44 to 108 N on the
  link. A printed link breaks near 115 N, so the margin is thin or none.

Wear of the crank hole in the normal case, to 0.2 mm of play:

| If the plastic wears at | Hours |
|---|---:|
| 5e-4 mm3 per N m (bad) | 1.9 |
| 1e-4 (middle) | 9.5 |
| 1e-5 (good) | 95 |

## Where the inputs come from

| Input | Source |
|---|---|
| 6,223 rpm and 0.08 A without load at 3 V | Seller of the plain FF-180SH-2290. Not measured |
| Winding 1.5 to 1.7 ohm | From the same seller's 1.8 A when held still |
| Brushing force 1 to 2.5 N | Oral-B warns at 2.4 N ([head interface](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/03-head-interface.md)) |
| Friction, brush size, moving mass, boot stiffness | **Assumed** |
| Head turns as far as the shaft does | **Assumed**; the real gearing inside a head is unknown |
| Wear rates | **Assumed.** We found no figure we could confirm for a printed hole on a steel pin |
| Driver, shunt and wires 0.4 ohm | **Assumed** |
| Rotor weight, stiffness, printed strength 25 MPa | **Assumed** |

Not covered: friction of the shaft seal, the shaft bearings and the motor's bearing, bending of the motor
shaft, and noise. The [first print](../first-print.md) rig measures the current and shows
the wear.
