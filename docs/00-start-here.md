# Start here

For Arnau, written 2026-12-25 after the first night of work.

**We have a complete design on paper, but nothing has been built, printed or tested.** Every result below comes from calculation, simulation, datasheets or a computer check. The biggest unknown is the size of a real Oral-B shaft and neck, and you can measure that today.

## What exists

Three draft pull requests, none merged. Their files do not conflict.

| Pull request | What is in it | State |
|---|---|---|
| [PR 2, documents](https://github.com/0xarn-io/OpenToothbrush/pull/2) | Research, design, head sizes, safety plan, parts list, reviews | Complete for this stage |
| [PR 1, hardware](https://github.com/0xarn-io/OpenToothbrush/pull/1) | Case, dock and charger ring to print, two circuit boards, and a [build guide](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/build-guide.md) | Handle board ready for a bench order. Dock board is not |
| [PR 3, firmware](https://github.com/0xarn-io/OpenToothbrush/pull/3) | Program for the handle, with tests that run on a PC | Tests pass. Never run on a real chip |

The brush is a sealed 25 mm tube with a swappable drive. The first drive is for **Oral-B classic** heads. The second, for Sonicare-type heads, is drawn but less developed. Other brands need their own drive later. Parts for one cost about €44 with VAT, or $39 without. **That misses the $25 goal.**

## What the reviews concluded

| Review | Main result |
|---|---|
| [Round 1](06-design-review.md), case and firmware | Found four serious problems, including a button that could not be read reliably and a missing backup against overheating. Fixed on paper |
| [Round 2](07-design-review-2.md), boards | The dock's main chip may arrive blank. Starting the motor could look like a button press. The button fault is fixed. The chip still has no confirmed seller |
| [Round 3](08-design-review-3.md), the fixes | A jammed motor might not have been stopped. One resistor and one firmware value were changed, and simulation now stops it |

One reviewer did all three rounds, and it was the same assistant that wrote the design brief. Someone with electronics experience should look at the handle board before it carries a lithium cell.

## Decisions waiting for you

| # | Decision | Our suggestion |
|---:|---|---|
| 1 | **Can you measure an Oral-B classic handle and head?** | Yes, first. Use this [list](03-head-interface.md#calliper-list). The shaft is only estimated, at 2.5 to 3.1 mm, and the neck is not modelled |
| 2 | **Order five bare handle boards?** | Wait for the first leak test, unless you want to test charging in parallel. If you order, take bare boards only, for bench tests. Allow about €15, plus about €25 for parts. Some chips have hidden pads and need hot air or a hot plate |
| 3 | **Which charger for the first prototype?** | [IKEA LIVBOJ](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/), €4.99. It **may not charge** our small coil. Do not order our own dock board |
| 4 | **Which [savings](05-bill-of-materials.md#ways-to-lower-the-cost)?** | Take the cheaper O-rings now, if shipping is reasonable. Leave the bushes until the shaft is measured, and the cheaper coil until charging works. Consider the silicone tube boot, which avoids a €58 silicone kit but needs a case change and new tests |
| 5 | **Which licence?** | CERN-OHL-S for hardware and MIT for firmware. The first asks people who share changed versions to share their files too. Until you choose, others may not reuse the work |
| 6 | **Merge the pull requests?** | Yes, once you have read them: **2, then 1, then 3**. Documents come first because the others link to them. Keep the three branches after merging until the links that point to them are changed |

## First steps, in order

1. **Read** this page and the [stop rules](04-safety-and-waterproofing.md#stop-rules). Then merge if you are happy.
2. **Measure** an Oral-B classic handle and head. Send the numbers and a few photos.
3. **Buy the cheap parts,** about €20: tube, O-rings, rod and one motor. They are items 1 and 3 to 6 in the [parts list](05-bill-of-materials.md#parts-for-one-brush).
4. **Print the gauge pins,** then measure the tube and motor. We correct the case model from your numbers.
5. **Print the case** and do the [leak test](04-safety-and-waterproofing.md#stage-2-sealed-handle-dummy-cell-no-electronics) with a dummy weight and no electronics.
6. **Run the crank drive** from a bench supply. Measure its current, freely and with the shaft held briefly. These numbers decide whether resistor R4 is right.
7. **Build one handle board** and test it on a current-limited supply, with no cell. Check charging on the LIVBOJ and that a jammed motor stops.
8. **Fit the cell last,** and only after every earlier stage passes.

Do not put a prototype in your mouth before all five test stages pass, and never leave one charging unattended.

## What could still stop this

- The real Oral-B neck may need the front of the case redrawn.
- The rubber boot has to survive about 6 million twists a year. Nobody has tested it.
- The bought charger may couple too weakly with a 15 mm coil.
- The cell protection chip's maker excludes equipment that affects the human body. It is for bench prototypes only, and must be replaced before a brush is sold or given away.
