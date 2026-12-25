# Mechanical design, v0.1

One handle, two swappable cartridges, and a dock. Nothing has been printed,
assembled or tested.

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

## Files

| Path | What it is |
|---|---|
| `params.json` | Every size, with a note on where it comes from. Edit this |
| `build.mjs` | Builds everything with SolidCraft |
| `check.mjs` | Checks fits, sizes, overhangs, and cartridge A through a full motor turn |
| `design/*.sc` | SolidCraft designs, parameters included |
| `step/*.step` | Assemblies, with stand-ins for the bought parts |
| `stl/*.stl` | Printed parts, already turned to their print direction |
| `scripts/*.json` | Generated SolidCraft commands. Do not edit |

```bash
node build.mjs && node check.mjs
node build.mjs --out /some/folder --param "tube_id=22 mm" --param "groove_d=19.6 mm"
```

The board outline and positions shared with the electronics are in
[interface.md](../interface.md).

## First step: measure the tube

Measure the bore in two directions at both ends. Put the result in `tube_id`, set
`groove_d` to 2.4 mm less, and rebuild. A bore 0.3 mm larger than modelled halves
the O-ring squeeze, and one 0.3 mm smaller leaves the plugs no clearance.

## Cartridge A assembly, Oral-B classic

1. Cut a 3 mm stainless shaft. File the tip to the measured head. Cut the groove
   for a 2.3 mm E-clip and drill the 1 mm cross-pin hole.
2. Press a 3 x 4.5 x 3 mm plain bush into each end of the shaft bore. Put a greased
   3 x 1 mm O-ring in front of the front bush.
3. Push the shaft in from the front until the E-clip meets the face. Fit the
   rocker behind it and drive in the 1 mm steel cross-pin. The clip and the pinned
   rocker hold the shaft both ways without relying on friction.
4. **Measure the throw of the bought crank.** The model assumes 1.2 mm. If it
   differs, change `crank_r` and `rocker_r`, then run the checks.
5. Fit crank, link and 2 mm steel pins. Slide the motor in from the open side.
   The motor's wires must not reach the linkage.
6. Pull the cast boot over the shaft and clamp its flange under the neck with
   three M2 screws. Drain slots at the neck's foot let you rinse around the boot.
7. Solder a **10 kohm 1%** resistor between ID and GND in the cartridge's plug.

## Cartridge B assembly, Sonicare-type

1. Shorten the motor shaft to 6 mm. Join the 3 mm steel shaft end to it with the
   8 mm metal collar.
2. Put a 3 x 1.5 mm O-ring and the seal retainer in the cartridge. Slide the motor
   in from behind, then the motor spacer.
3. Stretch the cast boot over the nose and the shaft.
4. Solder a **3.3 kohm 1%** resistor between ID and GND in the cartridge's plug.

## Handle assembly, same for both

1. Push the chassis into the back of the cartridge and pin it with two pieces of
   1.75 mm filament. The tube keeps the pins in.
2. Tape the two thermistors to the middle of the cell. Fit the cell and board. **Put insulating film between them.** Use a button-top
   14500 cell with its button at the + mark. A guard ring keeps a reversed cell off
   the front contact. A flat-top cell will not make contact either.
3. Fit the O-rings and slide everything into the tube from the front.
4. Glue the button magnet into the grip, **north pole facing the board**, and cover it with epoxy to the rim, so it
   cannot come loose. Slide the grip on from the rear. Two M2 x 6 screws go through
   grip and tube into the cartridge, outside its O-rings.
5. Connect the coil and push in the tail plug. Lock it with three M2 x 3 grub
   screws. They thread into the tube and press into blind dimples in the plug.
   Glue behind the coil must stay under 0.5 mm, or it blocks the vent hole.
6. Stick the membrane vent into the recess in the tail cap.

## Dock assembly

1. Trim the USB socket tabs flush with the back of the board. The pocket has no
   room for them.
2. Glue the coil against the floor of the cup, ferrite side down, and solder it to
   the two pads.
