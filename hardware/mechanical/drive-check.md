# Will cartridge A's crank drive survive?

A calculation, not a test. Run `node drive-check.mjs` to repeat it with other numbers.

**Answer: make the link and the rocker from metal for any brush you use.** Printed ones
are fine for the bench rig and the first few hours of testing.

- **Link: metal.** The crank pin turns inside its hole 70 times a second, about 53 m of
  sliding in a two-minute brushing. We expect a printed hole to wear loose. How soon is
  very uncertain: 1.4 to 72 hours of running, or about three weeks to three years at four
  minutes a day. Cut it from 2 mm brass or steel, with holes 5.5 mm apart, and grease it.
- **Rocker: metal.** Only 0.5 mm of plastic separates its two holes. In normal use the load
  is small, but a sudden jam could press the cross-pin through it.
- **Motor: strong enough on paper**, with little to spare when the cell is low and the user
  presses hard.

- **Crank: metal** for use, for example brass with a steel pin. The printed one holds on with a
  screw in a plastic thread and is for the bench only.

Use different metals for a pin and its hole, for example a steel pin in brass.

## Numbers

At 70 Hz, from [`drive-check.mjs`](drive-check.mjs):

| Case | Brush force, friction | Torque at the head | Motor current | Motor voltage needed | Link force, peak |
|---|---|---:|---:|---:|---:|
| Light | 1.0 N, 0.1 | 0.4 mN m | 0.12 A | 2.1 V | 0.3 N |
| Normal | 1.5 N, 0.3 | 1.9 mN m | 0.26 A | 2.3 to 2.4 V | 0.9 N |
| Hard | 2.5 N, 0.5 | 5.4 mN m | **0.58 A** | 2.8 to 2.9 V | 2.3 N |
| Shaft held still, 3.0 V | | | 1.8 to 2.0 A | | about 21 N |

- The electronics notes plan for no more than about 0.6 A. Normal brushing stays well
  under it. Hard pressing may reach it.
- The firmware stops above 0.9 A after 0.3 s, so on paper it should not stop during
  normal brushing.
- A sudden jam also has to stop the spinning rotor. That could put 44 to 108 N on the
  link. A printed link breaks near 115 N, so the margin is thin or none.

Wear of the crank hole in the normal case, to 0.2 mm of play:

| If the plastic wears at | Hours |
|---|---:|
| 5e-4 mm3 per N m (bad) | 1.4 |
| 1e-4 (middle) | 7.2 |
| 1e-5 (good) | 72 |

## Where the inputs come from

| Input | Source |
|---|---|
| 6,223 rpm and 0.08 A without load at 3 V | Seller of the plain FF-180SH-2290. Not measured |
| Winding 1.5 to 1.7 ohm | From the same seller's 1.8 A when held still |
| Brushing force 1 to 2.5 N | Oral-B warns at 2.4 N ([head interface](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/03-head-interface.md)) |
| Friction, brush size, moving mass, boot stiffness | **Assumed** |
| Head turns as far as the shaft does | **Assumed**; the real gearing inside a head is unknown |
| Wear rates | **Assumed.** We found no figure we could confirm for a printed hole on a steel pin |
| Rotor weight, stiffness, printed strength 25 MPa | **Assumed** |

Not covered: the motor's own bearing, which carries the link force on an overhanging
shaft, and noise. The [first print](../first-print.md) rig measures the current and shows
the wear.
