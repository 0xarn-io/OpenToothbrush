# Mechanical design, v0.1

Handle, sealed ends, carrier, dock, and a cartridge for Sonicare-type heads.
Nothing has been printed, assembled or tested.

**Not here yet:** the Oral-B classic cartridge, which is now the main one. The
rest of the handle does not depend on which cartridge is fitted.

![Section through the handle](img/handle-section.png)

Left to right: shaft end, boot (red), cartridge (orange) with collar and motor,
chassis (blue) with cell and board, tail plug (orange). The grip is grey.

## Files

| Path | What it is |
|---|---|
| `params.json` | Every size, with a note on where it comes from. Edit this |
| `build.mjs` | Builds everything with SolidCraft |
| `check.mjs` | Checks fits, sizes and overhangs |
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

## How it goes together

1. Shorten the motor shaft to 6 mm. Join the 3 mm steel shaft end to it with the
   8 mm metal collar.
2. Put a 3 x 1.5 mm O-ring and the seal retainer in the cartridge, then slide the
   motor in from behind.
3. Push the chassis into the back of the cartridge and pin it with two pieces of
   1.75 mm filament. The tube keeps the pins in.
4. Fit the cell and board to the chassis. **Put insulating film between them.**
5. Fit the O-rings and slide everything into the tube from the front.
6. Slide the grip on from the rear. Two M2 x 6 screws go through grip and tube
   into the cartridge, outside its O-rings.
7. Connect the coil, push in the tail plug, and lock it with three M2 x 3 grub
   screws. They thread into the tube and press into blind dimples in the plug.
8. Stick the membrane vent into the recess in the tail cap.
9. Stretch the cast boot over the nose and the shaft.

## Printing

PETG or ASA, 0.4 mm nozzle, 0.2 mm layers. Sliced to G-code in OrcaSlicer 2.2.0
for a Bambu X1 Carbon, strength profile, generic PETG:

| Part | Time | Filament |
|---|---:|---:|
| Cartridge, nose down | 1 h 09 | 13.3 g |
| Chassis | 1 h 05 | 8.4 g |
| Tail plug | 25 min | 5.7 g |
| Grip | 1 h 34 | 19.9 g |
| Seal retainer | 1 min | 0.4 g |
| Dock, with support | 1 h 10 | 28.3 g |
| Dock lid | 10 min | 6.2 g |
| Mould core and cup, once | 33 min | 13.2 g |
| Gauge pins, once | 20 min | 6.0 g |

- Only the dock was sliced with support, inside its base. No sealing face needs
  any. The cartridge has a 2 mm ledge behind the boot seat and the chassis has
  bridges up to 15 mm. They sliced without support but have not been printed.
- Coat or smooth the O-ring grooves and the whole outside of the tail plug. Its
  1.2 mm floor is the only wall in front of the coil.
- Round the tube ends and deburr its screw holes, because the O-rings slide past
  them.

## Checked in CAD

- No unintended overlap in the handle, dock, mould or gauges.
- The same checks pass with a 22 mm bore tube, a 3.2 mm shaft and a 45 mm motor.
- O-rings: 1.5 mm section in a 1.2 mm gap, 20% squeeze.
- Body length without the shaft: 154.3 mm. The brief estimated 130 mm. The metal
  collar adds 6 mm and the vent 7 mm. The boot seat, contacts and tail take the rest.

## Assumed or unresolved

| Item | State |
|---|---|
| Sonicare shaft: 3.0 mm, 2.2 mm flats, 22 mm long | Draft, low confidence. See [head interface](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-35dtca/docs/03-head-interface.md) |
| Head locking | **No detent is modelled**, because none is documented. A head may pull off |
| Motor shaft: 4 mm | From a similar motor, not the one chosen |
| Motor body: 16 x 40 mm | Listed size. It needs tape or adhesive so it cannot turn in its sleeve |
| Slim neck under the head: 6 mm diameter, 7 mm long | Follows the draft 8.4 mm collar size |
| Boot shape and stiffness | Guess. Test it first |
| Coils: 16 mm receiver, 30 mm transmitter | Limits set by the space, not by a chosen part |
| Button magnet: 3 x 1 mm | Depends on the Hall sensor and needs a bench test |
| **Cell gas release** | The tail cap has a recess for an 8 mm adhesive waterproof membrane vent over a 2.5 mm hole. This equalises pressure. **Whether it can relieve a failing cell fast enough is not calculated or tested**, so never charge unattended |
| Strength, drop, sealing, noise | Not analysed |

The gap between the shaft O-ring and the boot is closed, not drained as the
brief suggested. A drain hole would let water past the boot during immersion and
leave only the inner O-ring.

## Gauge pins

Nine pins for finding a Sonicare-type head's real socket. Holes nearest the pin
count the diameter: 2.9, 3.0, 3.1 mm. Holes at the far end count the flats: 2.1,
2.2, 2.3 mm. Measure each pin after printing and trust that number.
