# Ordering the touch board

**Do not order this board yet.** The files are ready so that they can be reviewed. Nobody has built it, and touch through the window has not been
tested. When it is reviewed, start with a few boards for bench tests only.

**Order it assembled.** The chip's contacts are underneath it, 0.4 mm apart, so it cannot be soldered with an iron.

![Both sides](../../img/plus-touch-board.png)

## Board

Upload [`fab/touch-gerbers.zip`](fab/touch-gerbers.zip) and choose:

| Option | Value |
|---|---|
| Size, layers | 19 x 24.4 mm, **2 layers**. Such a small board may need the factory's own panel for assembly |
| Thickness | **0.8 mm** |
| Copper | 1 oz |
| Smallest via | 0.3 mm hole, 0.5 mm pad |
| Smallest track and gap | 0.13 mm |
| Finish | ENIG (gold), flat for the small chip |
| Order number on the board | **Removed.** Printing over the pads makes the glued side uneven |

## Assembly

Upload [`fab/bom.csv`](fab/bom.csv) and [`fab/cpl.csv`](fab/cpl.csv): 9 parts of 5 kinds, all on one side. There are no fiducial marks.

- **U1:** compare pin 1 in the factory's preview with [`fab/assembly.png`](fab/assembly.png). It is at the corner nearest R1.
- U1 is the **MTCH2120-V/REB**, LCSC C45606479. We saw 151 in stock on 2026-12-25.

## Soldered by hand afterwards

Six wires to J11 on the [main board](../handle-plus/ORDER.md). The names are printed on the parts side, one list at each edge, in the same order as the pads
below it. With the head end up: SDA, INT, RST at the left edge and SCL, 3V3, GND at the right edge. **The main board has them in another order, so go by the names.**

## For the reviewer

The layout was made by a script, not by a person.

- **Shield:** a 0.7 mm ring around the pads, copper between the lower pad and the parts, and a mesh behind all pads. All of it is on the chip's shield output. The ring has one
  0.6 mm break, at the chip end.
- Ground, 3.3 V, the I2C lines, INT and RST stay at least 1 mm from every pad, on both sides.
- **Four pad lines pass behind other pads.** Up, left, right and middle pass behind the lower pad. Up also passes behind the left pad, and right behind the middle pad. Touching one pad may
  show a little on another.
- The pull-ups for SCL, SDA, INT and RST are on the main board.

## For the firmware

Two points from the maker's list of known faults: do not use the setting REBURST_NONE together with low-power mode, because touch then fails on waking. Do not use the CRC check
when a GPIO is an input.

## Checked

On 2026-12-25: KiCad finds no errors, no open connections and no difference between circuit and board. One warning remains in the circuit: the unused pin GPIO12 is tied to ground on purpose.
Parts list and placement list name the same 9 parts, and each has an LCSC code.
