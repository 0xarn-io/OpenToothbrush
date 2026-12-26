# Build guide, v0.1

One path from an empty table to a sealed, tested handle for Oral-B classic heads: the [handle with a display and a touch surface](plus.md).
**Nobody has followed it yet.** Expect to correct it as you go.

> ## Circuit boards: read before ordering
> **Do not order the main board or the touch board yet.** Neither has been reviewed, and nobody has built one.
>
> You can do steps 1 to 6 without any board.

> **Do not put this in your mouth, and never charge it unattended.** The
> [safety plan](../docs/04-safety-and-waterproofing.md)
> has the stop rules and every test. This guide says when to run each stage.

![The handle](img/plus-angle.png)

![Cut open, with the names of the parts](img/plus-section.png)

**Start with the [first print](first-print.md)**: one plate that covers step 1 and runs the Oral-B drive on the bench, with no electronics.

## Order of work

| Step | What | Needs boards? | Stop if |
|---|---|---|---|
| 1 | Measure a real head | No | No gauge pin fits |
| 2 | Buy the parts | No | |
| 3 | Measure the parts and rebuild the model | No | `check.mjs` fails |
| 4 | Print | No | |
| 5 | Make the shaft and the force strip, cast the boot | No | The boot has a bubble or tear |
| 6 | Build the drive and glue the window; **test stages 1 and 2** with a dummy cell | No | Water gets in |
| 7 | Boards; **test stage 3** on a bench supply | **Yes** | Any fault test fails |
| 8 | Final assembly; **test stages 4 and 5** | Yes | Anything gets hot, wet or loose |

## 1. Measure a real head

1. Print `stl/gauge-a.stl`. It holds five pins from 2.4 to 3.2 mm in 0.2 mm steps.
   One hole is the smallest and five holes the largest.
2. Measure each pin with a caliper, then find the largest that slides into an
   Oral-B classic head without force.
3. Put the measured size in `ob_shaft_d` in `mechanical/params.json`. Look at how
   the head keys onto the original handle's neck. **That key is not modelled**, so
   `Neck A` will probably need redrawing.

## 2. Buy

- Everything except the boards' parts: [parts list](../docs/05-bill-of-materials.md).
- Boards' parts: [main board](electronics/handle-plus/bom.csv) and [touch board](electronics/touch/bom.csv). Read the
  box above first.
- The cell must be a **button-top 14500 LiFePO4, 3.2 V**. Not an ordinary 3.7 V one.

## 3. Measure, then rebuild

| Measure | Set in `params.json`, unless another file is named |
|---|---|
| Motor body width, thickness, length | `m130_w`, `m130_t`, `m130_len` in `params-plus.json` |
| Motor's raised ring around the shaft, width and height | `m130_front_d` in `params-plus.json`. Height at most 1.7 mm |
| End of the motor's shaft, from the front face | `m130_shaft` in `params-plus.json` is 9.4 mm. File a longer shaft shorter, with the opening around it covered |
| Display module: width, length of its board, thickness | `oled_w`, `oled_l`, `oled_t` in `params-plus.json`. **It has only 0.2 to 0.3 mm to spare.** For more than 19 mm width, `win_x` and the shape must grow too |
| Thermistor bead | `ntc_t` in `params-plus.json` |
| Parts on the back of the display module, height | At most about 1.5 mm. Check this on a real module before ordering boards |
| Bearing outside diameter, and the length of two together | `bush_od`, `bush_l` |

```bash
cd hardware/mechanical
node build.mjs && node check.mjs
```

## 4. Print

