# First print

One plate to try before building a handle. **No circuit board, cell or charger needed.**
It tells you which head sizes fit, whether the seals fit your tube, and how much current
the Oral-B drive really takes.

Print [`mechanical/stl/first-print.stl`](mechanical/stl/first-print.stl) in PETG, 0.2 mm
layers, no support. About **2 h 25 and 52 g**, on a bed of at least 180 x 180 mm. If your
slicer allows it, split it into objects first, so that one bad part does not spoil the rest.

| On the plate | For |
|---|---|
| 5 + 9 gauge pins | Head sizes, Oral-B classic and Sonicare-type |
| 2 seal plugs, 1 fit block | O-rings, bearings, shaft seal and screws |
| Bench rig, neck, 2 motor shims, 2 bearing spacers, 2 rockers, 2 links, 2 cranks | Running the Oral-B drive in the open |
| Slotted rocker and its crank | [An optional second drive](#optional-the-slotted-rocker) for the same rig |

You can do parts 1 and 2 today with a head, a caliper, the tube and O-rings. Part 3
needs the motor.

## 1. Head sizes

Follow [step 1 of the build guide](build-guide.md#1-measure-a-real-head). For the
Sonicare-type pins, read the holes as the [mechanical notes](mechanical/README.md#gauge-pins) say.

## 2. Seals and holes

1. **Tube.** Cut 40 mm of the 25 x 21 mm tube and round its ends inside. Put two greased
   18 x 1.5 mm O-rings on each seal plug. Push a dry paper towel and the plugs in. They
   should need a firm push and turn stiffly.
2. Tape the plugs in place and leave it under water for 30 minutes. The paper must stay dry.
   If it is wet, or the plugs go in loosely, measure the tube bore and change `groove_d`.
3. **Fit block**, dots up. One dot is the smallest hole, three the largest.
   - Upper row: a 6 mm bearing should press in by hand and stay. The design uses one dot.
   - Lower row: an M2 screw should cut its own thread without splitting. The design uses two dots.
   - Hole without dots: the real shaft seat. Put a greased 3 x 1 mm O-ring in from the dotted
     side, then two bearings, then the 3 mm shaft. The shaft must turn with little drag.

## 3. Bench rig

![The bench rig with motor, crank, link and rocker](img/bench-rig.png)

Also needed: a plain FF-180SH motor with a 2 mm shaft, **about 6,200 rpm at 3 V**, four **MR63ZZ ball
bearings, 3 x 6 x 2.5 mm** (or two 3 x 6 x 5 mm bronze bushes), 3 mm steel rod, 2 mm steel rod for two pins, a 1 mm steel pin, an M2 x 3 set screw
(headless), epoxy, a 2.3 mm E-clip, a cable tie, grease, and a **bench supply with an
adjustable current limit**. Do not run it from a lithium cell.

First measure the motor, and rebuild if it differs
([step 3 of the build guide](build-guide.md#3-measure-then-rebuild)).

### Make the crank

The plate has two, so there is a spare. It holds on with a screw against a flat on the motor
shaft. A plain push fit would slip.

1. Turn a 2 mm drill through both holes by hand, and a 1.6 mm drill through the small side hole.
2. Cut 4.8 mm of 2 mm steel rod and round its ends. Roughen it and glue it into the off-centre
   hole, so that **2.3 mm sticks out**. Wipe away any glue inside the centre hole.
3. Shorten the motor shaft to **5.7 mm, measured from the motor's flat face**. Hold the shaft, not
   the motor, and cover the motor with tape so that no filings get in.
4. File a flat about 0.4 mm deep along the last 3.5 mm of the shaft. Remove the tape.
5. Push the crank on until its back is **1.9 mm from the motor's flat face**. It must not touch the
   raised ring around the shaft. Turn the M2 x 3 screw in from the side, onto the flat. The plastic
   thread is weak, so stop when it is snug, and put a drop of epoxy on the screw's end.
6. Hold the motor and try to turn the crank with your fingers. It must not slip.

### Assemble

1. Push the bearings into the shaft block from the motor side, always by their outer ring: two
   bearings, then the printed spacer, then the other two, until they are flush. The spacer drives the
   front pair home. Leave the shaft's O-ring out for now. Make the shaft as in [step 5](build-guide.md#5-make-the-shaft-tube-and-boot).
2. Cut 5.8 mm of 2 mm rod and press it into the rocker. The thin raised ring on the rocker faces the
   bearings. Put the link on it.
3. Lay the motor in the cradle, pushed fully **back**.
4. Hold rocker and link in the gap. Push the shaft in from the front, through the rocker, up
   to its E-clip. Drive in the 1 mm cross-pin.
5. Lead the crank pin into the link while sliding the motor **forward**. Drop the two
   shims in behind it, one on each side of the terminals. Tie the motor down through the groove under the base.
6. Grease the pins. Turn the crank by hand. It must go right round.
7. Fit the neck with M2 screws if you want to run a head. Its real key is unknown, so hold
   the head's collar still.

Wear glasses and keep fingers and hair off the linkage. **Do not put it in your mouth.**

### Measure

Set the current limit to 3 A. Start at 1 V and turn it up. Film the rocker in slow motion,
or use a phone tuner app, to find the speed. **70 swings a second (70 Hz)** is the target.
For the brush cases, press a wet head on a kitchen scale. Keep this order: each step shows one
source of friction. The rig runs without the shaft's O-ring, so the brush cases read a little lower than a real
brush. The higher figures include the drag we assume for the seal and bearings.

| Case | Voltage at 70 Hz | Current | Expected on paper |
|---|---|---|---|
| Motor alone, link off, at 3.0 V | | | about 0.08 A, 6,200 rpm |
| With the linkage | | | under 0.2 A |
| The same with the shaft seal: neck off, fit block with its greased O-ring and two bearings slid onto the shaft and held still | | | about 0.2 A |
| Brush at 100 g | | | 0.2 to 0.3 A |
| Brush at 150 g | | | 0.25 to 0.35 A |
| Brush at 250 g | | | 0.55 to 0.65 A, may not reach 70 Hz at 3 V |
| Shaft held with pliers, 3.0 V, **under 1 second** | | | 1.8 to 2.0 A |

Please send these numbers back. They set the firmware's stop limits and may change one
resistor on the board. If 250 g takes more than 0.9 A, the firmware would stop the brush.

Then let it run at 150 g for an hour, watching it, and measure the link's crank hole again,
and check that the crank has not worked loose. The
[calculation](mechanical/drive-check.md) expects printed links to wear, but cannot say how fast.

### Optional: the slotted rocker

![The rig with the slotted rocker](img/bench-rig-slot.png)

A second way to drive the same shaft: a small ball bearing on the crank pin runs in a slot, with no
link. In the [simulation](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-mysyok/simulation/drive#a-better-drive) it wastes the
least power, but it may knock, and only a real part shows that. **It is for the rig only.** The handle
uses the linkage.

Extra part: one **MR52ZZ ball bearing, 2 x 5 x 2.5 mm**.

1. Prepare the slotted version's crank like the other one. The same motor shaft and a 4.8 mm pin fit,
   but here **2.8 mm** of the pin sticks out of the flat face.
2. Slide the bearing onto the pin. It rests on the small raised ring and must spin freely.
3. Take the linkage off. Pin the slotted rocker to the shaft with the 1 mm cross-pin.
4. Slide the motor forward so that the bearing enters the slot, and put the shims in.
5. Turn it by hand, then measure the same cases. Note the noise and any knocking next to the current.
