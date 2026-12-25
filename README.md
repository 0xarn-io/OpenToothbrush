![OpenToothbrush: a charcoal electric toothbrush with a teal grip, a small lit screen and a light bar](docs/img/hero.jpg)

> [!WARNING]
> **This is a design that has not been built yet.** The pictures are computer renders of the current draft, with a mock-up on the screen. As far as we know, nobody has printed, built or tested one. Every figure here is calculated, simulated or read from a datasheet. Please do not put one in your mouth yet.

OpenToothbrush is an electric toothbrush for people who own a 3D printer and like to fix things. It has a small screen and touch controls on a sealed handle. It takes ordinary **Oral-B classic** round heads and is meant to charge lying on a Qi pad.

**[Start here](docs/00-start-here.md)** · [Build guide](hardware/build-guide.md) · [Parts and prices](docs/05-bill-of-materials.md) · [All documents](docs/README.md)

## The brush

![Close-up of the front: a green light bar at one end, then the screen, then a hollow touch area with five small marks](docs/img/front.jpg)

- **No buttons.** Your thumb rests on a touch area with small marks you can feel. The screen sits above it, so your hand does not cover it.
- **A light bar for pressure.** It is there to show whether you press too hard.
- **A printed body and a soft grip.** The charcoal body is printed in resin, and the teal grip in flexible TPU.
- **The drive is a cartridge.** Oral-B classic heads come first. A second cartridge, for Sonicare-type heads, is planned, and [other brands could follow](docs/09-head-compatibility.md).

## Charging

![The brush lying on a round Qi charging pad](docs/img/charging.jpg)

There is no charging port and no dock. The coil sits in the back of the handle, under the grip, so you lay the brush down on a Qi pad. **Charging has not been tested,** and not every pad may work. The pad in the picture is a stand-in.

## Inside

![The handle cut open, with labels: main board, touch area, screen, force sensor, cell, charging coil, motor, crank drive and rubber boot](docs/img/inside.jpg)

One ESP32-C2 chip runs everything. The picture is not final: it shows an earlier main board and a plain plate for the touch board, and the wires and seal rings are missing.

> [!NOTE]
> The design changed on 25 December 2026. Many of the pages linked here, such as the build guide and the hardware pages, still describe the handle before it, with a clear tube and a joystick. Please do not order boards or print a whole handle from them.

## Screen

![Nine tall screens: ready, time left, speed, all done, brushing time setting, phone pairing code, a problem message, not full yet and full](firmware/plus/screens.png)

These are the screens the [firmware](firmware/plus/README.md) draws, taken from a PC. They show the time left, the speed, the battery and the settings. The code for the touch controls is not written yet.

## How it moves

![The bench rig: a crank on the motor rocks a slotted arm on the brush shaft](docs/img/drive.gif)

The motor turns a small crank. A ball bearing on the crank runs in a slot and rocks the brush shaft through about 49 degrees, 70 times a second. There are no gears, and nothing needs a machine shop: you print, buy or file every part. The animation shows it slowed down, on the [bench rig](hardware/first-print.md#3-bench-rig) that will test it.

In [simulation](simulation/drive/README.md) this drive needs about 0.34 A in normal brushing, and it slows a little when you press hard. The open questions are noise and wear, and only a real one can answer them. If the rig works, this drive goes into the handle.

## Build along

You can start today with a printer, some PETG and an Oral-B classic head.

| | Step | You need | Ready? |
|---:|---|---|---|
| 1 | **[Print the first plate](hardware/first-print.md).** Its gauge pins show which shaft size fits your head | 56 g of PETG, about 2 h 35 | Yes |
| 2 | **Run the drive** on the bench | [Motor, bearings and a few small parts](docs/10-first-order.md), and a bench supply. You do not need the clear tube | Yes |
| 3 | **Print the case** and test it for leaks with no electronics inside | A resin printer, O-rings and a tank of water | Not yet. The new body is still being drawn |
| 4 | **Build the board** and test it without a cell | The handle board | Not yet. The boards are being changed for the touch controls, so do not order any |
| 5 | **Fit the cell, close it** and pass every [safety test](docs/04-safety-and-waterproofing.md#test-plan) | A LiFePO4 cell and a bought charger | Last |

We are still working out the price of the new design. The one before it came to about €57 of parts, and this one will cost more. The goal is $25, so [we are not there yet](docs/05-bill-of-materials.md#what-this-means-for-the-25-goal).

## Where it stands

| Goal | Today |
|---|---|
| Fits Oral-B classic heads | Not known. **No real shaft or neck has been measured** |
| Buildable at home | Partly. The drive is, on paper. The body needs a resin printer, or someone who prints it for you |
| Easy to print | Not known. The new body is not finished, and nothing has been printed |
| Waterproof | Designed for 30 minutes at 1 m. Not tested |
| Safe | [Hazards and tests are written down](docs/04-safety-and-waterproofing.md). None has been run |
| Firmware | It compiles, and tests of its main logic pass on a PC. Touch is not written, and it has never run on a real chip |

The [status page](docs/status.md) has the open decisions and the biggest risks.

## Help wanted

**Do you have an Oral-B classic brush and a calliper?** The size of its shaft and neck is the biggest unknown in the project. [Send your measurements](https://github.com/0xarn-io/OpenToothbrush/issues/new?template=head-measurements.yml). [The list](docs/03-head-interface.md#calliper-list) says what to measure, and one good number already helps.

## In this repository

| Folder | Contents |
|---|---|
| [`docs/`](docs/README.md) | The design, safety plan, parts, prices and reviews |
| [`hardware/`](hardware/README.md) | Case, drive and circuit, with files to print |
| [`firmware/`](firmware/README.md) | The program for the handle, with its tests |
| [`simulation/`](simulation/drive/README.md) | A physics model of the drive |

## Safety

- **Never leave a prototype charging unattended.** Its gas vent is not proven.
- Only a bought brush head goes in the mouth, and only after [all five test stages](docs/04-safety-and-waterproofing.md#test-plan) pass on that same handle.
- This is not a certified product. We make no waterproof or medical claim.

## Licence

**No licence has been chosen yet,** so normal copyright applies. Please ask before you reuse the files.

Oral-B, Sonicare and other names belong to their owners. This project is not connected with them. The brush head in the pictures is a stand-in.
