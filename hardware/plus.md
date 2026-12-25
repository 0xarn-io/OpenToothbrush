# The handle with a display and five buttons

This is the version we are building. **It exists as drawings only.** Nothing has been printed, built or tested, and
the shape can still change.

**The case files in `mechanical` still show the earlier handle with a joystick.** The new body, neck and grip are being drawn.

## Display

A ready-made [Waveshare 0.91 inch module](https://www.waveshare.com/wiki/0.91inch_OLED_Module), 128 x 32 dots, white on black, 36 x 12.5 mm. Text stands
upright when the head points up.

- Take off its plug. It lies on the board over the motor, on thin tape, and four short wires join it to the pads of J9.
- **Its thickness is a guess:** 4.8 mm, one setting (`oled_t`). The maker's drawing does not give it. Measure yours before printing the body. The
  space behind the module's rear end is not final until then.
- Board parts below it must stay under 0.9 mm high.
- **Supply.** It gets the board's steady 3.3 V, but its own small regulator sits in between and loses some of it. The display may be dimmer. **To
  test:** measure the voltage behind the regulator (U2 on the module) with every dot lit. If it is too low, bridge the regulator's input and output.

## Buttons

Five small switches (Panasonic EVPAA102K) sit on the board: OK in the middle, and up, down, left and right. A black rubber pad printed
in Formlabs Flexible 80A covers them. The [firmware notes](../firmware/plus/README.md) say what each button does.

**The pad is the seal.** The body has holes under it for the switches. Two ribs around the pad's edge press sideways on the wall of its pocket. A
frame with a hook at one end and one M2 x 4 screw at the other keeps it in, so a worn pad can be changed. The rubber keeps only part of its spring when it is squeezed for long, so test the seal again after some days.
Flexible 80A has not been tested for skin contact.

## Force and light

An aluminium strip inside the sealed front bends a little when you press the brush on your teeth. A strain gauge on it measures the force, and the
NAU7802 amplifier on the board reads it. Two WS2812B-2020 lights shine through a bar above the display. The light only judges the force, and it stays dark when the gauge is
missing or not calibrated.

Motor current alone would not do: in the [simulation](../simulation/drive) the same 2.4 N reads 0.32, 0.56 or 0.80 A, depending
on how slippery the bristles are (figures for the earlier linkage).

## Motor speed

The bridge controls the motor by PWM.

- **Oral-B classic:** three steps, about 50, 60 and 70 swings a second. 70 is close to the most the
  motor gives when the cell is low, so the steps go down from there.
- **Sonicare-type:** these run at their own resonance, so the steps change strength, not speed.

## Board

One chip runs everything: an **ESP8684H4X** (ESP32-C2) with Bluetooth and Wi-Fi. The files are in
[`electronics/handle-plus`](electronics/handle-plus). KiCad's checks find no errors, no open connections and no difference from the circuit.

**Do not order it yet.** Nobody has reviewed the layout, built it or tested it. The [order notes](electronics/handle-plus/ORDER.md) are
ready for that review.

![The board, front and back](img/plus-board.png)

**For the reviewer:** the layout was made by scripts, not by a person. Look first at the radio trace from U7 to AE1 and the ground below it, the motor and cell copper, the
supply around U8 and L1, and the charging part around U5 and U6. The antenna has not been tuned. The clock lines run on the front, and one short 3.3 V
track crosses below them on the back.

| Item | Choice |
|---|---|
| Size | 17 x 105.5 mm, 1 mm thick, **2 layers**, parts on one side |
| Controller | ESP8684H4X (LCSC C48929155), 4 x 4 mm, 4 MB flash inside, 40 MHz crystal (C7302016) |
| 3.3 V supply, always on | TPS63900 (C1518762). It raises or lowers the cell's voltage and draws [75 nA](https://www.ti.com/lit/ds/symlink/tps63900.pdf) by itself |
| Antenna | Chip antenna AN3216-245 (C2916136) at the head end of the handle. Three spots for tuning parts |
| Motor bridge | HR8833MTE |
| Force amplifier | NAU7802SGI (C2614351) |
| Lights | Two WS2812B-2020-V6 (C52917434) |
| Plugs | **None.** Motor, cell, charging coil, display and force gauge are soldered on, because plugs are too tall |

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| GPIO0 | Motor current | GPIO7 | Motor bridge IN2 |
| GPIO1 | Up, down, left, right, by level | GPIO8 | I2C data |
| GPIO2 | Drive ID | GPIO9 | I2C clock, and BOOT pad |
| GPIO3 | Cell voltage, halved by two 1 Mohm resistors | GPIO10 | Awake, see below |
| GPIO4 | Dock present, low = on the dock | GPIO18 | Charger off, high = off |
| GPIO5 | OK, low = pressed | GPIO19 | Serial in, RXD pad |
| GPIO6 | Motor bridge IN1 | GPIO20 | Serial out, TXD pad, and the lights |

No pin is left over.

- **The four directions share GPIO1.** It has 100k to 3.3 V. Up joins it to ground directly, down through 5.1k, left through 12k and right
  through 22k. OK has its own pin with 10k to 3.3 V, so that a little moisture does not count as a press.
- **R51 names the drive:** 10k is drive A (Oral-B classic), 3.3k is drive B (Sonicare-type). The drive is soldered in, so the board cannot notice a
  change by itself. **Swap R51 when you swap the drive.** The value is printed on the board.
- **GPIO10, awake.** High wakes the motor bridge and feeds the drive ID resistor. A resistor holds it low while the chip starts, so the motor is
  off. The dock also forces the bridge off in hardware.
- **GPIO8 and GPIO9 must be high at a normal start.** The I2C pull-ups do that.
- **The buttons always work.** The chip normally rests in light sleep. By default it goes into deep sleep only when the cell is nearly
  empty, and you can [change that](../firmware/plus/README.md#settings) to never or always. The buttons wake it from both.
- **Flashing.** A 3.3 V serial adapter goes on the pads. Hold BOOT to ground, touch RESET to ground,
  then release BOOT. Later updates can go over Bluetooth if the firmware supports it.

**Battery safety does not depend on the chip.** The cell protection, the charger's own full-charge
stop and its temperature input work without firmware. The chip can only turn the charger off.

**Temperature.** The charger has its own thermistor on the cell and stops by itself when the cell reaches about
41 C, 45 C at the very worst. It also waits below about 3 C. These limits only hold with the named part,
**MF52A103F3950, 10k 1 %, LCSC C13879**. A soft printed plug presses it on the middle of the cell, and the
body holds the plug in place. **Not settled:** what the charger does when the thermistor's wires touch each other.
Test that on the bench before fitting a cell.

The joystick sensor used to give the board temperature for the 50 C motor stop. That sensor is gone, and the firmware now reads the main chip's own
temperature. The chip sits at the head end, far from the motor bridge, so check the stop against a thermometer.

**Standby, estimated:** about 0.2 mA, nearly all of it the ESP in light sleep (140 uA typical). A stuck OK button adds about 0.33 mA. To be measured.

**Radio.** Keep Bluetooth off while the motor starts, because both load the cell. The case, display, cell
and charging coil will shift the antenna, so range must be measured in a closed handle.

### To measure on the first board

1. The display's voltage and brightness, as described above.
2. Current asleep, with nothing pressed and with OK held.
3. Motor current at the start and jammed, and how warm the bridge and its tracks get.
4. Charging current and cell temperature. Do not leave a cell charging alone.
5. Bluetooth range, first open on the bench and then in the closed handle.
6. The two lights at 3.3 V, the lowest voltage they are rated for: every colour, with the motor starting and with the cell nearly empty.
7. The charging coil's capacitors C16, C17 and C19. Their values are calculated, not measured.
