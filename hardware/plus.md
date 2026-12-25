# The handle with a display and a joystick

This is the version we are building. Arnau chose it on 2026-12-25: the display sits above the thumb and the
joystick in the middle of the handle, both behind one dark strip. **It exists as drawings only.** Nothing has
been printed, built or tested.

![The handle from the front](img/plus-front.png)

The head is a plain stand-in for the one you buy.

![Cut open: display over the motor, joystick magnet over its sensor](img/plus-section.png)

| | Value |
|---|---|
| Length without the head and shaft | 187.8 mm: 172.8 mm closed handle and 15 mm neck |
| Thickness | 29.5 mm round, 31 mm over the flat face |
| Holes in the sealed tube for display and joystick | **None** |
| Tube | Clear acrylic, 25 x 21 mm, 160.8 mm long |

The motor is turned by 90 degrees, so the display lies over its flat side. The motor holder therefore has one
arm under the motor instead of two beside it, and one M2 screw joins it to the chassis. The grip covers the
whole tube.

## Display

ER-OLED0.87-1W, 0.87 inch, 128 x 32 dots, white, 29.0 x 8.7 mm, SSD1316
([datasheet](https://www.buydisplay.com/download/manual/ER-OLED0.87-1_Datasheet.pdf)). Text stands upright
when the head points up.

- It is taped to the motor's flat side. Its tail, 14 pads 0.62 mm apart, slopes down to the board and is
  soldered there. No connector.
- **There is little room:** 0.3 mm to the tube on paper, and 0.2 mm if every part is at its worst size. Measure
  your motor and tube first. The 0.91 inch display does not fit.
- It runs from the board's steady 3.3 V. The panel's datasheet asks for 3.5 V, its
  [controller](https://www.buydisplay.com/download/ic/SSD1316.pdf) for 3.0 V. It may be dimmer. **To test.**
- **Open:** how readable it is through the dark strip and the curved tube, and how it lasts in a warm, damp
  bathroom beside a warm motor.

## Joystick

A flexible printed nub (TPU) carries a 6 x 2 mm magnet. It slides 0.8 mm up, down, left or right, or presses
in by 1.2 mm. One 3-axis magnetic sensor on the board (TI TMAG5273A1) reads it **through the tube wall**.
Water can reach the nub and drains out at the rear, but there is nothing electrical there and no seal to fail.

| Calculated at the sensor, without the cell's steel can | Sideways field | Field towards the board |
|---|---:|---:|
| At rest | 0 mT | 13 mT |
| Slid 0.8 mm | 1.8 mT | 13 mT |
| Pressed 1.2 mm | 0 mT | 20 mT |

The steel can may raise these by about a third. The sensor resolves about 0.001 mT and the earth gives about
0.05 mT, so the signal is large enough. **To test:** the feel and life of the three printed spring arms, the
field of the motor, and accidental presses while brushing.

How the [firmware](../firmware/plus/README.md#joystick) uses it:

- **Press:** always starts or stops the motor, also from inside the menu.
- **While brushing:** up and down change the speed. Left and right do nothing.
- **With the motor off:** any direction opens the menu. Then left and right choose a setting, and up and down change it.

## Motor speed

No new parts. The bridge already controls the motor by PWM.

- **Oral-B classic:** three steps, about 50, 60 and 70 swings a second. 70 is close to the most the
  motor gives when the cell is low, so the steps go down from there.
- **Sonicare-type:** these run at their own resonance, so the steps change strength, not speed.

## Brushing force

**Motor current is a weak answer.** The board already measures it, but it shows drag, not force. In
the [simulation](../simulation/drive) the same 2.4 N, where Oral-B warns, reads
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
The board is laid out on **2 layers**. KiCad's rule check finds no errors, no open connections and no difference from
the circuit, and the board with its parts does not touch the case.

**Do not order it yet.** Nobody has reviewed the layout, built it or tested it. The parts are listed in
[`bom.csv`](electronics/handle-plus/bom.csv).

![The board, front](img/plus-board-front.png)

![The board in the handle, grip and tube removed](img/plus-inside.png)

**For the reviewer:** the layout was made by a script, not by a person. Look first at the motor and cell copper
(0.3 mm wide at its narrowest places, 1 oz), the supply around U8 and L1, the ground under the crystal and radio, and the antenna, which has
not been tuned.

| Item | Choice |
|---|---|
| Size | 15 x 71.5 mm, 1 mm thick, **2 layers**, parts on one side |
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
- **The button always works.** The chip normally rests in light sleep. By default it goes into deep sleep only when
  the cell is nearly empty, and you can [change that](../firmware/plus/README.md#settings) to never or always. The joystick
  wakes it from both, but it starts a little slower from deep sleep. The 3.3 V supply and joystick sensor never turn
  off, and the sensor looks every 20 ms and holds its signal until the chip reads it.
- **Flashing.** A 3.3 V serial adapter goes on the pads. Hold BOOT to ground, touch RESET to ground,
  then release BOOT. Later updates can go over Bluetooth if the firmware supports it.

**Battery safety does not depend on the chip.** The cell protection, the charger's own full-charge
stop and its temperature input work without firmware. The chip can only turn the charger off.

**Temperature.** The charger has its own thermistor on the cell and stops by itself when the cell reaches about
41 C, 45 C at the very worst. It also waits below about 3 C. These limits only hold with the named part,
**MF52A103F3950, 10k 1 %, LCSC C13879**. A soft printed plug presses it on the middle of the cell, and the
tube holds the plug in place. **Not settled:** what the charger does when the thermistor's wires touch each other.
Test that on the bench before fitting a cell.

The chip has no thermistor. For the 50 C motor stop it reads the board temperature from the joystick sensor
over I2C. The heat of a jammed motor comes from the motor and its bridge, not the cell, so the board shows it
sooner. The sensor's datasheet gives no accuracy limit for temperature, so check the stop against a thermometer.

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

No support. Joystick and thermistor plug in **TPU**, the rest in PETG. Sliced in OrcaSlicer for a Bambu X1
Carbon, 0.20 mm strength profile. Each time includes about 8 minutes of warming up.

| Part | Time | Filament |
|---|---:|---:|
| Grip plus | 3 h 04 | 41.8 g |
| Cartridge plus, the motor holder | 52 min | 8.2 g |
| Chassis plus, lying on its flat side | 35 min | 9.8 g |
| Joystick | 10 min | 0.6 g |
| Joystick seat | 10 min | 0.5 g |
| Thermistor plug | 8 min | 0.4 g |

Neck, tail plug, shims, bearing spacer and the drive parts are the ones in the
[print table](mechanical/README.md#printing). The dark strip is cut from 1 mm smoked acrylic or
polycarbonate: 12.6 mm wide, 55.5 mm long, round ends, one 9 mm hole 8 mm from its rear end.

`node build.mjs --only handle-plus` in `mechanical` rebuilds the case. Its extra sizes are in
`params-plus.json`.

## Assembly

The [build guide](build-guide.md) has the full order. This is what differs for the parts above:

1. Slide the motor into its holder from the rear, flat side up, and put in the shims.
2. Tape the display to the motor's flat side with 0.2 mm tape, tail to the rear.
3. Lay the thermistor in its pocket with its wires forward, and the soft plug behind it. Print the plug 0.4 mm
   longer than drawn (`ntc_plug`), so that the tube presses it in.
4. Screw the chassis to the motor holder with one M2 x 5 screw from below. Slide the board in from the rear.
5. **Solder the display's tail** to the board and check that the display lights up before closing the tube.
6. Glue the magnet into the joystick with epoxy, **either pole down**, and tell the firmware which one.
7. Put the joystick and its seat into the grip from the inside, glue in the dark strip, and slide the grip over
   the tube from the rear.

## Next

1. Print the grip, seat and joystick and try the feel. This needs no electronics.
2. Run the [bench rig](first-print.md) and measure the motor current.
3. Measure a real motor, tube and display before you print the motor holder.
4. Fit the [home-made drive](home-build.md) into this handle. The metal crank is still drawn here.
