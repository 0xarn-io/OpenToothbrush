# First print

A few plates to try before building a handle. **No circuit board, cell or charger needed.**
It tells you which head sizes fit, whether bearings and screws fit, and how much current
the Oral-B drive really takes.

Print either on a resin printer or on a filament printer. Nobody has printed any of these plates yet.

### Resin printer

These three plates fit the 200 x 125 x 235 mm of a Formlabs Form Studio 1. Print them in Tough 1500, one after the other.

| Plate | Size | On it |
|---|---|---|
| 1. [`resin-1-gear-test`](mechanical/stl/resin-1-gear-test.stl) | 147 x 18 x 6 mm | Test ring, three gear cups and slip arm. **Print this first:** the ring gears on plate 2 depend on it |
| 2. [`resin-2-bench-rig`](mechanical/stl/resin-2-bench-rig.stl) | 177 x 99 x 81 mm | Rig stand, motor holder, neck, two ring gears, bearing block, and two each of shaft stop, slotted rocker and crank |
| 3. [`resin-3-gauges`](mechanical/stl/resin-3-gauges.stl) | 178 x 81 x 8 mm | 5 + 9 gauge pins for head sizes, and a fit block for bearings, shaft seal and screws |

Let the printer's software add the supports. Keep them off teeth, bearing seats and slots. If you want to turn parts one by one, load their single files from
[`mechanical/stl`](mechanical/stl) instead. The holes were sized for filament, so try the bearings in the fit block before plate 2 if you can.

### Filament printer

[`first-print`](mechanical/stl/first-print.stl) has everything from plates 2 and 3 except the ring gears. Print it in PETG, 0.2 mm layers, on a bed of at least 175 x 195 mm. The motor
holder may need support. The gear test and the ring gears still need a resin printer.

You can do parts 1 and 2 today with a head, a caliper and two bearings. Part 3 needs the motor and the pinion.

## 1. Head sizes

Follow [step 1 of the build guide](build-guide.md#1-measure-a-real-head). For the
Sonicare-type pins, read the holes as the [mechanical notes](mechanical/README.md#gauge-pins) say.

## 2. Seals and holes

The body is printed, so test its window joint with the [test cup](plus.md#printing).

**Fit block**, dots up. One dot is the smallest hole, three the largest.
- Upper row: a 6 mm bearing should press in by hand and stay. The design uses one dot.
- Lower row: an M2 screw should cut its own thread without splitting. The design uses two dots.
- Hole without dots: the real shaft seat. Put a greased 3 x 1 mm O-ring in from the dotted
  side, then two bearings, then the 3 mm shaft. The shaft must turn with little drag.

## 3. Bench rig

![The bench rig: an open stand with the handle's own motor holder](img/bench-rig-130.png)

The rig is an open stand with the same room inside as the handle's body. The handle's **own motor holder** slides into it, with the 130 motor, the gears,
the crank and the force strip. So the rig tests the real parts. **Nobody has built it yet.**

| Buy | For |
|---|---|
| Common **130 toy motor**, round 2 mm shaft, about 15,000 rpm at 3 V without load | |
| **Pinion, 9 teeth, module 0.5, 2 mm hole** | On the motor |
| Three **MR52ZZ ball bearings, 2 x 5 x 2.5 mm**, and a few spares | Two for the gear shaft, one on the crank pin. A hard jam can dent them |
| Four **MR63ZZ ball bearings, 3 x 6 x 2.5 mm** | Brush shaft |
| Steel dowel pins, **2 x 14 mm, hardened**, and 2 x 6 mm | Gear shaft and crank pin |
| 3 mm stainless rod, and aluminium flat bar 10 x 2 mm | Brush shaft and force strip |
| M2 screws, slow epoxy, fine sandpaper, a little grease | |
| **Bench supply with an adjustable current limit** | Do not run it from a lithium cell |

Hardened pins are often sold as m6, a few thousandths of a millimetre too thick for the bearings. Sand the end lightly until the bearing slides on by hand, and never
hammer a bearing on. Epoxy in a bearing ruins it, so use very little.

1. Do the [gear test and the slip test](build-guide.md#try-the-gears-first) and print the ring gear.
2. Make the [shaft and the force strip](build-guide.md#5-make-the-shaft-the-force-strip-and-the-boot), then build the drive as in
   [points 1 to 8 of step 6](build-guide.md#6-build-the-drive-and-close-a-dummy). The strain gauge can wait. Leave out the seal bush and its O-ring at first.
3. Draw a pen line across each glued joint: ring gear to pin, crank to pin, and rocker to shaft. A broken line later means that the glue slipped.
4. Screw the stand to a plank through its four holes, with its open end level with the plank's edge. The motor holder's rim hangs over that edge.
5. Slide the holder in and fix it with the two side screws. Turn the drive by hand. It must go right round without touching the stand, as in the handle.
6. Screw the neck on if you want to run a head. Its real key is unknown, so hold the head's collar still.

Wear glasses and keep fingers and hair off the drive. **Do not put it in your mouth.**

### Measure

Set the current limit to 3 A. Start at 1 V and turn it up slowly. Film the rocker in slow motion, or use a phone tuner app, to find the speed. **70 swings a second (70 Hz)**
is the target. The motor then turns at about 10,300 rpm. For the brush cases, press a wet head on a kitchen scale. Keep this order: each step shows one source of friction.

| Case | Voltage at 70 Hz | Current |
|---|---|---|
| Motor alone, at 3.0 V: write down speed and current | | |
| With the drive, no brush | | |
| The same with the seal bush and its greased O-ring | | |
| Brush at 100 g | | |
| Brush at 150 g | | |
| Brush at 250 g | | |

We have no measured figures to compare with. Please send yours back: they set the firmware's stop limits and may change one resistor on the board. If 250 g takes more
than 0.9 A, the firmware would stop the brush.

**Write down too:**

- **Noise.** Listen for gear whine and for knocking, with and without the brush. A phone's sound meter at 30 cm is enough to compare.
- **Wobble.** Watch the ring gear's edge while it turns slowly. If it runs out of true, glue a new one.
- **Wear.** Let it run at 150 g for several hours, watching it. Look for dust from the ring gear and the pinion. Measure the rocker's slot before and after: it is drawn 5.1 mm wide.
- **Motor change.** Take the motor out and put it back once, and time it.

**Last, jam it on purpose**, because that can break it. Hold the shaft with pliers for under a second at 1.5 V, then at 3 V. The
pinion should slip on the motor's shaft, which you hear as the motor running on. Then check the pen lines, the teeth, the slot, and whether the small bearings still turn smoothly.
Do the slip test once more, because slipping can wear the pinion's hole. **A glued joint that slips must be redesigned before a handle is built.**

The earlier rig for an FF-180SH motor is still in the files as `bench-rig`, but no longer on the plate.
