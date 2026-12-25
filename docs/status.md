# Project status

For Arnau and anyone who works on the project. Written 2026-12-25. Builders should read [Start here](00-start-here.md) instead.

**There is one brush: the one with a screen and a joystick.** Arnau chose it on 2026-12-25 and dropped the version with one button. The joystick sits mid-handle with the screen above the thumb, in one black strip.

**The case and board are drawn, but as far as we know nothing has been built, printed or tested.** The board needs a correction before anyone can order it. Every result below comes from calculation, simulation, datasheets or a computer check. The biggest unknown is the size of a real Oral-B shaft and neck.

## What exists

| Part | What is in it | State |
|---|---|---|
| [Documents](README.md) | Research, design, head sizes, safety plan, parts list, reviews | Complete for this stage |
| [Case and first print](../hardware/README.md) | Case, dock and charger ring to print, a [first print set](../hardware/first-print.md) and a [build guide](../hardware/build-guide.md) | First print ready to try. Case drawn for the screen. The neck and drive will change |
| [Screen, joystick and circuit](../hardware/plus.md) | OLED, magnetic joystick and Bluetooth on one ESP32-C2 | 2-layer board drawn, 15 x 71.5 mm. KiCad finds no rule errors and no open connections, but a review found that the radio trace must be redrawn. **Do not order it.** There are no order files yet |
| [Firmware](../firmware/plus/README.md) | Program for the handle, with tests that run on a PC | Compiles, and its logic tests pass. Changing settings over Bluetooth is not written. Never run on a real chip |
| [Drive simulation](../simulation/drive/README.md) | The crank drive's speed, current and forces | Done. Its friction figures are assumed |

The brush is a sealed 25 mm tube with a swappable drive. The first drive is for **Oral-B classic** heads. The second, for Sonicare-type heads, is drawn but less developed. Its front comes off, so other sonic heads can reuse its motor. Other brands [could follow](09-head-compatibility.md): most sonic ones as variants of the second drive, and Oral-B iO with a new one. Parts for one cost about €57 with VAT, or $50 without. The cheapest version we found is about €48, or $43 without VAT. **Both miss the $25 goal.** Everything should be buildable at home, but [the handle as drawn is not yet](../hardware/home-build.md). Most parts are easy to buy, but [a few are not](10-first-order.md#is-each-part-easy-to-source).

## What the reviews concluded

These reviews looked at the one-button version. A later check of the new board found that its radio trace must be redrawn.

| Review | Main result |
|---|---|
| [Round 1](06-design-review.md), case and firmware | Found four serious problems, including a button that could not be read reliably and a missing backup against overheating. Fixed on paper |
| [Round 2](07-design-review-2.md), boards | The dock's main chip may arrive blank. Starting the motor could look like a button press. The button fault is fixed. The chip still has no confirmed seller |
| [Round 3](08-design-review-3.md), the fixes | A jammed motor might not have been stopped. One resistor and one firmware value were changed, and simulation now stops it |

One reviewer did all three rounds, and it was the same assistant that wrote the design brief. Someone with electronics experience should look at the new handle board before it carries a lithium cell.

## Decisions waiting for you

| # | Decision | Our suggestion |
|---:|---|---|
| 1 | **Can you measure an Oral-B classic handle and head?** | Yes, first. Use this [list](03-head-interface.md#calliper-list). The shaft is only estimated, at 2.5 to 3.1 mm, and the neck is not modelled |
| 2 | **Which charger for the first prototype?** | [IKEA LIVBOJ](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/), €4.99. It **may not charge** our small coil. Do not order our own dock board |
| 3 | **Which [savings](10-first-order.md#our-cost-recommendation)?** | Take the cheaper cell shop now. Leave the cheaper O-rings and coil until you make about ten. Do not buy the €58 silicone kit: a boot from bought silicone tube is planned. The first build costs about €226 before delivery |
| 4 | **Which licence?** | CERN-OHL-S for hardware and MIT for firmware. The first asks people who share changed versions to share their files too. Until you choose, others may not reuse the work |
| 5 | **Which electric toothbrushes do you or your friends own?** | Send us the brand and model of each. After Oral-B classic, we most need measurements of Sonicare, then Xiaomi or Soocas, Oclean and Oral-B iO. We have no trustworthy shaft size for any of them, and your answer may change [which brand comes next](09-head-compatibility.md#recommended-order) |

## First steps, in order

1. **Read** this page and the [stop rules](04-safety-and-waterproofing.md#stop-rules).
2. **Measure** an Oral-B classic handle and head. Send the numbers and a few photos.
3. **Print the [first print set](../hardware/first-print.md),** one plate, about 2 h 35 and 56 g of PETG. Its gauge pins show which size fits your head. You need no other parts for this.
4. **Place the [first order](10-first-order.md#first-order-by-shop),** about €32 plus delivery. It covers the next two steps, apart from the dowel pin, epoxy and a few small items from a local shop.
5. **Test the seals** on a 40 mm piece of the tube, with the two printed plugs. One 20 cm tube is enough for this and the handle as drawn. The order list has a spare.
6. **Run the bench rig,** which is the Oral-B drive in the open. Measure its current with a wet head, freely and with the shaft held for under a second. The simulation gives about 0.34 A in normal brushing and 0.65 A when pressing hard. Listen for knocking, and do the jam test last. Your numbers decide the motor current limits on the board and in the firmware.
7. **Print the case** once we have corrected the model from your numbers. Do the [full leak test](04-safety-and-waterproofing.md#stage-2-sealed-handle-dummy-cell-no-electronics) with a dummy weight and no electronics. The case is drawn with a metal crank, so wait until the drive from the bench rig is drawn in it.
8. **Correct the handle board and have it checked by a person,** then build one and test it on a current-limited supply, with no cell. Check charging on the LIVBOJ and that a jammed motor stops.
9. **Fit the cell last,** and only after every earlier stage passes.

Do not put a prototype in your mouth before all five test stages pass, and never leave one charging unattended.

## What could still stop this

- The board layout was made by a script, and no person has checked it. Its radio trace must be redrawn. [What to look at first](../hardware/plus.md#board).
- The charger is meant to stop by itself before the cell passes its 45 °C charging limit. That is calculated from its datasheet, and it depends on one temperature sensor on the cell. A bench test has to prove it, also with that sensor shorted. A sensor that comes loose from the cell would read too cool. A printed plug now presses it on, which also needs a test. See the [safety plan](04-safety-and-waterproofing.md).
- The screen has very little room over the motor: 0.2 mm in the worst case, on paper. It has to be the 0.87 inch one, because the 0.91 inch one is too wide.
- The real Oral-B neck may need the front of the case redrawn.
- The new home-made drive may knock, wear or slip at its glued joints. Only the bench rig can show that. In simulation, hard pressing slows the brush from 70 Hz to about 68 Hz with a normal cell, and to about 58 Hz with a nearly empty one.
- The rubber boot has to survive about 6 million twists a year. Nobody has tested it.
- The bought charger may couple too weakly with a 15 mm coil.
- The cell protection chip's maker excludes equipment that affects the human body. It is for bench prototypes only, and must be replaced before a brush is sold or given away.
