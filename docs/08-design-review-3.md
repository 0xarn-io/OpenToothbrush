# Design review, round 3: the fixes

Reviewed 2026-12-25. This checks only what changed since [round 2](07-design-review-2.md).

| Work | Version |
|---|---|
| Boards, case and build guide | `6cecbbb`, project-thread-ra7lg4 |
| Firmware | `1fa9f17`, project-thread-5iunv0 |

## Verdict

**Handle board: ready to order as five bare boards for bench prototypes.** R4 had to change first (H7), and that is [now done](#addendum-the-h7-fix). Do not pay for factory assembly until a motor has been measured, because R4 may change again.

**Dock board: do not order.** Its main chip still has no confirmed source (H5). Use a [bought charger](#charger-for-the-first-prototype) for the first prototype.

These are paper checks. No board has been made or measured.

## New finding

**H7. A jammed cartridge A motor may not be stopped.** *(board, firmware)*
This comes from our own round 2 advice on M9, which was incomplete. The firmware now divides the averaged current by its own duty cycle. That is right until the motor driver starts limiting. The driver then switches the motor off by itself, no current passes the shunt during those pauses, and the firmware does not know about them. It reads too low.

We simulated a jammed motor at 93% duty. We covered 3.0 and 3.3 V, 0.15 to 1 mH, both ways the driver may let the current fall, and three chopping frequencies:

| Motor winding | Driver limits at 1.33 A, its lowest | At 1.67 A, typical | At 2.0 A |
|---|---:|---:|---:|
| 1.0 ohm | reads 0.61 to 0.88 A | 0.89 to 1.33 A | 1.41 to 1.88 A |
| 1.2 ohm | 0.67 to 0.98 A | 1.08 to 1.50 A | 1.73 to 1.98 A |
| 1.4 ohm | 0.67 to 1.08 A | 1.20 to 1.61 A | 1.61 to 1.77 A |
| 2.0 ohm | 1.07 to 1.31 A | 1.19 to 1.31 A | 1.19 to 1.31 A |

The stall stop needs more than 0.9 A. Cartridge A's winding is estimated at 1.2 to 1.5 ohm, so on an unlucky driver chip the motor could stay jammed at 1.0 to 1.3 A until the session ends. Fuse F1 would not trip at that current.

*Suggested:* change R4 from 0.12 to **0.082 ohm**, in the same 1206 size, and set `CFG_SHUNT_MOHM` to 82. The driver then limits at 1.95 to 2.9 A, above cartridge A's estimated stall current of about 1.9 A, so the reading stays true. A smaller C7 does **not** fix this; we simulated that too. Then hold the shaft of a real motor and check that it stops within 0.5 s, at both a full and a nearly empty cell. The cell protection may trip from 2.1 A in the worst case, which is safe. *Corrected: it should then recover by itself, not on the dock.*

## Addendum: the H7 fix

Checked on boards `42d864c` and firmware `372e8b7`. **Confirmed on paper and in simulation. Not tested on a motor.**

- **Board:** R4 is 0.080 ohm, LCSC C2924519, because 0.082 ohm was not in stock. It is the only circuit change. KiCad is still clean, and the copper, mask and drill files match a fresh export. The part had 2,890 in stock.
- **Driver limit:** now 2.0 to 3.0 A.
- **Firmware:** the shunt value is 80, matching the board. A new test jams a motor of 0.8 to 2.0 ohm across the driver's whole range, both while running and before the start. It stops every time.
- **Our own simulation:** with a 1.0 to 1.4 ohm winding, a jammed motor now reads at least 1.36 A. The stall stop needs 0.9 A. The lowest reading, for an unlikely 0.6 ohm motor, was 1.01 A.
- **Cell protection:** in a hard jam it may cut the power before the firmware acts. Its datasheet says it recovers by itself once the load is gone. The firmware thread added a test that the motor then stays off until a new press. We read that test but did not run it, because it needs a chip emulator.

*Still to do on the bench:* hold a real motor's shaft at a full and a nearly empty cell, and check that it stops within 0.5 s and starts again off the dock.

L12, L13 and L14 are also done. The printed charger ring has not been tried with a real charger.

## Round 2 findings, checked again

| Finding | Result |
|---|---|
| H5 dock chip | **Open.** Correctly marked as not orderable |
| H6 false button press | **Fixed.** With the real `hall.c`, cell drops up to 0.6 V gave no false press, and every 82 mV press was seen |
| M8 unfused cell voltage | **Fixed.** The pad is beside F1, the net is on the top layer only, with no vias |
| M9 current reading | Fixed for normal running. Wrong while the driver limits; solved by the [H7 fix](#addendum-the-h7-fix) |
| M10 hard limit | Set to 1.2 A. It had the same weakness, solved by the [H7 fix](#addendum-the-h7-fix) |
| M11 ADC trigger | **Fixed.** Channel 2 now, also in the code that turns the motor off |
| M12 receiver start-up | **Partly fixed.** The 10k resistor is fitted. The rest does not fit and can be wired by hand |
| M13 dock temperature | **Fixed on paper.** The thermal switch has no DC rating from its maker, and its metal case may heat beside the coil. Test both |
| L7, L8, L9, L10, L11 | **Fixed** |

Also checked on the handle board:

- KiCad finds no electrical errors, unrouted nets or schematic mismatches. One known silkscreen warning remains.
- Compared with round 2, only the 10 µF capacitors and the new R30 changed in the circuit.
- The board's gerber files are identical to a fresh export, and all 74 part positions match the layout. Part rotations are not checked.
- The firmware's pins match the board's pin table. Its PC tests pass.

## Small things left

| # | Finding | Owner |
|---|---|---|
| L12 | The board README says the firmware stops at 1.25 A. The firmware uses 1.2 A | Board |
| L13 | The board README and build guide say not to order any board. Separate the two boards once R4 is changed | Board, CAD |
| L14 | The build guide needs a small printed ring to centre the handle on a bought charger | CAD |

## Charger for the first prototype

**[IKEA LIVBOJ](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/), €4.99 with VAT**, sold in Spain. Listed as in stock on 2026-12-25.

| Question | Answer |
|---|---|
| Metal detection | The [manual](https://www.ikea.com/es/es/manuals/livboj-cargador-inalambrico-blanco__AA-2342324-3-2.pdf) says it is certified to Qi 1.3.3 BPP. As we understand it, that standard requires foreign object detection. **The manual does not mention it by name**, only temperature and power monitoring, so the coin test still applies |
| Input and output | USB-C, 5 V, 2 A. Up to 5 W. Cable and supply are separate |
| Size | 91 mm wide, 10 mm high. It does not fit our dock |
| Coil | Size not published. If it is the common 50 mm type, we estimate about half to two thirds of the coupling our 30 mm coil would give. **It may not charge**, so test this first |
| Warning | IKEA says to charge only Qi-certified devices. Our handle is not one. Watch every charge |

Older units may carry an older certificate. Look for type E2130, E2311-C or E2311-S, the types in this manual.

Why not a bare module: [listings from €2.79](https://es.aliexpress.com/w/wholesale-modulo-transmisor-qi-5w-pcba-bobina-5v.html) give no proof of metal detection. We found no EU shop selling a module with a coil near 30 mm. Texas Instruments reports [good results with a 30 mm transmitter coil](https://www.ti.com/lit/pdf/slyt570) and says that matching coil sizes couple best. So our own dock is still the better long-term design.

**Cheapest first test:** buy the charger, the receiver coil and one handle board. With a bench load instead of a cell, measure the receiver's voltage in the centre and at 2, 4 and 6 mm to the side. The charger must never see more than 6.5 V.
