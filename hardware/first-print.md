# First print

One plate to try before building a handle. **No circuit board, cell or charger needed.**
It tells you which head sizes fit, whether the seals fit your tube, and how much current
the Oral-B drive really takes.

Print [`mechanical/stl/first-print.stl`](mechanical/stl/first-print.stl) in PETG, 0.2 mm
layers, no support. About **2 h 35 and 56 g**, on a bed of at least 180 x 195 mm. If your
slicer allows it, split it into objects first, so that one bad part does not spoil the rest.

| On the plate | For |
|---|---|
| 5 + 9 gauge pins | Head sizes, Oral-B classic and Sonicare-type |
| 2 seal plugs, 1 fit block | O-rings, bearings, shaft seal and screws |
| Bench rig, neck, 2 motor shims, 2 slotted rockers, 2 cranks, crank gauge, 2 shaft collars, 2 bearing spacers | Running the Oral-B drive in the open |
| Glued rocker, link and glued crank | [An optional second drive](#optional-the-linkage) for the same rig |

You can do parts 1 and 2 today with a head, a caliper, the tube and O-rings. Part 3
needs the motor.

## 1. Head sizes

Follow [step 1 of the build guide](build-guide.md#1-measure-a-real-head). For the
Sonicare-type pins, read the holes as the [mechanical notes](mechanical/README.md#gauge-pins) say.

## 2. Seals and holes

> The [handle we are building](plus.md) has a printed body instead of the tube. **Skip the tube test below** and print the [test cup](plus.md#printing) instead. The screw and shaft tests still count.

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

![The bench rig with motor, crank and slotted rocker](img/bench-rig-slot.png)

A small ball bearing on the crank pin runs in a slot in the rocker, and swings the brush shaft. Everything
here can be made with a saw, a file, a hand drill and epoxy.

| Buy | For |
|---|---|
| Plain FF-180SH motor, round 2 mm shaft, **about 6,200 rpm at 3 V** | |
| Four **MR63ZZ ball bearings, 3 x 6 x 2.5 mm** (or two 3 x 6 x 5 mm bronze bushes) | Brush shaft |
| One **MR52ZZ ball bearing, 2 x 5 x 2.5 mm** | Crank pin |
| One **2 x 8 mm steel dowel pin** (DIN 7 or ISO 2338), **tolerance h8** if you can choose | Crank pin |
| 3 mm stainless rod, 78 mm | Brush shaft |
| Slow epoxy, fine sandpaper, a cable tie, grease | |
| **Bench supply with an adjustable current limit** | Do not run it from a lithium cell |

First measure the motor, and rebuild if it differs
([step 3 of the build guide](build-guide.md#3-measure-then-rebuild)). Its shaft may stand up to 8.6 mm out of
the flat face. It needs no cutting.

**Gluing:** epoxy in a bearing ruins it. Use very little, roughen and degrease the steel with alcohol, and let each
joint cure fully, as long as the pack says, before the next step and before running the motor.

### Make the crank

1. Turn a 2 mm drill by hand through both holes in the crank's faces, and a 1.6 mm drill through the small
   side hole. The two larger holes meet inside. That is intended.
2. Try the MR52ZZ bearing on one end of the dowel pin. It should slide on by hand. Pins sold as m6 are a few
   thousandths of a millimetre too thick: sand that end lightly until it does, and never hammer the bearing on.
   Roughen the other end and glue it into the off-centre hole in the front, so that **2.8 mm sticks out** of
   the flat face. Keep glue out of the centre hole. Let it set.
3. Roughen the motor shaft with sandpaper and wipe it with alcohol. Cover the motor's opening around the
   shaft so that no dust gets in.
4. Lay the crank gauge flat on the motor's front face, around the raised ring. Put a little epoxy **inside the
   crank's hole, not on the shaft**, and push the crank on until it touches the gauge. Air and spare
   glue leave through the side hole. Wipe it.
5. Let it set with the **shaft pointing down**, so that no glue runs into the motor. Then pull the gauge out.
6. Hold the motor and try to turn the crank with your fingers. It must not slip. If it ever does, file a flat
   on the motor shaft and turn an M2 x 3 set screw into the side hole.
7. Slide the MR52ZZ bearing onto the pin. It rests on the small raised ring and must spin freely.

### Make the shaft

Cut 78 mm of 3 mm rod and round the ends, so that they do not scratch the bearings. At one end, file a flat
**8 mm long and 0.6 mm deep**: 2.4 mm must be left. The flat for the brush head comes last, at the other end.

### Assemble

1. Push the bearings into the shaft block from the motor side, always by their outer ring: two
   bearings, then the printed spacer, then the other two, until they are flush. The spacer drives the
   front pair home. Leave the shaft's O-ring out for now.
2. Try everything once **without glue**.
3. Lay the motor in the cradle, pushed fully **back**. Put the rocker in the gap, slot towards the motor.
   Its hub has a thin raised ring that faces the bearings.
4. Slide the motor **forward** so that the bearing enters the slot. Drop in the two shims behind it, one on each
   side of the terminals. Tie the motor down through the groove under the base.
5. Smear a little grease on the faces of the bearings at both ends of the block, but keep it off the shaft. Roughen and
   degrease the shaft's flat end. Put a little epoxy deep inside the hub, on the motor side. Push the shaft in from
   the front, through the bearings and into the hub, flat against flat, until it stops. Air and spare glue leave
   through the small side hole. Stand the rig upright with the **brush end up** until it has cured, so that glue runs
   away from the bearings.
6. Slide a printed collar over the shaft from the front, with a strip of paper between it and the block. Glue it to
   the shaft and let it cure with the **brush end down**. Then pull the paper out. The shaft now cannot move in or out.
7. Put a little grease in the slot. Turn the crank by hand. It must go right round.
8. Draw a pen line across both glued joints, crank to shaft and rocker to shaft. A broken line later means
   that the glue slipped.
9. Fit the neck with M2 screws if you want to run a head. Its real key is unknown, so hold
   the head's collar still.

Wear glasses and keep fingers and hair off the drive. **Do not put it in your mouth.**

### Measure

Set the current limit to 3 A. Start at 1 V and turn it up. Film the rocker in slow motion,
or use a phone tuner app, to find the speed. **70 swings a second (70 Hz)** is the target.
For the brush cases, press a wet head on a kitchen scale. Keep this order: each step shows one
source of friction. The rig runs without the shaft's O-ring, so the brush cases read a little lower than a real
brush. The higher figures include the drag we assume for the seal and bearings.

| Case | Voltage at 70 Hz | Current | Expected on paper |
|---|---|---|---|
| Motor alone, before step 4 of the assembly, at 3.0 V | | | about 0.08 A, 6,200 rpm |
| With the drive, no brush | | | under 0.2 A |
| The same with the shaft seal: neck off, fit block with its greased O-ring and two bearings slid onto the shaft and held still | | | about 0.2 A |
| Brush at 100 g | | | 0.2 to 0.3 A |
| Brush at 150 g | | | 0.25 to 0.35 A |
| Brush at 250 g | | | 0.5 to 0.65 A, may not reach 70 Hz at 3 V |
| **Do this last:** shaft held with pliers, 3.0 V, under 1 second | | | 1.8 to 2.0 A |

Please send these numbers back. They set the firmware's stop limits and may change one
resistor on the board. If 250 g takes more than 0.9 A, the firmware would stop the brush.

**Listen for knocking**, with and without the brush, and note it. That is the open question with this drive.

Then let it run at 150 g for several hours, watching it. Measure the slot's width before and after: it is drawn
5.1 mm wide. Look at the pen lines.

Last, jam it on purpose, because that breaks things: hold the shaft with pliers for under a second at 1.5 V, then
at 3 V. Check the pen lines, the slot and the bearings again. In a handle, a joint that slips must be redesigned.

### Optional: the linkage

![The rig with the linkage](img/bench-rig.png)

The handle is still drawn with this older drive: crank, link and rocker. Try it only if the slotted rocker
knocks. It needs a second motor and shaft, because the first ones are glued. Extra parts: dowel pins 2 x 8 mm for the
rocker and 2 x 5 mm for the crank.

1. Glue the 5 mm pin into the crank so that 2.3 mm sticks out. Glue the crank to the motor as above.
2. Press the 8 mm pin into the rocker so that 2.3 mm sticks out on the motor side. Put the link on it.
3. Assemble as above. The crank pin goes into the link instead of the slot.
