![OpenToothbrush: a layout model of the brush on its own and in a hand, with a small screen above an orange joystick](docs/img/hero.png)

> [!WARNING]
> **This is a design on paper.** As far as we know, nobody has printed, built or tested one. Every figure here is calculated, simulated or read from a datasheet. Please do not put one in your mouth yet.

OpenToothbrush is an electric toothbrush for people who own a 3D printer and like to fix things. It has a small screen and a joystick on a sealed handle. It takes ordinary **Oral-B classic** round heads, charges wirelessly, and comes apart with a screwdriver.

**[Start here](docs/00-start-here.md)** · [Build guide](hardware/build-guide.md) · [Parts and prices](docs/05-bill-of-materials.md) · [All documents](docs/README.md)

## The brush

![The brush on its side, with labels for the charging end, handle, joystick, screen, cartridge and brush head](docs/img/anatomy.png)

- **One strip on the front.** The joystick sits where your thumb rests, with the screen just above it. The handle is about 175 mm long, which is still an estimate.
- **Nothing passes through the wall.** The handle is a sealed clear tube with printed ends. You read the screen through the tube, and a sensor feels a magnet in the joystick. There is no charging port.
- **The drive is a cartridge.** Oral-B classic heads come first. A second cartridge, for Sonicare-type heads, is drawn, and [other brands could follow](docs/09-head-compatibility.md).
- **Most parts are ordinary.** A common motor, small ball bearings, O-rings, an AA-size cell and a piece of plastic tube.

These pictures show a layout model, which sets sizes and positions. The final shape is still being drawn. [More about the design](hardware/plus.md)

## Screen and joystick

![Eight screens: ready, brushing time, speed, all done, brushing time setting, a problem message, charging and full](docs/img/screens.png)

Press the joystick to start or stop. Push it up or down while brushing to change speed. When the brush is off, any direction opens the settings: speed, brushing time, Bluetooth, how long the screen stays on, and deep sleep.

These are the screens the [firmware](firmware/plus/README.md) draws, taken from a PC. One ESP32-C2 chip runs the screen, joystick, motor and Bluetooth. The menu and Bluetooth are still being finished.

## How it moves

![The bench rig: a crank on the motor rocks a slotted arm on the brush shaft](docs/img/drive.gif)

The motor turns a small crank. A ball bearing on the crank runs in a slot and rocks the brush shaft through about 49 degrees, 70 times a second. There are no gears, and nothing needs a machine shop: you print, buy or file every part. The animation shows it slowed down, on the [bench rig](hardware/first-print.md#3-bench-rig) that will test it.

In [simulation](simulation/drive/README.md) this drive needs about 0.34 A in normal brushing, and it slows a little when you press hard. The open questions are noise and wear, and only a real one can answer them. If the rig works, this drive goes into the handle.

## Build along

You can start today with a printer, some PETG and an Oral-B classic head.

| | Step | You need | Ready? |
|---:|---|---|---|
| 1 | **[Print the first plate](hardware/first-print.md).** Its gauge pins show which shaft size fits your head | 56 g of PETG, about 2 h 35 | Yes |
| 2 | **Test the seals, then run the drive** on the bench | [About €32 of parts](docs/10-first-order.md), plus delivery, and a bench supply | Yes |
| 3 | **Print the case** and test it for leaks with no electronics inside | Tube, O-rings and a tank of water | Waits for the results of steps 1 and 2 |
| 4 | **Build the board** and test it without a cell | The handle board | Not yet. The circuit is drawn, but the board is not laid out, so there is nothing to order |
| 5 | **Fit the cell, close it** and pass every [safety test](docs/04-safety-and-waterproofing.md#test-plan) | A LiFePO4 cell and a bought charger | Last |

One brush holds about €57 of parts, or $50 without VAT. The goal is $25, so [we are not there yet](docs/05-bill-of-materials.md#what-this-means-for-the-25-goal). A first build costs about €216 before delivery, because many parts come in packs.

## Where it stands

| Goal | Today |
|---|---|
| Fits Oral-B classic heads | Not known. **No real shaft or neck has been measured** |
| Buildable at home | [Nearly.](hardware/home-build.md) The new drive is, on paper. A few other parts still need changing |
| Easy to print | The files slice, and only the dock needs support. Not printed |
| Waterproof | Designed for 30 minutes at 1 m. Not tested |
| Safe | [Hazards and tests are written down](docs/04-safety-and-waterproofing.md). None has been run, and the circuit [still needs a second temperature sensor on the cell](docs/04-safety-and-waterproofing.md#one-cell-thermistor-is-not-enough) |
| Firmware | It compiles, and tests of its main logic pass on a PC. It has never run on a real chip |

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

Oral-B, Sonicare and other names belong to their owners. This project is not connected with them. The brush head in the pictures is a plain stand-in.
