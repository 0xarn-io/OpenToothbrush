# Build guide, v0.1

One path from an empty table to a sealed, tested handle with cartridge A
(Oral-B classic). Nobody has followed it yet. Expect to correct it as you go.

> ## Circuit boards: read before ordering
> **Handle board:** order only five **bare** boards, for bench tests. No factory assembly
> until a real motor has been measured, because one resistor (R4) may change again.
>
> **Dock board: do not order.** Its main chip has no confirmed source. Use a
> [bought charger](#a-bought-charger-for-the-first-prototype) first.
>
> Both were reviewed on paper only. You can do steps 1 to 6 without any board.

> **Do not put this in your mouth, and never charge it unattended.** The
> [safety plan](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md)
> has the stop rules and every test. This guide says when to run each stage.

![The brush on its dock, with a plain stand-in for the head](img/on-dock.png)

![All handle parts, named](img/exploded.png)

**Start with the [first print](first-print.md)**: one plate that covers step 1, tests the
seals and runs the Oral-B drive on the bench, with no electronics.

## Order of work

| Step | What | Needs boards? | Stop if |
|---|---|---|---|
| 1 | Measure a real head | No | No gauge pin fits |
| 2 | Buy the parts | No | |
| 3 | Measure the parts and rebuild the model | No | `check.mjs` fails |
| 4 | Print | No | |
| 5 | Cut the shaft and tube, cast the boot | No | The boot has a bubble or tear |
| 6 | Build the cartridge; **test stages 1 and 2** with a dummy cell | No | Water gets in |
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

- Everything except the boards' parts: [parts list](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/05-bill-of-materials.md).
- Boards' parts and coils: [electronics/bom.csv](electronics/bom.csv). Read the
  box above first.
- The cell must be a **button-top 14500 LiFePO4, 3.2 V**. Not an ordinary 3.7 V one.

## 3. Measure, then rebuild

| Measure | Set in `params.json` |
|---|---|
| Tube bore, two directions at both ends | `tube_id`, and `groove_d` to 2.4 mm less |
| Motor body width, thickness, length | `motor_a_w`, `motor_a_t`, `motor_a_len` |
| Motor's raised ring around the shaft, height | At most 1.6 mm, or raise `crank_gap` |
| Bearing outside diameter, and the length of two together | `bush_od`, `bush_l` |

A bore 0.3 mm larger than modelled halves the O-ring squeeze. One 0.3 mm smaller
leaves the plugs no clearance.

```bash
cd hardware/mechanical
node build.mjs && node check.mjs
```

## 4. Print

Print the parts in the [print table](mechanical/README.md#printing), in PETG or ASA.
**Only the dock needs support.** Print the chassis lying on
its flat board side. For the first prototype, print the charger
ring instead of the dock.

Smooth or coat the O-ring grooves, the whole tail plug, and the neck. The plug's
1.2 mm floor is the only wall in front of the charging coil.

## 5. Make the shaft, tube and boot

**Shaft.** 3 mm stainless rod. The lengths below are for the unchanged model and
measured from the head end.

| Feature | Position |
|---|---|
| Cut length | 73.3 mm |
| Head flat | First 12 mm. **File it last**, in step 6 |
| Groove for a 2.3 mm E-clip | 51.2 to 51.9 mm |
| 1 mm cross-pin hole | 71.5 mm |

**Tube.** 25 x 21 mm. Cut to 149.3 mm.

| Holes | Position |
|---|---|
| Two, 2.2 mm, opposite each other | 3.5 mm from the front end |
| Three, 1.6 mm, 120 degrees apart. Cut an M2 thread | 3.5 mm from the rear end |

Round both ends inside and deburr every hole, because the O-rings slide past them.
Do not use threadlocker on the tube. It can crack plastic.

**Boot.** Mix food- or skin-grade platinum silicone. Fill `mould-a-cup`, press in
`mould-a-core`, and let it cure. Test a drop on a scrap of the same print first,
because some plastics stop it curing. Make several and look for bubbles.

## 6. Build the cartridge

1. Put a greased 3 x 1 mm O-ring into its seat at the front of the shaft bore. Behind it push in, from
   the motor side and always by the outer ring: two **MR63ZZ ball bearings**, the printed bearing spacer,
   and two more bearings, until they are flush. The stainless kind, SMR63ZZ, is better here.
2. **This step is waiting for a new drive** that can be made at home, see [the review](home-build.md). As drawn, use a **metal crank, link and rocker** for a brush you will use. Printed ones wear
   ([why](mechanical/drive-check.md)). Press the 2 mm pin into the rocker and put the link on it.
3. Lay the motor with its crank in from the side or the rear, pushed fully back. Hold rocker and
   link in the gap. Clip on the E-clip and push the shaft in from the front, through the
   rocker, until the clip meets the face. Drive in the 1 mm cross-pin.
   Grease the pins, lead the crank pin into the link while sliding the motor forward, and
   put the two motor shims in behind it, one on each side of the terminals. Keep the motor wires clear of the linkage.
4. Turn the crank by hand. It must go right round without touching, and the shaft
   should swing about 49 degrees.
5. Find both ends of the swing. File the head flat so it faces the way your head
   needs **at the middle of the swing**.
6. Pull the boot over the shaft. Clamp its flange under the neck with three M2
   screws. Check that the drain slots are open.
7. Wire the motor to the 4-pin plug: pin 1 M+, pin 2 M-, pin 3 ID, pin 4 GND.
   Solder a **10 kohm 1%** resistor between pins 3 and 4.

**Now run [test stage 1](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md#stage-1-parts-alone-no-cell).**
Then close a handle with a dummy cell weight, following step 8 without the
electronics, and run
**[test stage 2](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md#stage-2-sealed-handle-dummy-cell-no-electronics).**

### Cartridge B instead, for Sonicare-type heads

1. Shorten the motor shaft to 6 mm. Join the 3 mm steel shaft end, 47.8 mm long, to it
   with the 8 mm metal collar.
2. Put a greased 10 x 1.5 mm O-ring in the groove of `front-b` and a greased 3 x 1.5 mm
   one in its centre. Screw it to the cartridge with three M2 x 8 screws. Fill the screw
   heads with silicone, so no water stays under the boot.
3. From behind, slide in the seal retainer, then the motor, then the motor spacer. Tape or
   glue the motor so it cannot turn.
4. Stretch boot B over the nose and the shaft.
5. Wire the plug as above, but with a **3.3 kohm 1%** resistor.

## 7. Boards

**Handle board only, as bare boards. Do not order the dock board.**

![The real handle board on the carrier, tube and grip removed](img/handle-board-in-case.png)

1. [Order](electronics/handle/ORDER.md) and solder the board.
2. Follow the [first power-up procedure](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-5iunv0/firmware/bring-up.md)
   from start to end, including loading the firmware. A current-limited supply, **no cell**.
3. Use a bought charger (below). **Later**, once the dock's chip has a source, build the dock:
   - Trim the USB socket tabs flush with the back of the board. The pocket has no
     room for them.
   - Glue the coil to the floor of the cup, ferrite side away from the handle.
     Solder it to the two pads.
   - Glue the thin thermistor in the open centre of the coil, against the cup floor,
     before the coil goes in. Wire it to J4 and J5.
   - Insulate the thermal switch's metal case and glue it in its pocket, touching the
     coil. Wire it to J6 and J7. Without it the dock has no power.
   - Lay the board in with its parts facing down. Test it. Then cover it with potting
     compound, keeping the USB socket clear.
   - Fit the lid with three M2 screws.

![The real dock board in its pocket, seen from below](img/dock-board-in-case.png)

The thermal switch is red. The USB socket is a simplified model.

### A bought charger for the first prototype

![The brush on a bought round charger, held by the printed ring](img/on-charger.png)

The suggestion is the [IKEA LIVBOJ](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/),
€4.99. The [third review](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/08-design-review-3.md#charger-for-the-first-prototype) has the reasons.
**Nobody has tried it with this handle, and it may not charge at all:** its coil size is
not published, and ours is only 15 mm wide.

1. Measure the charger. Set `chg_d` and `chg_h` in `params.json` if it is not 91 x 10 mm,
   and rebuild.
2. Print `stl/charger-ring.stl` and stand it over the charger, cable through the opening.
   The handle's tail rests on the charger itself.
3. Test the charger with the receiver coil and board on a bench load, **no cell**. Measure
   the receiver's voltage in the centre and 2, 4 and 6 mm to the side. It must never pass 6.5 V.
4. Do the coin test in the safety plan. The charger's manual does not promise metal detection.
5. Look through the windows before each charge: nothing may lie on the charger. IKEA says to
   charge only Qi-certified devices, and this handle is not one. Watch every charge.

**Now run [test stage 3](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md#stage-3-electronics-on-the-bench-supply-instead-of-a-cell).**
Do not fit a cell until it passes.

## 8. Close the handle

1. Push the carrier into the back of the cartridge. Pin it with two pieces of
   1.75 mm filament. The tube keeps them in.
2. Fit the cell contacts, the spring at the rear. Solder the front one to CELL+ and
   the rear one to CELL-. **Keep the CELL+ wire short and
   insulate all of it.** It comes before the fuse.
3. Glue the receiver coil to the floor of the tail plug, ferrite side away from the
   dock. The glue must stay under 0.5 mm or it blocks the vent hole.
4. Tape the two thermistors to the middle of the cell and solder each to its own pads.
5. Slide in the board. **The insulating film between it and the cell is mandatory**,
   at least 0.1 mm thick. The cell's metal can is its negative side.
6. Fit the cell with its button at the + mark. Plug in the cartridge.
7. Grease and fit the O-rings. Slide everything into the tube from the front.
8. Glue the 4 x 2 mm magnet into the grip, **north pole facing the board**. Cover it
   with epoxy to the rim. Slide on the grip from the rear and fit two M2 x 6 screws
   through grip and tube into the cartridge.
9. Plug in the coil. Push in the tail plug and lock it with three M2 x 3 grub screws.
10. Stick the vent patch into its recess.
11. **Place the handle on the charger or dock once**, and watch it. The protection chip may keep a
    new cell switched off until it first sees a charger.

![Section through the closed handle](mechanical/img/section-a.png)

**Now run [test stage 4](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md#stage-4-real-cell),
then [stage 5](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/04-safety-and-waterproofing.md#stage-5-before-first-mouth-use).**
Stay with it whenever it charges.

If every stage passes on this same handle, it is a tested prototype. It is not a
certified product.
