# Start here

For anyone who wants to build an OpenToothbrush at home. It is one brush, with a small screen and a joystick on a sealed handle.

> [!WARNING]
> This is a design on paper. As far as we know, nobody has built one, and you would be among the first. Expect parts that do not fit, and tell us about them.

## What you can do today

**Print one plate and find out if it fits your brush head.** It needs no electronics and no battery.

1. Print the [first plate](../hardware/first-print.md): about 2 h 35 and 56 g of PETG, with no support.
2. Push the gauge pins into an Oral-B classic head. The largest one that slides in without force is your shaft size.
3. [Send us that size](https://github.com/0xarn-io/OpenToothbrush/issues/new?template=head-measurements.yml), and measure the handle too if you have one.

The same plate has parts for a seal test and for this bench rig, which runs the real drive in the open:

![The bench rig with motor, crank and slotted rocker](../hardware/img/bench-rig-slot.png)

## The whole path

Do the stages in this order. Each one is cheap to repeat, and each one checks something the next depends on.

| Stage | What you learn | Guide | Can you do it now? |
|---|---|---|---|
| 1. Gauge pins | Does our shaft fit your head? | [First print, part 1](../hardware/first-print.md#1-head-sizes) | **Yes** |
| 2. Seal test | Do the O-rings keep a short tube dry? | [First print, part 2](../hardware/first-print.md#2-seals-and-holes) | **Yes** |
| 3. Bench rig | Does the drive work, knock or wear? | [First print, part 3](../hardware/first-print.md#3-bench-rig) | **Yes** |
| 4. Case | Is a whole handle dry with nothing inside? | [Build guide](../hardware/build-guide.md), steps 3 to 6 | Wait. The case is being redrawn for the screen, and stages 1 and 3 will change the neck and drive |
| 5. Electronics | Do charging and the motor stop when they should? | [Build guide](../hardware/build-guide.md#7-boards), step 7 | Not yet. The board is not laid out, so there is nothing to order |
| 6. Closed handle | Does it stay cool, dry and in one piece? | [Build guide](../hardware/build-guide.md#8-close-the-handle), step 8 | Last |

## What to buy

Start with the [first order](10-first-order.md): about €32 plus delivery. It covers stages 2 and 3, apart from a few small items from a hardware shop. Its shop links are for Spain, but the parts are standard sizes.

Leave the electronics and the cell for now. The [screen and joystick parts](11-display-version-parts.md) are chosen, but the board they connect to is not finished. If you want to try them on a desk, there is an [optional kit](10-first-order.md#5-screen-and-joystick-to-try-on-a-desk) for about €11.

## Tools

- 3D printer with a 0.4 mm nozzle and a bed of at least 180 x 195 mm
- Calliper
- Saw, small file, hand drill, pliers and fine sandpaper
- Slow two-part epoxy
- Bench supply with an adjustable current limit, for the motor and later the board
- Soldering iron, for stage 5

## Three rules

1. **Never leave a prototype charging unattended.**
2. **Do not put it in your mouth** until [all five test stages](04-safety-and-waterproofing.md#test-plan) pass on that same handle.
3. **Use the right cell:** a button-top 14500 LiFePO4, 3.2 V. An ordinary 3.7 V one is not a substitute.

Read the [stop rules](04-safety-and-waterproofing.md#stop-rules) before you touch a battery.

## Older pages

The build guide and some other pages still describe an earlier handle with one button. We are updating them. Where they differ from this page, trust this page.

## Where to go next

- [All documents](README.md), sorted by what you want to know
- [Project status](status.md): open decisions and what could still stop this
