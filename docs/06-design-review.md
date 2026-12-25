# Design review, round 1

Reviewed 2026-12-25 against the [brief](02-design-brief.md), [head interface](03-head-interface.md) and [safety plan](04-safety-and-waterproofing.md).

| Work | Version reviewed | How |
|---|---|---|
| Case CAD | `3097bf4`, project-thread-ra7lg4 | Read the parameters, section image and interface sheet. Ran `check.mjs` on a copy: all passed |
| Firmware | `06974db`, project-thread-5iunv0 | Read the code. Built it and ran the PC tests: all passed |
| Circuit boards | **None committed yet** | Not reviewed. [Requirements](#what-the-handle-board-must-provide) are listed below |

This is a review on paper. Nothing was run on a chip or measured on a part. The register-level code was read but not checked bit by bit.

## Findings that need a change

### High: would stop it working, or weakens a safety layer

**H1. The button will read as always pressed.** *(CAD, board, firmware)*
The firmware expects a digital switch, low when a magnet is near. The brief names the UHE4913. Its datasheet gives an operate point of 2.0 to 5.0 mT and a release point of 1.2 to 4.2 mT.

| Magnet in CAD | At rest | Pressed | Needed for every UHE4913 |
|---|---:|---:|---|
| 4 x 2 mm, now | 5.4 to 6.7 mT | 8.9 to 11.2 mT | Under 1.2 at rest, over 5.0 pressed |
| 3 x 1 mm, before | 1.9 to 2.4 mT | 3.3 to 4.3 mT | Same |

These are calculated on the magnet's axis, for 1.17 to 1.32 T material. The travel is only 1.5 mm at about 8 mm distance, so no single magnet can meet both limits.

The uncommitted board library in the shared folder contains an SS39ET, which is a **linear** sensor. That would solve the threshold problem, but the firmware cannot read it, and it draws about 6 mA all the time.

*Suggested:* use the linear sensor, powered from a controller pin and read briefly about 20 times a second. The firmware learns the resting level and looks for a rise. This needs an analogue pin and a timed wake from sleep. PB2, the present button pin, has no analogue input on this chip; PB0 and PB1 do. **The three threads must agree on this before the board is drawn.**

**H2. The charger cut-off cannot be wired directly.** *(board)*
The firmware's cut-off pin gives about 3.2 V for "cut". A P-channel switch on the 5 V input needs its gate near 5 V to turn off, so a direct connection leaves it partly or fully on. Then the 5 h timer and the backup temperature limit do nothing.
*Suggested:* add a small level-shifting transistor stage, or a load switch chip. Keep "on" as the default when the pin floats, because a flat cell needs it. Test the cut-off at 5.5 V input.

**H3. One thermistor cannot serve both the charger and the controller.** *(board, CAD, firmware agrees)*
The firmware needs a 10k divider from its own bias pin. The charger needs 5.76k and 115k from its 5 V input. The interface sheet has only one pair of thermistor pads. My safety plan was unclear here and is now corrected.
*Suggested:* two separate thermistors on the cell, with two pad pairs. This is also safer, because one can fail without blinding both.

**H4. The brushed motor sparks in the same air as the cell.** *(everyone; missed in my safety plan)*
Cartridge A's motor sits in the same sealed space as the cell. If a cell vents, the gas is flammable. The motor is locked out on the dock, but a hot cell could vent during use.
*Suggested:* the firmware should refuse to run, and stop, above 50 °C instead of 55 °C, and after any temperature fault should not restart until the cell is below 45 °C. Do not start a handle that smells, is hot, or was dropped. A gas barrier between motor and cell is worth studying, but it must not block the vent path.

### Medium: likely fault or wasted build

**M1. Cartridge A will run slow under load.** *(firmware)*
The speed correction leaves out the driver's 0.28 ohm and the 0.1 ohm shunt. Calculated speed is 71 Hz unloaded, 62 Hz at 0.35 A and 57 Hz at 0.5 A. The target is 63 to 73 Hz.
*Suggested:* raise `r_comp_mohm` from 1000 to about 1400 and `boost_max_mv` to 800. That gives about 72, 67 and 64 Hz. It still undercorrects, so it should stay stable. Confirm on a bench.

**M2. A second session soon after the first is cut short.** *(firmware)*
The 3 minute guard only resets after the motor has been off for 2 s. Start again within 2 s of a full session and the guard trips after another 60 s, showing fault 9. We confirmed this by running `guard.c` alone: 120 s on, 1 s off, then a trip after 60.0 s.
*Suggested:* keep the guard, but have the app wait until 2 s have passed before it accepts a new start.

**M3. The dock-detect divider must be low resistance.** *(board)*
The firmware turns on a pull-down of 30 to 70k on that pin. With a common 100k + 100k divider the pin gets about 1.2 V, but needs 2.5 V when the cell is full. The dock would never be seen, so the motor lockout would fail too.
*Suggested:* 10k from the dock supply and 20k to ground, giving 2.7 to 3.0 V. Or turn off the internal pull-down.

**M4. The cartridge ID values exist only in the firmware.** *(CAD, board)*
They are 10k for A and 3.3k for B, to ground, with a 10k pull-up to the bias pin on the board. 33k is spare. Add them to `hardware/interface.md`, and the resistor to each cartridge's assembly steps. Use 1% parts and a connector that cannot be fitted backwards.

**M5. The neck around the boot traps water.** *(CAD)*
Neck A is a tube around the silicone sleeve, open only around the shaft. Toothpaste and water will collect there, just under the head, where nobody can clean.
*Suggested:* two drain slots at its base, or a neck that comes off without tools for rinsing.

**M6. The shaft bush in the CAD is not the one we can buy.** *(CAD)*
The CAD uses 3 x 5 x 4 mm. The [parts list](05-bill-of-materials.md) found 3 x 4.5 x 3 mm from igus. *Suggested:* set `bush_od` to 4.5 and `bush_l` to 3, or find a seller for the other size.

**M7. Tube tolerance decides both the seal and the motor fit.** *(CAD, build steps)*
The 1.2 mm O-ring gap changes from 20% squeeze to about 10% if the bore is 0.3 mm larger, and to about 30% if it is 0.3 mm smaller. At that smaller size the 20.7 mm printed plug has no clearance left.
*Suggested:* make "measure the bore in two directions at both ends" the first build step, then set `tube_id` and `groove_d` from it.

### Low: worth fixing in passing

| # | Finding | Owner |
|---|---|---|
| L1 | The red LED shares the chip's boot-mode pin, PB6/PF4-BOOT0. Wire it from the pin to ground through its resistor, as the firmware assumes. Wired to the supply, it could stop the chip from starting its program | Board |
| L2 | Pick a green LED with a forward voltage near 2 V. A 3 V type will be dim or dark on this cell | Board |
| L3 | On the dock with a temperature hold or a charging fault, the controller stays awake with charging cut, so it slowly drains the cell. Sleep after some hours | Firmware |
| L4 | Interface sheet: add the vent path, the fuse, and the rule that glue behind the coil stays under 0.5 mm | CAD |
| L5 | Six STEP files and binary designs add over 40,000 lines per change to the repository. Consider keeping only the latest exports in releases | CAD |
| L6 | The JLCPCB catalogue shows no stock of the NU1680 receiver in the board library | Board |

## What the handle board must provide

Taken from the firmware, the case and the safety plan. Check the schematic against this before routing.

| Topic | Requirement |
|---|---|
| Outline | 15.0 x 50.0 x 1.0 mm. Parts on one side, nothing exposed on the back |
| Motor | PA0 to IN1, PA1 to IN2, PA2 to nSLEEP with a pull-down. 0.1 ohm shunt on the low side to PA3 |
| Analogue | PA4 cell thermistor, PA5 cartridge ID, each with 10k to PA6, the bias pin |
| Charger | PA7 to CHRG, PB0 to DONE, PF0 to the input cut-off (H2). RISET 6.09k. TEMP divider 5.76k and 115k with its **own** thermistor (H3) |
| Dock | PB1 through 10k and 20k, taken before the cut-off switch (M3) |
| Button | Undecided (H1). It may move pins |
| Lights | PB3 green, PB6 red, both to ground (L1) |
| Protection | HY2112-**BB** with FS8205A, fuse of about 1.5 A hold at the cell contact |
| Receiver | Output set to 5 V, never above 6 V. The NU1680 is programmable from 3.5 to 9 V, so its setting must be fixed in hardware |
| Test points | Supply, ground, SWDIO, SWCLK, reset, motor, cell |

## What agrees

- Board outline, position and cell gap match between the case and the interface sheet.
- Every pin the firmware uses exists on the 20-pin PY32F002A package.
- Cartridge letters now match everywhere: A is Oral-B classic, B is Sonicare-type.
- Cartridge A's linkage follows the brief. It clears at 24 crank angles and swings 48.7 degrees.
- The shaft is held by a clip and a cross-pin, the boot has its 8 mm sleeve, the magnet is potted and the vent hole is 3 mm, all as the safety plan asks.
- The firmware has the 5 h limit, the thermistor open and short checks, the stall stop and the motor lockout on the dock. Charging limits of 2 to 43 °C sit just outside the charger's 3 to 42 °C, as a backup should.

## Next round

Review the handle and dock boards when they are committed, and re-check H1 to H4 first.
