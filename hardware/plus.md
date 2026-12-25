# The handle with a display and a touch surface

This is the version we are building. **It exists as drawings only.** Nothing has been printed, built or tested, and
the shape can still change.

![The handle](img/plus-angle.png)

![Cut open, with the names of the parts](img/plus-section.png)

## Case

| Item | Choice |
|---|---|
| Size | 143 mm long without the neck, 28.8 mm wide, 31.7 mm thick |
| Body and neck | Printed in resin. The colour in the pictures is Formlabs Tough 1500 |
| Window | One clear resin part, 15.5 x 57.6 x 2 mm, over display and touch surface. Black from behind, except over the display and the light |
| Grip | Printed in TPU and pushed on from the rear. Choose one whose maker shows skin contact tests |
| Inside parts | Motor holder ("cartridge") and chassis in PETG |
| Main seal | Two 23 x 1.5 mm O-rings between body and motor holder |

The body is one closed cup. It is open at the head end, under the window, and at one small hole for the charging coil's wires. The window
and that hole are glued shut.

**Not solved or not tested**

- Water can stay between grip and body. Pull the grip off to dry it.
- Four neck screws and two side screws can be seen from outside.
- The body is a deep cup, so check in the slicer that it does not trap resin or stick by suction.
- Tough 1500 and the clear resin have maker's tests for skin, not for the mouth. The neck needs its own check.
- The Sonicare-type cartridge does not fit this handle yet.
- Our print check still finds thin spots: 0.4 to 0.5 mm in two small places of the motor holder, and 0.7 mm at the lips that hold the board in the chassis. The motor holder may also need support.

## Charging

The brush lies on its back on a **bought Qi charging pad**. There is no dock to build. The coil, a round 22 mm TDK
WR222230-26M8-G, sits in a pocket in the back of the body under the grip. This place is a proposal and can still change.

**Unproven:** we do not know which pads work. Charging will be slow, and the coil, cell and pad may get warm. Fill the pocket and the wire hole with epoxy. Measure the cell's
temperature on the first charges and stay with them.

## Display

