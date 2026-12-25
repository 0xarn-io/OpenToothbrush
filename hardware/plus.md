# Plus version: display, joystick, speed and force

A sketch of a richer handle, asked for on 2026-12-25. **The case is drawn and checked for
clashes. The circuit board is only planned.** Nothing has been built. The simple handle and
its [order-ready board](electronics/handle/ORDER.md) stay as they are.

![The handle with a display and a joystick](img/plus-front.png)

The light blue strip is the lit area. The tube is clear, but drawn solid here.

![Cut open: display above the board, joystick magnet above its sensor](img/plus-section.png)

| | Simple handle | Plus version |
|---|---|---|
| Length | 163.3 mm closed | The same |
| Holes in the sealed tube | None | **None** |
| Changed parts | | Grip and handle board |
| New parts | | Joystick, joystick seat, display frame, magnet, display |
| Tube, chassis, cartridges, cell, tail, dock | | The same |

## Display

A 0.69 inch OLED, 96 x 16 dots, 26.3 x 8 mm ([datasheet](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-OLED069-642.pdf)).
It lies along the handle above the board, and shows through the clear tube and a window in the
grip. That is room for one line of large text: battery, mode, seconds left, "too hard".

- Its tail has 14 pads, 0.62 mm apart, soldered to the board. No connector is needed.
- It needs 3.3 to 4.2 V, which our cell cannot hold. A small booster (TPS610995, 3.6 V) supplies
  it and cuts it off completely in standby.
- It sits closer to the head than the joystick, so the thumb does not cover it.
- **Open:** whether the tail bends in the 3 mm available, how readable it is through the curved
  tube, and how long it lasts in a warm, damp bathroom.

## Joystick

A flexible printed nub (TPU) carries a 6 x 2 mm magnet and slides 1.2 mm up, down, left or
right, or presses in. One 3-axis magnetic sensor on the board (TI TMAG5273A1) reads it **through
the tube wall**. Water can reach the nub, but there is nothing electrical there and no seal to fail.

| Calculated at the sensor | Sideways field | Field towards the board |
|---|---:|---:|
| At rest | 0 mT | 12.5 to 17 mT |
| Slid 1.2 mm | 1.6 to 2.2 mT | 12 to 16.4 mT |
| Pressed 1.5 mm | 0 mT | 20 to 27 mT |

The range covers a cell with no effect and one whose steel can acts as a flat magnetic plate.
The sensor resolves about 0.001 mT and the earth gives about 0.05 mT, so the signal is
large enough. **To test:** the feel and life of the three printed spring arms, the field of the
motor and cell, and accidental presses while brushing.

Suggested use: press for on and off, up and down for speed, left and right for the mode.

## Motor speed

No new parts. The bridge already controls the motor by PWM.

- **Oral-B classic:** three steps, about 50, 60 and 70 swings a second. 70 is close to the most the
  motor gives when the cell is low, so the steps go down from there.
- **Sonicare-type:** these run at their own resonance, so the steps change strength, not speed.

## Brushing force

**Motor current is a weak answer.** The board already measures it, but it shows drag, not force. In
the [simulation](https://github.com/0xarn-io/OpenToothbrush/tree/claude/project-thread-mysyok/simulation/drive) the same 2.4 N, where Oral-B warns, reads
0.32, 0.56 or 0.80 A depending on how slippery the bristles are (figures for the earlier linkage). It can catch a very hard press.
A dependable "too hard" warning needs a sensor. The [bench rig](first-print.md#measure) will show how
much the current really varies. For Sonicare-type heads current has not been studied.

**A strain gauge** measures force itself, but the cartridge has to change:

- It must sit on something that bends inside the sealed part. Today the neck is bolted to a solid
  plug, so a thin bending section has to be designed. **Not drawn yet.**
- Its signal is tiny, so the amplifier (such as the NAU7802) should sit in the cartridge beside it.
- The cartridge plug then needs three more wires: 3 V, clock and data. That makes 7 pins instead of 4.
- It needs careful gluing, and calibration in each brush.

The board plan therefore reserves room for a **7-pin cartridge plug**. A cartridge without a gauge
leaves those three pins open.

## Board plan

| Item | Choice |
|---|---|
| Size | 15 x **56** mm. The extra 6 mm uses free space in front of the tail plug |
| Controller | PY32F030F28U6 (LCSC C3018717), 3 x 3 mm, 20 pins, 64 KB. Same family as today |
| Joystick sensor | TMAG5273A1QDBVR (C3716049). Replaces the Hall sensor, 45 mm from the front edge |
| 3.0 V supply, always on | TPS7A0230PDBVR (C3747031, 12,868 in stock, $0.34). Feeds the joystick sensor, the display's logic and the I2C pull-ups. It draws [0.025 uA](https://www.ti.com/lit/ds/symlink/tps7a02.pdf) by itself. The sensor allows 3.6 V at most and our cell reaches 3.65 V on the dock |
| Display supply | TPS610995DRVR, 3.6 V (C2071098), with a 2.2 uH coil. Its enable pin hangs on the sensor supply that PA0 switches, so it is off in standby. Firmware blanks the display by command |
| Cartridge ID and thermistor pull-ups | Stay on the supply that PA0 switches |
| Cartridge plug | 7 pins, 1 mm apart, instead of 4: room for a strain gauge amplifier |
| Added parts cost | About $6 plus the display |

Room, from the parts' outlines: they fill about 75 % of the usable area today. The new parts
would make it about 90 % on the present board, which would probably not route, and about 80 % on
the 56 mm board. The longer plug adds about 2 % more. **This is an estimate, not a layout.** Parts under the display may be 2.6 mm
tall, and 1.7 mm under its frame's ends.

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| PA0 | Sensor supply and display booster, low = on | PB5 | Bridge awake, with a pull-down |
| PA1 | IN2, TIM1_CH4 | PB6 | I2C clock (AF6) |
| PA2 | Charger state | PB7 | I2C data (AF6) |
| PA3 | IN1, TIM1_CH1 | PF0 | Dock present |
| PA4 | Motor current | PF1 | Status light |
| PA5 | Cartridge ID | PF2 | Reset |
| PA6 | Joystick interrupt | PF4 | **Nothing.** Tied low through a resistor |
| PA7 | Cell thermistor | PA13, PA14 | Debug |
| PA12 | Charger off | | |

**PF4 must stay low.** The chip reads it at every reset, and if it is high it starts the built-in
loader or memory instead of our firmware. The brush could then hang, or charge with nothing watching.

No pin is left over. Functions come from the PY32F030 datasheet, pages 31 and 32. PF1 is free for the
light because there is no crystal, and PF0 can wake the chip from the dock.

**Standby, estimated:** about 4 uA for the sensor at 20 looks a second, plus 1 uA typical and 5 uA at
most for the display's logic, on top of the controller. To be measured.

## Printing

No support. Joystick in **TPU**, the rest in PETG.

| Part | Time | Filament |
|---|---:|---:|
| Grip plus | 2 h 18 | 28.8 g |
| Joystick | 4 min | 0.8 g |
| Joystick seat | 2 min | 0.6 g |
| Display frame | 6 min | 1.0 g |

Assembly: put the joystick into the grip from the inside, then the seat behind it, then slide the
grip over the tube, which holds both in place.

`node build.mjs --only handle-plus` in `mechanical` rebuilds it. Its extra sizes are in
`params-plus.json`.

## Next

1. Run the bench rig, to see how much the motor current varies, and draw the bending section for a gauge.
2. Print the grip, seat and joystick and try the feel. This needs no electronics.
3. Then draw the 56 mm board.