3. Lay the board in its pocket with the parts facing down and the socket in its
   opening. Test it, then cover the board with potting compound, keeping it out of
   the socket.
4. Screw on the lid with three M2 screws.

## Printing

PETG or ASA, 0.4 mm nozzle, 0.2 mm layers. Sliced to G-code in OrcaSlicer 2.2.0
for a Bambu X1 Carbon, strength profile, generic PETG:

| Part | Time | Filament |
|---|---:|---:|
| Cartridge A, with support | 1 h 12 | 13.7 g |
| Neck A | 8 min | 2.1 g |
| Rocker and link | 3 min | 0.9 g |
| Cartridge B | 1 h 17 | 14.4 g |
| Seal retainer and motor spacer | 8 min | 1.5 g |
| Chassis | 1 h 05 | 8.4 g |
| Tail plug | 25 min | 5.7 g |
| Grip | 1 h 42 | 21.5 g |
| Dock, with support | 1 h 10 | 28.3 g |
| Dock lid | 10 min | 6.2 g |
| Mould A core and cup, once | 27 min | 10.0 g |
| Mould B core and cup, once | 33 min | 13.2 g |
| Gauge pins A, once | 10 min | 3.3 g |
| Gauge pins B, once | 21 min | 6.0 g |

- Cartridge A needs support under its rear ring, inside the motor window. No
  sealing face on either cartridge needs support.
- The rocker and link carry the whole load and are small. Print them solid. Nylon
  is a better choice than PETG if you have it.
- Coat or smooth the O-ring grooves and the whole outside of the tail plug. Its
  1.2 mm floor is the only wall in front of the coil.
- Round the tube ends and deburr its screw holes, because the O-rings slide past
  them.

## Checked in CAD

- No unintended overlap in either handle, the dock, moulds or gauges.
- Cartridge A's linkage is clear at 24 crank positions, every 15 degrees. Its
  swing is 48.7 degrees in CAD and 48.8 by separate calculation.
- The same checks pass with a 22 mm bore tube, a 3.2 mm shaft with a 45 mm motor,
  a 1.0 mm crank, and a 3.0 mm Oral-B tip.
- Every printed part is a closed mesh and slices.
- O-rings: 1.5 mm section in a 1.2 mm gap, 20% squeeze.
- Tube with both ends is 155 mm. The brief estimated 130 mm. Cartridge A's neck
  adds 13 mm. The tube is 143 mm for both cartridges.

## Assumed or unresolved

| Item | State |
|---|---|
| Oral-B shaft: 2.8 mm, 39 mm long, flat tip | Draft, low confidence |
| **Oral-B neck key** | The feature that stops a head turning is unknown and **not modelled**. `Neck A` is a separate small part so it can be redrawn |
| Crank throw, disc and pin sizes | Unconfirmed; measure the bought part |
| Boot A | An 8 mm silicone sleeve twists about 24 degrees each way on every stroke. Fatigue life is unknown |
| Motor A bearing | The crank loads it sideways, which it may not like. Life is unknown |
| Linkage wear, noise and strength | Not analysed. The rocker arm is only 3 mm |
| Sonicare shaft: 3.0 mm, 2.2 mm flats, 22 mm long | Draft, low confidence |
| Head locking on B | **No detent is modelled**, because none is documented. A head may pull off |
| Motor B: 16 x 40 mm, 4 mm shaft | Listed body size; shaft is from a similar motor. It needs tape or adhesive so it cannot turn |
| Boot shapes and stiffness | Guesses. Test them first |
| Coils: 16 mm receiver, 30 mm transmitter | Limits set by the space. The boards name coils that fit |
| Button magnet: 4 x 2 mm | The field at the sensor is calculated, not measured |
| **Cell gas release** | An 8 mm adhesive membrane vent sits over a 3 mm hole. No good small-quantity source for the patch was found; for prototypes cut one from ePTFE sheet, which has no rating. Gas reaches it along the board slot and the open cell bay. This equalises pressure. **Whether it can relieve a failing cell fast enough is not calculated or tested**, so never charge unattended |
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