1. Print the test cup first and check the window joint with water.
2. Do the gear test below.
3. Then print the [parts of the handle](plus.md#printing).

### Try the gears first

Print `test-ring`, the three `gear-cup` parts and `slip-arm` in Tough 1500.

1. Cut the pinion to 3 mm and push it onto the motor's shaft, until 0.3 mm is left between it and the raised ring around the shaft. **Do not glue it.**
2. Put a cup on the motor's front, over the raised ring, and lay the test ring in it, around the pinion.
3. Turn it by hand, then run the motor slowly at about 1 V. Start with **two notches**, the planned distance. One notch is 0.1 mm closer, three notches 0.1 mm wider.

If it turns freely in cup two, print `ring-gear`. If it runs only in another cup, or binds, stop and tell us: the tooth shape or the distance must change. The cup rubs on
the ring, so use a little grease and keep it short.

**Slip test.** The pinion must slip when the drive jams, and hold in normal use. Clamp `slip-arm` on the pinion with an M2 screw, and hold the end of the motor's shaft with pliers.
Hang a weight on a thread from the small hole, 50 mm from the shaft, with the arm level. **It should hold 20 g and slip before 50 g.** If it grips harder, open the
pinion's hole a little with a 2.0 mm drill turned by hand. If it slips too early, use another pinion.

## 5. Make the shaft, the force strip and the boot

**Shaft.** 3 mm stainless rod, cut to 82.8 mm. File a flat 8 mm long and 0.6 mm deep at the rear end, for the rocker. The flat for the
brush head, the first 12 mm at the front, comes last, in step 6.

**Force strip.** Aluminium flat bar, 10 x 2 mm, cut to 21 mm. Glue the strain gauge on its upper side. It starts 5.8 mm from the front end
and ends 15 mm from it.

**Boot.** Mix food- or skin-grade platinum silicone. Fill `mould-a-cup`, press in
`mould-a-core`, and let it cure. Test a drop on a scrap of the same print first,
because some plastics stop it curing. Make several and look for bubbles.

## 6. Build the drive and close a dummy

This follows the drawing. Nobody has tried the order yet, so first put everything together **without glue**.

1. Glue a 2 x 6 mm dowel pin into the off-centre hole of `slot-crank-plus`, so that 2.8 mm sticks out of its flat face. Let it set, then slide an MR52ZZ ball bearing onto it.
   Push two more MR52ZZ into the plate in the middle of the motor holder. Then lay the ring gear in the rear pocket, open side to the motor, and push the **hardened** 2 x 14 mm dowel
   pin from the front through both bearings and about 4 mm further back than its final place. **It only goes in before the force strip and the bearing block.**
2. Push two **MR63ZZ ball bearings** into the bearing block. Push the force strip into the block's slot and glue it.
3. Glue the front 5.5 mm of the strip into the motor holder, from behind. The rest must move freely.
4. **Gears and crank,** first without glue:
   - Lay the crank, with its bearing already in the rocker's slot, into the front pocket. Push the pin forward again, until it is level with the crank's face.
   - Slide the brush shaft in as in the next point.
   - Turn it by hand. If it runs well, repeat both points with very little epoxy in ring gear, crank and rocker. **Keep glue out of the bearings.** The ring gear must
     run true, so turn it and watch its edge while the glue sets.
5. Push two more bearings into the motor holder from the front. Slide the shaft in from the front, through these bearings, the shaft stop and the
   bearing block. Glue the rocker on behind the block, flat against flat, and the stop in front of it. Keep glue out of the bearings.
6. Put a greased 3 x 1 mm O-ring into the seal bush, and glue the bush into the front.
7. **Motor.** Use the pinion that passed the [slip test](#try-the-gears-first), 0.3 mm from the raised ring. **Do not glue it.** Solder a 100 nF ceramic capacitor across the
   motor's two terminals, and two wires of about 50 mm. Bend the holder's arm down about 1.5 mm, lower the motor in,
   and let the arm close. The raised ring on its front centres it. Turn the pinion by hand. The drive must go right round.
8. Turn an M2 screw into the hole above the bearing block until it touches, then back an eighth of a turn. It stops the strip when someone presses too hard.
9. Find both ends of the swing. File the head flat so that it faces the way your head needs **at the middle of the swing**.
10. Stick the vent patch on the front face. Pull the boot over the shaft and clamp its flange under the neck with four M2 screws. Check that the
   drain slots are open.
11. Glue the window into the body. For this test, also close the hole for the coil's wires with epoxy, and let it cure.

**Now run [test stage 1](../docs/04-safety-and-waterproofing.md#stage-1-parts-alone-no-cell).**
Then grease the two 23 x 1.5 mm O-rings, close a body with a dummy cell weight and no electronics, and run
**[test stage 2](../docs/04-safety-and-waterproofing.md#stage-2-sealed-handle-dummy-cell-no-electronics).**
Look at the **window joint and the coil's wire hole** as well as the O-rings.

This test body stays closed. The real one is glued in step 8, so print two.

### Sonicare-type heads

**Cartridge B does not fit this handle yet.** Its drawings are in [mechanical](mechanical/README.md).

## 7. Boards

1. **Wait** until someone has reviewed the [main board](electronics/handle-plus/ORDER.md) and the [touch board](electronics/touch/ORDER.md). Order the
   touch board assembled, because its chip has its contacts underneath.
2. Follow the [first power-up procedure](../firmware/bring-up.md) from start to end, including loading the firmware. A current-limited
   supply, **no cell**.
3. Join the touch board to J11 with six thin wires, about 35 mm long. **The pads are not in the same order on both boards.** Go by the printed names.
   Then cover its parts side with thin polyimide tape. It slides in lying on the main board, with the cell already fitted.
4. Try the touch board behind a piece of the window, dry, wet and with foam.
5. Solder the coil to J6 for a bench test on your charging pad, with a load and **no cell**. The receiver's voltage must never pass 6.5 V.
   Do the coin test in the safety plan.

**Now run [test stage 3](../docs/04-safety-and-waterproofing.md#stage-3-electronics-on-the-bench-supply-instead-of-a-cell).**
Do not fit a cell until it passes.

## 8. Close the handle

Everything slides in from the head end. The display and the window come last, through the window's opening. The movements fit in the model, with
little room to spare. **Try them first with an unglued body and no cell.**

1. Fit the cell contacts in the chassis, the spring at the rear. Solder the front one to CELL+ and
   the rear one to CELL-. **Keep the CELL+ wire short and insulate all of it.** It comes before the fuse.
2. Put the charger's thermistor (**MF52A103F3950, C13879**, no other) in its pocket at the side of the cell, wires
   forward, and the soft plug behind it. It must touch the cell. Solder its wires to the board's two NTC pads.
3. Join chassis and motor holder with one M2 x 5 screw from below.
4. Slide in the board. **The insulating film between it and the cell is mandatory**, at least 0.1 mm thick. The cell's metal can is its
   negative side.
5. Solder the motor's two wires and the gauge's four thin wires to the pads at the board's head end. Leave the gauge's wires about 90 mm long and fold them beside the
   board, so that the holder can come out later. Twist the motor's wires together, and the gauge's wires together as a second bundle. Lead both away from the antenna, at least
   5 mm from it, and never fold spare wire over it. Solder two 60 mm wires to J6 for the coil, and four 80 mm wires to J9 for the display.
6. Fit the cell with its button at the + mark.
7. Check that the tape covers all parts of the touch board. Keep every wire away from U9 and U5: there is only about 0.65 mm above them.
   Lay the touch board flat on the main board, pads up and about 5 mm further forward than its final place. Grease the O-rings. Slide everything into the body together. Guide the
   coil's wires out through the hole at the tail, and the display's wires out through the window's opening. Do not use force.
8. Fix the motor holder with two M2 screws from the sides.
9. Lift the touch board from outside, for example with a piece of tape, push it back into its recess, and glue it under the edge of the body.
10. Solder the display outside the body and check that it lights up and that touch works. Slide its rear end under the touch board, then lower the front end. Fix it with
    thin tape.
11. Glue in the window. No air may stay between it and the touch board.
12. Solder the coil to its wires in the groove at the back of the body. Lay it in its pocket, **shield side towards the cell**. Fill hole, groove and pocket with epoxy, flush with the body.
13. Repeat **[test stage 2](../docs/04-safety-and-waterproofing.md#stage-2-sealed-handle-dummy-cell-no-electronics)** on this handle before charging it, because window and wire hole were glued anew.
14. Push on the grip.
15. **Lay the handle on the charging pad once**, and watch it. The protection chip may keep a
    new cell switched off until it first sees a charger.

**Now run [test stage 4](../docs/04-safety-and-waterproofing.md#stage-4-real-cell),
then [stage 5](../docs/04-safety-and-waterproofing.md#stage-5-before-first-mouth-use).**
Stay with it whenever it charges.

If every stage passes on this same handle, it is a tested prototype. It is not a
certified product.
