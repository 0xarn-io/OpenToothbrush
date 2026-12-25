# Plus version: display, joystick, speed and force

A sketch of a richer handle, asked for on 2026-12-25. **The case is drawn and checked for
clashes, for the earlier 56 mm board. The circuit is drawn, and the board is not laid out yet.** Nothing has been built. The simple handle and
its [order-ready board](electronics/handle/ORDER.md) stay as they are.

![The handle with a display and a joystick](img/plus-front.png)

The light blue strip is the lit area. The tube is clear, but drawn solid here.

![Cut open: display above the board, joystick magnet above its sensor](img/plus-section.png)

| | Simple handle | Plus version |
|---|---|---|
| Length | 163.3 mm closed | About 16 mm longer, see [Board](#board) |
| Holes in the sealed tube | None | **None** |
| Changed parts | | Grip, tube, chassis and handle board |
| New parts | | Joystick, joystick seat, display frame, magnet, display |
| Cartridges, cell, tail, dock | | The same |

## Display

**First choice for the board:** ER-OLED0.87-1W, 0.87 inch, 128 x 32 dots, 29.0 x 8.7 mm, SSD1316
([datasheet](https://www.buydisplay.com/download/manual/ER-OLED0.87-1_Datasheet.pdf)).
**The case is still drawn for the smaller second choice,** DM-OLED069-642, 0.69 inch, 96 x 16 dots,
26.3 x 8 mm, SSD1306 ([datasheet](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-OLED069-642.pdf)).
The larger one has not been checked in the case yet. The display lies along the handle above the
board, and shows through the clear tube and a window in the grip. That is room for battery,
mode, seconds left and "too hard".

- Both have the same tail: 14 pads, 0.62 mm apart, in the same order, soldered to the board. No connector.
- Both run from the board's 3.3 V supply. The smaller panel allows 3.3 V at least, and the larger one
  asks for 3.5 V for full brightness, so it may be dimmer. **To test** before buying many.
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

## Board

One chip runs everything: an **ESP8684H4X** (ESP32-C2) with Bluetooth and Wi-Fi. The circuit is in
[`electronics/handle-plus`](electronics/handle-plus). KiCad's electrical check finds no errors.
**It is not laid out, built or tested, so do not order it.**

| Item | Choice |
|---|---|
| Size | 15 x **about 72** mm on **2 layers**, an estimate until the layout is done. The handle grows by about 16 mm |
| Controller | ESP8684H4X (LCSC C48929155, 215 in stock, $1.40), 4 x 4 mm, 4 MB flash inside, 40 MHz crystal (C7302016, 18,421 in stock) |
| 3.3 V supply, always on | TPS63900 (C1518762, $0.99). It raises or lowers the cell's voltage and draws [75 nA](https://www.ti.com/lit/ds/symlink/tps63900.pdf) by itself |
| Antenna | Chip antenna AN3216-245 (C2916136, 538 in stock) at the rear end of the board. Three spots for tuning parts |
| Joystick sensor | TMAG5273A1QDBVR (C3716049) |
| Cartridge plug | 7 pins, 1 mm apart: motor +, motor -, ID, ground, 3.3 V, data, clock. The last three are for a strain gauge amplifier. R45 and R46 join its two signal wires and stay unfitted until there is a gauge, so a wet plug cannot block the joystick or display |

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| GPIO0 | Motor current | GPIO7 | Motor bridge IN2 |
| GPIO1 | Display reset, low = reset | GPIO8 | I2C data |
| GPIO2 | Cartridge ID | GPIO9 | I2C clock, and BOOT pad |
| GPIO3 | Cell voltage, halved by two 1 Mohm resistors | GPIO10 | Awake, see below |
| GPIO4 | Dock present, low = on the dock | GPIO18 | Charger off, high = off |
| GPIO5 | Joystick interrupt, low = moved or pressed | GPIO19 | Serial in, RXD pad |
| GPIO6 | Motor bridge IN1 | GPIO20 | Serial out, TXD pad |

No pin is left over.

- **GPIO10, awake.** High wakes the motor bridge and feeds the cartridge ID resistor. A resistor holds it low while the chip starts, so the motor is
  off. The dock also forces the bridge off in hardware.
- **GPIO8 and GPIO9 must be high at a normal start.** The I2C pull-ups do that. Nothing in a cartridge may hold them low.
- **The button always works.** There is no deep sleep. The 3.3 V supply and joystick sensor never turn
  off, and the sensor looks every 20 ms and holds its signal until the chip reads it.
- **Flashing.** A 3.3 V serial adapter goes on the pads. Hold BOOT to ground, touch RESET to ground,
  then release BOOT. Later updates can go over Bluetooth if the firmware supports it.

**Battery safety does not depend on the chip.** The cell protection, the charger's own full-charge
stop and its temperature input work without firmware. The chip can only turn the charger off.

**Temperature.** The charger has its own thermistor on the cell and pauses outside about 3 to 42 C by
itself. The chip has no thermistor. For the 50 C motor stop it reads the board temperature from the
joystick sensor over I2C. The heat of a jammed motor comes from the motor and its bridge, not
the cell, so the board shows it sooner. The sensor's datasheet gives no accuracy
limit for temperature, so the stop must be checked against a thermometer.

**Left out compared with the simple board:** the small controller, status light, charger state signal,
switched sensor supply, second cell thermistor and the Hall switch.

**Standby, estimated:** about 0.2 mA, nearly all of it the ESP in light sleep (140 uA typical). The
sensor needs about 13 uA and the voltage divider under 2 uA. The larger
display needs 3 uA typical and 15 uA at most asleep. Firmware must turn the panel off before sleeping. To be measured.

**The motor pins of the plug are rated [1 A](https://www.jst-mfg.com/product/pdf/eng/eSH.pdf)**, the
same as on the simple board. Starts and jams pass it for under a second. More than 0.9 A
for longer must stop the motor. JST gives no short-time rating, so check the plug's warmth on the bench rig.

**Radio.** Keep Bluetooth off while the motor starts, because both load the cell. The plastic case, cell
and charging coil will shift the antenna, so range must be measured in a closed handle.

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
3. Lay out the board, then lengthen the tube, chassis and grip to fit it.
