# Mechanical design, v0.1

> **We are building the [handle with a display and a touch surface](../plus.md)**, `handle-plus` in the files here. It has its own resin body,
> window, grip, motor holder and chassis, and its own [print list](../plus.md#printing). The pictures and the A and B handles below are the
> earlier one-button version, with a bought tube and a dock. We no longer work on those.

One handle, two swappable cartridges, and a dock. Nothing has been printed,
assembled or tested. Read the [build guide](../build-guide.md) before
ordering any circuit board.

![The brush on its dock, with a plain stand-in for the head](../img/on-dock.png)

| Cartridge | Heads | How it moves |
|---|---|---|
| **A, the main one** | Oral-B classic, round | A small DC motor turns a crank that rocks an offset shaft, about 49 degrees end to end |
| B | Sonicare-type | A sonic motor drives the shaft directly |

Head sizes are low-confidence drafts from [head interface](../../docs/03-head-interface.md).
Print the gauge pins and measure a real head before anything else.

![Section through the handle with cartridge A](img/section-a.png)

![Section through the handle with cartridge B](img/section-b.png)

Left to right: shaft, boot (red), cartridge (orange) and motor, chassis (blue)
with cell and board (green), tail plug (orange). The grip is grey.

Another sonic brand needs only a new front, shaft end and boot for cartridge B. The
space every cartridge must fit is in [interface.md](../interface.md#cartridge-space).

## Files

| Path | What it is |
|---|---|
| `params.json` | Every size, with a note on where it comes from. Edit this |
| `build.mjs` | Builds everything with SolidCraft |
| `dfm.mjs` | Checks each printed part for overhangs, bridges and thin walls |
| `check.mjs` | Checks fits, sizes, overhangs, and cartridge A through a full motor turn |
| `params-plus.json` | Extra sizes for the [handle we are building](../plus.md) |
| `shape.json` | Its outside, as a row of cross-sections |
| `ring-22t.json` | Tooth outline of its ring gear, for a bought 9-tooth pinion. Calculated, not measured |
| `drive-check.mjs` | Calculates the crank drive's forces, current and wear. Results in [drive-check.md](drive-check.md) |
| `pictures.mjs` | Draws the pictures in `hardware/img` and the sections above |
| `design/*.sc` | SolidCraft designs, parameters included |
| `step/*.step` | Assemblies, with stand-ins for the bought parts |
| `stl/*.stl` | Printed parts, already turned to their print direction |
| `scripts/*.json` | Generated SolidCraft commands. Do not edit |

```bash
node build.mjs && node check.mjs && node dfm.mjs
node build.mjs --out /some/folder --param "tube_id=22 mm" --param "groove_d=19.6 mm"
```

The board outline and positions shared with the electronics are in
[interface.md](../interface.md).

## Assembly

Follow the [build guide](../build-guide.md).

## Printing

PETG or ASA, 0.4 mm nozzle, 0.2 mm layers. Sliced to G-code in OrcaSlicer 2.2.0
for a Bambu X1 Carbon, strength profile, generic PETG:

| Part | Time | Filament |
|---|---:|---:|
| **[First print](../first-print.md)**: gauges, fit block and bench rig on one plate | Not worked out yet | |
| Cartridge A | 57 min | 9.1 g |
| Two motor shims | 4 min | 1.1 g |
| Crank, for tests | 4 min | 0.7 g |
| Bearing spacer | 1 min | 0.4 g |
| Neck A | 8 min | 2.1 g |
| Rocker and link | 3 min | 0.9 g |
| Cartridge B, motor bay | 1 h 17 | 13.6 g |
| Front B | 10 min | 2.3 g |
| Seal retainer and motor spacer | 12 min | 1.7 g |
| Chassis, lying on its flat side | 22 min | 8.4 g |
| Tail plug | 27 min | 6.3 g |
| Grip | 1 h 44 | 22.0 g |
| Dock, with support | 1 h 14 | 30.5 g |
| Charger ring, for a bought charger | 1 h 10 | 29.5 g |
| Dock lid | 10 min | 6.2 g |
| Mould A core and cup, once | 27 min | 10.0 g |
| Mould B core and cup, once | 33 min | 13.2 g |
| Gauge pins A, once | 10 min | 3.3 g |
| Gauge pins B, once | 21 min | 6.0 g |

- **Only the dock needs support.** The files are already turned the right way.
- Use a 5 mm brim on the chassis, the grip and both cartridges. They are tall or stand on
  little area.
- Put the layer seam in one line at the back, not at random. Then there is one line per
  O-ring groove to sand and coat. An untreated seam is a leak path under the ring.
- Print the crank, rocker and link solid, and only for testing. A brush you use needs
  [metal ones](drive-check.md).
- Coat or smooth the O-ring grooves and the whole outside of the tail plug. Its
  1.2 mm floor is the only wall in front of the coil.
- Round the tube ends and deburr its screw holes, because the O-rings slide past
  them.

## Made easy to print

A check of every part on 2026-12-25 found four things that would have printed badly. All are
changed in the design:

| Problem | Change |
|---|---|
| The chassis, printed standing, had a ring starting in mid-air and a 5 mm ledge | It now lies on a flat side, with 45 degree slopes inside. No support, a third of the time, and stronger lengthwise |
| Cartridge A needed support inside the motor window | Its rear ring is now two arms, and the motor plate has 45 degree brackets. No support, 35 % less plastic |
| Every O-ring groove had a 1 mm ledge that would sag | One side of each groove has a 0.6 mm chamfer. The ring still seals on the same groove floor and tube |
| The joint pins would have broken through the chassis' flat side | Moved from 5.8 to 5.2 mm off centre |

What remains, and why it is acceptable:

- Straight bridges up to 15 mm, in the chassis' end walls.
- **Neck A** has a 2 mm ledge where it presses the boot. Clean it flat. This part will be
  redrawn once a real neck has been measured.
- **Front B** has a 2 mm ledge under the boot's edge. The boot seals in the groove, not there.
- **Cartridge A** has 0.77 mm of plastic between the rear bearings and the inner O-ring groove. Push
  the bearings in by hand, never with force, and coat this groove.
- **Grip:** the button's round boss sags slightly underneath. This is only visible, not a fault.

## Made easy to source

| Part | Now |
|---|---|
| Shaft bearings | Four **MR63ZZ ball bearings, 3 x 6 x 2.5 mm**, a common size, also stainless as SMR63ZZ. A 3 x 6 x 5 mm bronze bush fits instead of a pair |
| Vent patch | **10 mm** instead of 8 mm. The tail is 2 mm longer for it. One [100-piece pack](https://www.aliexpress.us/item/3256808954606325.html) of this size was listed as IP67; ePTFE sheet cut to size also fits |
| Motor | **Plain FF-180SH, 2 mm shaft, about 6,200 rpm at 3 V**, instead of one sold with a crank, with a printed crank. The handle we are building uses a [130 motor](../plus.md#motor-and-gears) instead |
| Tube, O-rings, rod, E-clip, screws, magnet, cell | Already common sizes |

**Still hard:** this will change, see [Can it be built at home?](../home-build.md) As drawn, the metal crank, link and rocker must be made. `step/crank.step`, `link.step`
and `rocker.step` are ready for a machine shop. JLC's metal 3D printing [starts at 5 mm in every
direction](https://jlc3dp.com/help/article/3D-Printing-Design-Guideline) and is accurate to 0.3 mm, so
it does not suit them. The crank is an 8 mm cylinder with two 2 mm holes and an M2 thread, so a small
lathe or a drill press can make it.

**Not changed yet:** the boot still needs casting silicone, sold as a large kit. A boot cut from
3 x 5 mm silicone tube needs a new seal at the shaft's E-clip and may be much stiffer, so it waits for
the bench rig.

## Checked in CAD

- No unintended overlap in either handle, the dock, moulds or gauges. The real
  boards, with their parts, do not touch the case or the cell. The USB socket is a plain
  block of the listed size.
- Cartridge A's linkage is clear at 24 crank positions, every 15 degrees. Its
  swing is 48.7 degrees in CAD and 48.8 by separate calculation.
- The same checks pass with a 22 mm bore tube, a 3.0 mm Oral-B tip with a 33 mm motor, and
  cranks of 1.0, 1.1 and 1.4 mm with rocker arms of 3.0, 2.75 and 3.4 mm.
- **Keep the rocker arm at 3 mm or more.** At 2.5 mm its two holes touch. With a 1.0 mm crank and a
  3 mm arm the swing drops to about 39 degrees.
- Every printed part is a closed mesh and slices.
- O-rings: 1.5 mm section in a 1.2 mm gap, 20% squeeze.
- The motor space follows a [maker's drawing](https://p.globalsources.com/IMAGES/PDT/SPEC/155/K1169737155.pdf)
  of the FF-180SH: body 32.1 mm, a 1.6 mm raised ring in front and 2.1 mm terminals behind.
- With the shims out, cartridge A's motor slides back far enough to free the link, by
  0.5 mm. Before this change it could not be assembled with a crank whose pin is fixed.
- Tube with both ends is 163.3 mm. The plain motor and our crank took 3.8 mm of that. The brief estimated 130 mm. Cartridge A's neck
  adds 13 mm. The tube is 149.3 mm for both cartridges.

## Assumed or unresolved

| Item | State |
|---|---|
| Oral-B shaft: 2.8 mm, 39 mm long, flat tip | Draft, low confidence |
| **Oral-B neck key** | The feature that stops a head turning is unknown and **not modelled**. `Neck A` is a separate small part so it can be redrawn |
| Crank throw, disc and pin sizes | Unconfirmed; measure the bought part |
| Boot A | An 8 mm silicone sleeve twists about 24 degrees each way on every stroke. Fatigue life is unknown |
| Motor A bearing | The crank loads it sideways, which it may not like. Life is unknown |
| Linkage wear and strength | [Calculated](drive-check.md) with assumed wear rates. The link and rocker should be metal. Noise is not analysed |
| Sonicare shaft: 3.0 mm, 2.2 mm flats, 22 mm long | Draft, low confidence |
| Joint between motor bay B and its front | One more seal that could leak. Include it in the first leak test |
| Head locking on B | **No detent is modelled**, because none is documented. A head may pull off |
| Motor B: 16 x 40 mm, 4 mm shaft | Listed body size; shaft is from a similar motor. It needs tape or adhesive so it cannot turn |
| Boot shapes and stiffness | Guesses. Test them first |
| Coils: 16 mm receiver, 30 mm transmitter | Limits set by the space. The boards name coils that fit |
| Dock thermal switch | Its metal case sits at the coil's edge. It may warm up or upset metal detection. Bench test |
| Button magnet: 4 x 2 mm | The field at the sensor is calculated, not measured |
| **Cell gas release** | A 10 mm adhesive membrane vent sits over a 3 mm hole. For prototypes one can be cut from ePTFE sheet, which has no rating. Gas reaches it along the board slot and the open cell bay. This equalises pressure. **Whether it can relieve a failing cell fast enough is not calculated or tested**, so never charge unattended |
| **Motor sparks near the cell** | Cartridge A's brushed motor shares the sealed space with the cell, whose gas is flammable if it fails. There is no barrier. Do not run a handle that is hot, smells or was dropped |
| Drop and sealing | Not analysed |

The space between the shaft O-ring and the boot is closed, not drained as the
brief suggested. A drain hole would let water past the boot during immersion and
leave only the inner O-ring.

## Gauge pins

Set A finds an Oral-B classic head's socket, set B a Sonicare-type one. Measure
each pin after printing and trust that number, not the nominal one.

Set A has five pins from 2.4 to 3.2 mm in 0.2 mm steps. One hole is the smallest,
five holes the largest.

Set B has nine pins. Holes nearest the pin count the diameter: 2.9, 3.0, 3.1 mm.
Holes at the far end count the flats: 2.1, 2.2, 2.3 mm.