A ready-made [Waveshare 0.91 inch module](https://www.waveshare.com/wiki/0.91inch_OLED_Module), 128 x 32 dots, white on black, 36 x 12.5 mm. Text stands
upright when the head points up.

- Take off its plug. It lies on the board over the motor, on thin tape. Four wires, about 60 mm long, join it to the pads of J9, so that it can go in through the window's opening.
- **Parts on its back may be only about 1.1 mm high**, because the main chip lies below. Check a real module before ordering boards.
- **Its thickness is a guess:** 4.8 mm, one setting (`oled_t`). The maker's drawing does not give it. Measure yours before printing the body. The
  space behind the module's rear end is not final until then.
- Board parts below it must stay under 0.9 mm high.
- **Supply.** It gets the board's steady 3.3 V, but its own small regulator sits in between and loses some of it. The display may be dimmer. **To
  test:** measure the voltage behind the regulator (U2 on the module) with every dot lit. If it is too low, bridge the regulator's input and output.

## Touch surface

![Front of the window with the hollow for the thumb](img/plus-front.png)

There are no buttons and no holes. A small board with five touch pads (up, down, left, right, middle) is glued behind the window, below the
display. A shallow hollow with raised marks lets the thumb find them. The [firmware notes](../firmware/plus/README.md) say what
each touch does.

![The touch board, front and back](img/plus-touch-board.png)

- **Chip:** Microchip MTCH2120, I2C address 0x20. Files: [`electronics/touch`](electronics/touch).
- **Resin over the pads:** 1.25 mm in the hollow, 1.6 mm at the middle mark, 2 mm at the edges. Use thin tape or clear glue between board and window, without air bubbles.
- A ring and a mesh around and behind the pads work as a shield against water and against the motor.

| Channel | Pad | | Channel | Pad |
|---|---|---|---|---|
| 0 | Up | | 4 | Right |
| 2 | Down | | 5 | Middle |
| 3 | Left | | 11 | Shield |

**Nothing about touch has been tested.** Try it before printing a whole handle: behind a 1.25 and a 2 mm piece of clear resin, wet, with foam, and next to
the running motor.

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

![The main board, front and back](img/plus-board.png)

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
| Touch board | Six wires to the pads of J11 |
| Plugs | **None.** Motor, cell, charging coil, display, touch board and force gauge are soldered on, because plugs are too tall |

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| GPIO0 | Motor current | GPIO7 | Motor bridge IN2 |
| GPIO1 | Touch chip reset, low = reset | GPIO8 | I2C data |
| GPIO2 | Drive ID | GPIO9 | I2C clock, and BOOT pad |
| GPIO3 | Cell voltage, halved by two 1 Mohm resistors | GPIO10 | Awake, see below |
| GPIO4 | Charging power present, low = on the pad (DOCK_N) | GPIO18 | Charger off, high = off |
| GPIO5 | Touch chip signal, low = something changed | GPIO19 | Serial in, RXD pad |
| GPIO6 | Motor bridge IN1 | GPIO20 | Serial out, TXD pad, and the lights |

No pin is left over.

- **GPIO1 and GPIO5** each have 10k to 3.3 V on the main board. The touch chip shares the I2C lines with the force amplifier and the display.
- **R51 names the drive:** 10k is drive A (Oral-B classic), 3.3k is drive B (Sonicare-type). The drive is soldered in, so the board cannot notice a
  change by itself. **Swap R51 when you swap the drive.** The value is printed on the board.
- **GPIO10, awake.** High wakes the motor bridge and feeds the drive ID resistor. A resistor holds it low while the chip starts, so the motor is
  off. Charging power also forces the bridge off in hardware.
- **GPIO8 and GPIO9 must be high at a normal start.** The I2C pull-ups do that.
- **The touch surface stays awake.** The main chip normally rests in light sleep, and the touch chip wakes it through GPIO5. By default it goes into deep sleep only when the cell is
  nearly empty, and you can [change that](../firmware/plus/README.md#settings) to never or always.
- **Flashing.** A 3.3 V serial adapter goes on the pads. Hold BOOT to ground, touch RESET to ground,
  then release BOOT. Later updates can go over Bluetooth if the firmware supports it.

**Battery safety does not depend on the chip.** The cell protection, the charger's own full-charge
stop and its temperature input work without firmware. The chip can only turn the charger off.

**Temperature.** The charger has its own thermistor on the cell and stops by itself when the cell reaches about
41 C, 45 C at the very worst. It also waits below about 3 C. These limits only hold with the named part,
**MF52A103F3950, 10k 1 %, LCSC C13879**. A soft printed plug presses it on the middle of the cell, and the
body holds the plug in place. **Not settled:** what the charger does when the thermistor's wires touch each other.
Test that on the bench before fitting a cell.

For the 50 C motor stop the firmware reads the main chip's own
temperature. The chip sits at the head end, far from the motor bridge, so check the stop against a thermometer.

**Standby, estimated:** about 0.2 mA, nearly all of it the ESP in light sleep (140 uA typical). The touch chip adds to this. To be measured.

**Radio.** Keep Bluetooth off while the motor starts, because both load the cell. The case, display, cell
and charging coil will shift the antenna, so range must be measured in a closed handle.

### To measure on the first board

1. The display's voltage and brightness, as described above.
2. Current asleep, with nothing touched and with a finger resting on the pads.
3. Motor current at the start and jammed, and how warm the bridge and its tracks get.
4. Charging current and cell temperature. Do not leave a cell charging alone.
5. Bluetooth range, first open on the bench and then in the closed handle.
6. The two lights at 3.3 V, the lowest voltage they are rated for: every colour, with the motor starting and with the cell nearly empty.
7. The charging coil's capacitors C16, C17 and C19. Their values are calculated, not measured.
8. The 3.3 V supply when the motor starts, with a nearly empty cell. **Below 3.0 V the touch chip restarts.**
9. Touch, dry, wet and with foam, with the motor off and running.

## Printing

Files are in [`mechanical/stl`](mechanical/stl). Nobody has printed them yet, so start with the test cup.

| Part | Material | Note |
|---|---|---|
| `test-cup`, `test-window-0.1`, `test-window-0.2` | Same resins as body and window | The real window joint with two gaps. Glue it, fill the cup with water and look for leaks |
| `body`, `neck-plus`, `seal-bush` | Tough resin | |
| `window`, `light-bar` | Clear resin | |
| `cartridge-plus`, `chassis-plus`, `bearing-block`, `shaft-stop`, `slotted-rocker`, `slot-crank-plus`, `motor-shim`, `motor-shim-2` | PETG | The crank is 1.5 mm shorter than the one for the bench rig |
| `grip-plus`, `thermistor-plug` | TPU | |

**Idea for the window, untested:** wash and dry both parts, join them with a little liquid clear resin and cure them together. The black colour behind it goes on last, because it stops the
curing light. The backup is epoxy.

Assembly is in the [build guide](build-guide.md).
