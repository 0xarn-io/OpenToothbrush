# OpenToothbrush

An open source electric toothbrush that you can print, build and repair at home.

> **Status: designed on paper, not built.** No part has been printed, no board has been made, and nothing has been tested in water or in a mouth. Please do not use this as a toothbrush yet.

## What it is

A sealed handle made from a plastic tube and printed ends, with a drive **cartridge** that swaps to suit different brush heads. The first cartridge is for **Oral-B classic** round heads, moved by a small motor and crank. The next is for Sonicare-type heads. The handle charges wirelessly. The first prototype uses a bought Qi charger, because our own dock's main chip has no confirmed seller. The handle has no charging port and no button hole.

## Goals

| Goal | Where it stands |
|---|---|
| Oral-B classic heads first, other brands after | Drive chosen. **The real shaft and neck have not been measured** |
| Cheap: $25 in parts | About $43 without VAT now, and perhaps $35 with untested changes. See the [parts list](docs/05-bill-of-materials.md) |
| Easy to print | Case files exist and slice without supports on sealing faces. Not printed |
| Buildable at home: printed, bought or made with hand tools | Not yet. The new drive is ready for a bench test. See [what still fails](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/home-build.md) |
| Waterproof | Designed for 30 min at 1 m. Not tested |
| Safe | Hazards and tests are [written down](docs/04-safety-and-waterproofing.md). Not carried out |
| Repairable | Cell and cartridge come out with a screwdriver, on paper |

## Where things are

The work is in three draft branches until they are merged. **If you do not see a folder here, follow its branch link.**

| Folder | Contents | Branch |
|---|---|---|
| `docs/` | Research, design, safety and parts | [project-thread-35dtca](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-35dtca) |
| `hardware/` | Case and dock CAD, circuit boards, and the dimensions they share | [project-thread-ra7lg4](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-ra7lg4) |
| `firmware/` | Program for the handle, with tests that run on a PC | [project-thread-5iunv0](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-5iunv0) |

**New here? Read [Start here](docs/00-start-here.md) first.** It has the current state, open decisions and first steps.

Then read the documents in this order:

1. [Design brief](docs/02-design-brief.md): what we are building and why
2. [Head interface](docs/03-head-interface.md): shaft sizes, head motion, and what needs a calliper
   - [Head compatibility](docs/09-head-compatibility.md): other brands, and which cartridges could come next
3. [Safety and waterproofing plan](docs/04-safety-and-waterproofing.md): rules, hazards and tests
4. [Bill of materials](docs/05-bill-of-materials.md): every part, price and shop
   - [First order and sourcing check](docs/10-first-order.md): what to buy first, and which parts are hard to find
   - [Parts for the display version](docs/11-display-version-parts.md): display, joystick and main chips
5. Design reviews: [round 1](docs/06-design-review.md), [round 2, circuit boards](docs/07-design-review-2.md) and [round 3, the fixes](docs/08-design-review-3.md): what is solved and what is not
6. [Research summary](docs/01-research-summary.md): earlier projects and the evidence

## How you would build one

This is the intended path. **Nobody has finished it yet.** The Oral-B shaft and neck are unmeasured, the handle board is ready only as a bare board for bench tests, and the dock board should not be ordered.

1. **Measure and try.** Print the [first print set](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/first-print.md): gauge pins, seal test and bench rig on one plate. Take the [listed sizes](docs/03-head-interface.md#calliper-list) from an Oral-B classic handle or head. Find the gauge pin that fits.
2. **Buy the cheap parts first:** the [first order](docs/10-first-order.md), about €32 plus delivery.
3. **Print** the case parts in PETG or ASA, upright, with a 0.4 mm nozzle. Coat the sealing faces.
4. **Test for leaks with no electronics inside.** Fix this before spending more.
5. **Build the crank drive** and run it on a bench supply for 10 hours.
6. **Fit the rubber boot.** Today it is cast in a printed mould. A piece of bought silicone tube should replace it.
7. **Order and test the handle board** with a bench supply in place of the cell.
8. **Load the firmware**, then fit the cell. Watch every charge.
9. **Pass all five [test stages](docs/04-safety-and-waterproofing.md#test-plan)** before it goes near a mouth.

You need a 3D printer, callipers, a soldering iron, a current-limited bench supply and small hand tools.

## Safety

- Never leave a prototype charging unattended. Its gas vent is not proven.
- Only commercial brush heads go in the mouth.
- This is not a certified product, and we make no waterproof or medical claim.

## Help wanted

The most useful thing you can send is calliper measurements of an **Oral-B classic shaft and the plastic neck around it**.

## Licence

Not chosen yet. Until it is, normal copyright applies, so please ask before reusing files.

Oral-B, Sonicare and other names belong to their owners. This project is not connected with them.
