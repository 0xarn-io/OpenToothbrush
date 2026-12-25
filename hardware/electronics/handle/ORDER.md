# Ordering the handle board

Everything a board factory asks for. **Nothing has been ordered, and nobody has built this
board.** Order five **bare** boards, for bench tests only. Factory assembly waits until a
real motor has been measured, because R4 may change.

**Decide first:** if you want extra lights or a display, say so before ordering. Both need
a different board.

## Bare boards

Upload [`fab/handle-gerbers.zip`](fab/handle-gerbers.zip) and choose:

| Option | Value |
|---|---|
| Size, layers | 15 x 50 mm, 4 layers, single boards, no panel |
| Quantity | 5 |
| Thickness | **1.0 mm.** 1.6 mm does not fit the case |
| Outer and inner copper | 1 oz and 0.5 oz |
| Smallest via | **0.2 mm hole, 0.4 mm pad** |
| Smallest track and gap | 0.15 mm and 0.13 mm |
| Finish | ENIG (gold), which is flatter for the small chips. Lead-free solder finish also works |
| Mask colour | Any |
| Stencil | Yes, top side. Several chips have pads underneath |
| Order number on the board | Remove it, or let them put it on the empty back |

[JLCPCB](https://jlcpcb.com/capabilities/pcb-capabilities) makes all of this, but says
that a 0.2 mm hole with a pad under 0.45 mm costs more. It does not say how much. We tried
0.45 mm pads: 115 places then break our 0.13 mm gap, so we kept 0.4 mm. Compare the
quote with one other factory.

## Soldering by hand

- [`fab/bom.csv`](fab/bom.csv): 74 parts with LCSC codes.
- [`fab/assembly.png`](fab/assembly.png): where each part goes. Cut corners and triangles
  mark pin 1.
- Leave SW1 and C18 empty. J2 to J5, J7 and J8 are wire pads.
- You need solder paste, the stencil and a hot plate or hot air. An iron cannot reach the
  pads under U2, U3, U5 and U6.

Then follow the [first power-up procedure](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-5iunv0/firmware/bring-up.md).
No cell until it passes.

## Factory assembly, later

Upload `fab/bom.csv` and `fab/cpl.csv`. All 74 parts are on the top side. **Check every
rotation in the preview**, first U1 to U6, D1 to D3 and Q1 to Q6: factories and KiCad do
not always agree on what 0 degrees is.

## Checked

On 2026-12-25 the gerbers, drill file and placement list matched a fresh export from the
board file. The parts and placement lists name the same 74 parts, and each has a code.
