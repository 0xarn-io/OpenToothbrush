![OpenToothbrush: a charcoal electric toothbrush with a teal grip, a lit screen](docs/img/hero.jpg)

> [!WARNING]
> **This is a design that has not been built yet.** The pictures are computer renders of the current draft, with a mock-up on the screen. As far as we know, nobody has printed, built or tested one. Every figure here is calculated, simulated or read from a datasheet. Please do not put one in your mouth yet.

OpenToothbrush is an electric toothbrush for people who own a 3D printer and like to fix things. It has a 1.3 inch screen, touch controls and a common toy motor that you can replace yourself. It takes ordinary **Oral-B classic** round heads and is meant to charge lying on a Qi pad.

**[Start here](docs/00-start-here.md)** · [Build guide](hardware/build-guide.md) · [Parts and prices](docs/05-bill-of-materials.md) · [All documents](docs/README.md)

## The brush

![Close-up of the front: the screen shows the time left, and beside it is a hollow touch area with five small marks](docs/img/front.jpg)

- **No buttons.** Your thumb rests on a touch area with small marks you can feel. The screen sits above it, so your hand does not cover it.
- **It tells you when you press too hard.** The motor dips twice and the screen blinks.
- **Made to be repaired.** The motor is a common 130 toy motor, which many shops sell. The cell is replaceable too.
- **A printed body and a soft grip.** The charcoal body is printed in resin, and the teal grip in flexible TPU.
- **Oral-B classic heads come first.** [Other brands could follow](docs/09-head-compatibility.md). The drive for Sonicare-type heads does not fit this handle yet.

## Charging

![The brush lying on a round Qi charging pad](docs/img/charging.jpg)

There is no charging port and no dock. The coil sits in the back of the handle, under the grip, so you lay the brush down on a Qi pad. **Charging has not been tested,** and not every pad may work. The pad in the picture is a stand-in.

## Inside

![The handle cut open, with labels: main board, touch area, screen, force sensor, cell, charging coil, 130 motor, gears, crank drive and rubber boot](docs/img/inside.jpg)

One ESP32-C2 chip runs everything. The wires and seal rings are not drawn, and the touch board is a plain plate here.

**To change the motor,** you undo two side screws, pull the motor holder out of the head end and unsolder two wires. The new motor needs its own small gear, pressed on. Motors of this type run at different speeds, so the brush then has to find its speed again, from the menu. All of this works in the drawings and on a PC, and nobody has tried it on a real brush.

> [!NOTE]
> This design is from 26 December 2026 and is still a draft: the [case and boards](https://github.com/0xarn-io/OpenToothbrush/pull/11), the [parts and prices](https://github.com/0xarn-io/OpenToothbrush/pull/12) and the [firmware](https://github.com/0xarn-io/OpenToothbrush/pull/15). Many pages linked here still describe an earlier handle, with a clear tube, a joystick and another motor. Please do not order parts or boards, or print a whole handle, from them.

## Screen

![Twelve screens, among them: double tap to start, time left, just right, press softer, speed, all done, phone code, an error and charging](docs/img/screens.png)

These are the screens the draft firmware draws, taken from a PC. The one with light and dark swapped is the blinking warning. Tap twice to start, tap once to stop, and swipe for the speed and the menu.

## How it moves

![The drive: a small gear on the motor turns a ring gear, and a crank on it rocks a slotted arm on the brush shaft](docs/img/drive.gif)

A toy motor turns too fast to move the brush directly. So a small gear with 9 teeth turns a printed ring with 22, which slows it down 2.44 times. A crank on the ring then rocks the brush shaft through about 49 degrees, 70 times a second. The animation shows it slowed down, with the motor see-through.

You print, buy or file every part, and nothing needs a machine shop. The small gear is only pressed on, so it should slip and protect the rest if the brush jams.

In simulation the motor needs about 0.46 A in normal brushing and 0.75 A when you press hard. The open questions are noise, wear and hard jams, and only a real one can answer them.

## Build along

You can start today with a printer, some PETG and an Oral-B classic head.

| | Step | You need | Ready? |
|---:|---|---|---|
| 1 | **Print the gauge pins,** [`gauge-a`](hardware/mechanical/stl/gauge-a.stl). They show [which shaft size fits your head](hardware/build-guide.md) | A little PETG | Yes |
| 2 | **Run the drive** on the bench | The motor, its gear, bearings, a resin printer and a bench supply | Not yet. The test stand is in the [draft](https://github.com/0xarn-io/OpenToothbrush/pull/11) |
| 3 | **Print the case** and test it for leaks with no electronics inside | A resin printer, O-rings and a tank of water | Not yet. The shape can still change |
| 4 | **Build the boards** and test them without a cell | The main board and the touch board | Not yet. Nobody has reviewed them, so do not order any |
| 5 | **Fit the cell, close it** and pass every [safety test](docs/04-safety-and-waterproofing.md#test-plan) | A LiFePO4 cell and a bought charger | Last |

The parts in one brush come to **about €63** with VAT. **A first build costs about €417** before delivery, because resin, silicone and small parts come in big packs. Both figures are from the [draft parts list](https://github.com/0xarn-io/OpenToothbrush/pull/12). The goal is $25, so we are not there yet.

## Where it stands

| Goal | Today |
|---|---|
| Fits Oral-B classic heads | Not known. **No real shaft or neck has been measured** |
| Buildable at home | Partly. No machine shop is needed, on paper. The body and one gear need a resin printer, or someone who prints them for you |
| Easy to print | Not known. The body is a draft, and nothing has been printed |
| Repairable | Designed so that motor and cell can be replaced. Nobody has tried it |
| Waterproof | Designed for 30 minutes at 1 m. Not tested |
| Safe | [Hazards and tests are written down](docs/04-safety-and-waterproofing.md). None has been run |
| Firmware | It compiles, and tests of its main logic pass on a PC. Touch and the new motor are in a draft. It has never run on a real chip |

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
