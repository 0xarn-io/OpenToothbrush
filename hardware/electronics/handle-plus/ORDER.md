# Ordering the main board

**Do not order this board yet.** The order files are ready so that they can be reviewed. Nobody has built this board,
and a second pair of eyes has not checked it. When it is reviewed, start with a few boards for bench tests only.

## Boards

Upload [`fab/handle-plus-gerbers.zip`](fab/handle-plus-gerbers.zip) and choose:

| Option | Value |
|---|---|
| Size, layers | 17 x 105.5 mm, **2 layers**, single boards |
| Thickness | **1.0 mm.** 1.6 mm does not fit the case |
| Copper | 1 oz |
| Smallest via | 0.3 mm hole, 0.5 mm pad |
| Smallest track and gap | 0.13 mm |
| Finish | ENIG (gold), flatter for the small chips. Lead-free solder finish also works |
| Order number on the board | On the empty back, or removed |
| Stencil | Top side, if you solder it yourself. Several chips have pads underneath |

## Assembly by the factory

Upload [`fab/bom.csv`](fab/bom.csv) and [`fab/cpl.csv`](fab/cpl.csv). There are 94 parts of 45 kinds, all on the top
side. The board has no fiducial marks.

**Check every direction in the factory's preview** against [`fab/assembly.png`](fab/assembly.png), where pin 1 is red. `cpl.csv` holds KiCad's
angles, and factories often count from another start position. A
[public table](https://github.com/matthewlai/JLCKicadTools) suggests which parts need turning at JLCPCB. We could not check it against the factory's own drawings.

| Parts | What the table suggests |
|---|---|
| Q1, Q5 (SOT-23), Q2, U1 (SOT-23-6), U5, U9 (SOIC), U2 (HTSSOP), U6, U7 (QFN) | Need turning. Compare pin 1 |
| Q4, Q6 | Turn by 180 degrees. These two do no harm if they stay |
| **U8** | Not in the table. Check it by eye |
| AE1, D1, Y1 | Check them by eye too |

- **AE1, the antenna:** its marked end goes to the red pad, the one with the track. Its size drawing is symmetrical, so the preview may not show a mistake.
- **C17, C41 and C42 stay empty.** C17 is for tuning the charging coil, the other two are for the antenna.

**To review first:** J1 and J10 now sit on both sides of the antenna, about 4 mm from it, and their wires pass it. That can shorten the Bluetooth range.
The gauge's thin signal lines run most of the board's length, past the motor's lines.

## Soldered by hand afterwards

| Pads | What | |
|---|---|---|
| J1 | Motor | At the head end, left. Either way round. It only changes the direction |
| J2, J3 | Cell + and - | **Marked on the board.** Only after the [first power-up](../../../firmware/bring-up.md) passes |
| J4, J5 | Cell thermistor | |
| J6 | Charging coil | Either way round. **C16, C17 and C19 belong to the coil.** The order files have 82 nF, empty and 1.0 nF, for the TDK WR222230-26M8-G that fits the case. All are calculated, so trim them on the bench |
| J9 | Display module: clock, data, ground, 3.3 V | **Pin 1 is at the right**, with the battery end up as in `assembly.png`. From right to left: SCL, SDA, GND, 3V3. The names are printed on the board. **Swapping 3V3 and GND can destroy the display.** Check the names on your module too, because its order may differ. The module lies on the board |
| J11 | Touch board, 6 wires | The names are printed on the board. **They are not in the same order as on the [touch board](../touch/ORDER.md)**, so go by the names |
| J10 | Force gauge, 4 wires | At the head end, right, one above the other. **Pin 1 is nearest the end of the board**, same view. From bottom to top: 3V (supply), S- (minus signal), S+ (plus signal), G (ground). The names are printed on the board |

**R51 tells the firmware which drive is fitted:** 10k is drive A (Oral-B classic), 3.3k is drive B (Sonicare-type). The board comes
with 10k. The drive is soldered in, so the board cannot notice a change by itself: swap R51 when you swap the drive.

## Checked

On 2026-12-26: KiCad's electrical and board checks find no errors, no open connections and no difference between
circuit and board. The parts list and the placement list name the same 94 parts, and each has an LCSC code.
