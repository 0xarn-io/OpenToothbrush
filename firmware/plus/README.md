# Display version

One **ESP8684H4X** (ESP32-C2, 4 MB flash) runs the motor, charging, touch pads, display and Bluetooth.
The board is described in `hardware/plus.md`. This is the only version still being developed.

**State on 2026-12-26:** everything below is written, except changing settings and updates over Bluetooth,
and the Bluetooth choice "Always". The shared code, settings, menu and
touch gestures are tested on a PC. The chip layer compiles on GitHub. **Nothing has run on a chip.**

![What the display shows](screens.png)

These pictures come from the tests (`tests <folder>` writes them), not from a real display. The screen stands upright: 64 dots wide and 128 tall,
about 15 x 29 mm. Six letters fit side by side, about 3.7 mm tall, so every word on it has at most six. The digits of the time are about 8 mm tall.

## Touch

There are no buttons. Five touch pads sit behind the case in a cross of 15 x 17.5 mm, about the size of a thumb tip. A Microchip MTCH2120 reads them.

| | Motor off | Brushing |
|---|---|---|
| Tap twice | **Start** | Stop |
| Tap once | Wake the screen | **Stop** |
| Swipe up or down | Open the menu, then change the setting | Speed |
| Swipe left or right | Open the menu, then choose the setting | Nothing |
| Hold | Nothing | Stops after 8 seconds |

Starting is hard on purpose and stopping is easy. A start needs two short taps, each under half a second and at most 0.4 seconds apart, in about the same place and as strong as a
finger. One tap anywhere stops.

**What stops the motor**

| Reason | After |
|---|---|
| A tap | About 0.1 s after lifting the finger |
| The touch chip or the I2C bus doesn't answer, or the chip restarts | 0.1 s |
| The touch chip keeps adjusting itself | 0.5 s |
| Pads covered without a break, by a thumb or water | "Lift thumb" after 3 s, stop after 8 s |
| All readings stand completely still, so the touch chip hangs | 10 s, and the touch chip is reset |
| Power from a charging pad | At once, by the board as well |
| Brushing time | 1 to 2.5 minutes |
| Motor guard, in a timer interrupt that needs neither the touch chip nor the bus | 3 minutes |

- **After any of these, only a new double tap starts it again.** A held touch never does, nor one that was there at power-on or when the touch chip came back.
- **The gap that remains:** if the touch chip answers and its readings move, but it doesn't feel the finger, a tap can't stop the motor. It then runs until the brushing time ends.
  The charging pad still stops it.
- **Water:** the chip has no signal that says "wet". A film looks the same as a resting thumb here, so both get the same 8 seconds.
- **Swipes** are worked out from how the signal moves between the pads, because a thumb covers most of them at once. The case is thicker over the outer pads, so those
  count 1.5 times and have a lower threshold.
- **All times, distances and thresholds are first guesses,** at the top of `plus/touch.c` and in `plus/touch.h`. The PC tests use a simple round fingertip, not measured signals.
  With it, about 1 gesture in 10,000 is missed or misread, mostly quick, light taps. That says nothing yet about real fingers.

| Pad | Touch chip channel |
|---|---|
| Up, down, left, right, middle | 0, 2, 3, 4, 5 |
| Shield ring | 11 |
| Not connected: outputs, driven low | 1, 6, 7, 8, 9, 10 |

The chip's address is 0x20 (ADDR_SEL to ground). INT goes to GPIO5 and RESET to GPIO1, each with 10k to 3.3 V. The firmware writes the chip's settings into it once, at the first start.
After changing any of them, raise `VERSION` in `touchpad.c`. At every start the firmware reads the settings back and compares them.
It doesn't use the chip's CRC or its setting `REBURST_NONE`, because Microchip's [errata](https://onlinedocs.microchip.com/oxy/GUID-504B0E59-14EF-4D4E-AEFE-EC00B1ECAB8C-en-US-5/GUID-63D00371-E675-43D1-97AF-F7D0D942D74B.html) lists a fault for each.

**Asleep,** the touch chip watches all pads as one, 10 times a second, and wakes the main chip. Once a minute the main chip checks that the touch chip still answers, and resets
it if not. In deep sleep it does so every 30 minutes. Setting the brush on a charging pad also resets the touch chip.

## Travel lock

For a bag. **On:** choose "Travel lock" in the menu and swipe up. **Off:** swipe right, then left within 3 seconds, or put the brush on a charging pad.

While it is on, the motor can't start, the screen stays dark until a swipe to the right, and the chip uses deep sleep. The lock is kept in flash, so it survives an empty cell.
Unlocking doesn't start the motor.

## Settings

Changed from the menu, and later over Bluetooth. Standard choices are in bold.
**Bluetooth "Always" isn't written yet,** so the menu doesn't offer it. The chip has to sleep between radio signals for that, which needs a real board.

| Setting | Choices | Effect on the battery |
|---|---|---|
| Speed | Gentle (50 Hz), Medium (60 Hz), **Normal (70 Hz)** | Small. Current stays about the same, at a lower voltage |
| Brush time | 1 min, **2 min**, 2.5 min | Brushing uses about 6 mAh a minute |
| Bluetooth | Off, **After use**, Always | "After use" means a few minutes, about 1 to 2 mAh a day. "Always" adds about 60 mAh a day: a charge then lasts about 6 days instead of 20 |
| Screen stays on | 5 s, **10 s**, 20 s after the last touch | Under 1 mAh a day |
| Motor dips | Off, **On** | None. Only shown with a strain gauge |
| Least press | 50 g, **80 g**, 110 g | None. Only shown with a strain gauge |
| Most press | 150 g, 200 g, **250 g** | None. Only shown with a strain gauge |
| Deep sleep | Never, **Nearly empty**, Always | "Always" saves about 3 to 4 mAh a day, so about 23 days instead of 20. A touch still wakes it, but it starts a little slower, so it may need a third tap |

All battery figures are estimates for a 600 mAh cell and brushing twice a day. The cell only guarantees 480 mAh, about a fifth less.

- **Speed changes at once,** also with up and down while brushing. Brushing time changes from the next start.
- On Sonicare-type heads the speed setting changes strength, because the frequency must stay at the head's own.
- **Not in the settings:** motor current, temperature, charging and cell voltage limits, and the 3 minute motor guard.
- 2.5 minutes is the longest choice because of that guard.
- An invalid or damaged stored setting falls back to the standard choice.
- Settings are saved only while the motor is off.

## How it fits together

| Part | Path |
|---|---|
| Brushing, faults, charging, motor limits | `core/` |
| Settings and conversion of readings | `plus/` |
| Menu, drawing, what a phone can read | `plus/` |
| Chip layer | `port/esp32c2/` |
| Updates and settings over Bluetooth | planned |

The menu and Bluetooth can ask for a speed level or a session length. They can't drive the motor or change a limit.
Bluetooth can't start the motor. Pairing has to be opened by touch.

Build it with ESP-IDF 6.1.1: `idf.py build` in `port/esp32c2`. GitHub also builds it for every pull request.
Bluetooth uses the NimBLE library that comes with it.

**Display:** a 1.3 inch OLED module, 64 x 128, on four wires (I2C, address 0x3C). These modules come with one of two chips. `SCREEN_CHIP` in `board.h` chooses:

| Chip | State |
|---|---|
| **SH1107** (standard) | Set up with the values of [Adafruit's](https://github.com/adafruit/Adafruit_SH110x) and [u8g2's](https://github.com/olikraus/u8g2) drivers for 64 x 128 panels |
| SSD1312 | Set up from its datasheet. Less certain: the picture may be mirrored or dim on the first try |

A module without its picture, or with one that is shifted, probably has the other chip or another row offset (`0xD3, 0x60` in `display.c`).
The module has no reset line, so the firmware switches it off and sets it
up from the start after every restart. While it is on, everything is sent again every 2 seconds, so it also comes back after a short dip of its supply.
The supply for the dots is switched off whenever the display is.
To turn the picture by 180 degrees, change `SCREEN_TURNED` in `board.h`.
The brush works the same if the display is missing or fails.

**First bench test:** a development board with an ESP32-C2, the display module and an MTCH2120 with five pads and a shield, wired to the pins in
`port/esp32c2/main/board.h`. Many C2 boards have a 26 MHz crystal. For those, set `CONFIG_XTAL_FREQ_26=y` instead of 40.
Serial output is on the TXD pin that is also used for flashing.

## Are you pressing right?

The screen and the motor tell how hard you press. There is no separate light.

| Pressure | Screen | Motor |
|---|---|---|
| Right | "Just right", with a tick and the time left | Steady |
| **Too hard** | "Press softer" in larger letters. The whole screen **blinks** twice a second | **Two short dips** in speed, again every 3 seconds or so |
| Too light | "Press more" | Steady |
| In the air, or **not known** | Only the time left | Steady |

- **The dips** last 0.15 s each and take away a quarter of the drive. In simulation the brush then slows by about a third to a half, but never stops. The pause
  every 30 seconds is one longer stop, so the two feel different. "Motor dips" in the menu switches them off. The screen still warns then.
- **During a dip the pressure isn't judged,** because the slower motor changes both the gauge's reading and the motor's load. All motor limits stay active.
- **The strain gauge decides.** The motor's load only tells brushing from running in the air. In our simulation it shows how slippery the bristles are at least
  as much as how hard you press.
- **It never says "right" without a reason.** Only the time is shown if there is no gauge, if the gauge fails, stands still or was never calibrated, or if
  the gauge feels pressure while the motor runs as if in the air.
- **It judges pressure only,** not where or how well you brush.
- The limits, 80 to 250 g (0.8 to 2.5 N), are close to those of Oral-B's iO brushes. A change has to last half a second, so that the words don't flicker.

**Calibration,** once for each brush, with a kitchen scale. Choose the speed you brush at first, then "Set gauge" at the end of the menu:

1. Swipe up. Lay the brush down untouched, swipe up again and wait.
2. Press the brush head on the scale until it shows 200 g. Swipe up, and hold it there for about 2 seconds.
3. Hold the brush in the air and tap twice. After about 4 seconds the screen says "Gauge is set".

Swiping down, or leaving the page, gives up and keeps the old calibration. So does a failed step.
At each start the zero is corrected by up to 30 g if the brush runs in the air for the first two seconds or so. A larger difference is ignored, because
then you are probably pressing already.

**Part:** a NAU7802 amplifier for the strain gauge.

## After changing the motor

The motor is a common 130 size toy motor, so you can replace it yourself. Motors from different sellers run faster or slower at the same voltage. With fixed
values, a 13,000 rpm motor would brush at about 58 swings a second in our PC model and a 17,000 rpm one at about 75, instead of 67. So let the brush set itself up, once:

1. Choose "Set motor" in the menu and swipe up.
2. Hold the brush in the air and tap twice. The motor runs, and the brush measures and corrects its speed for about 5 to 10 seconds.
3. The screen says "Motor is set". In the PC model all three motors then brush at 65 to 68.

- **It needs no extra part.** The motor's current has a small ripple, 6 times in each turn, because the motor's brushes switch between its windings. The firmware looks for
  that ripple and works out the speed from it. It expects a motor with 3 poles, which is usual for this size.
- **If it isn't sure, it changes nothing** and says "Motor not set". The brush still works, with the values from before. That also happens with a motor that is more than about 25 % off,
  or if the brush touches something hard enough.
- **Never tried on a real motor.** In the PC model the ripple has to be about 3 % of the motor's voltage or more. If real ones are weaker, the simplest other way is a
  small magnet on the printed ring gear and a Hall sensor. That needs one more part and a free pin, and the chip has none left.
- If the force gauge is calibrated, the new motor's current in the air is stored as well. So the gauge doesn't have to be calibrated again.
- **"Gear slips":** in a hard jam the small gear is meant to slip on the motor's shaft, to protect the crank. The motor then turns without the brush. Once "Set motor"
  has run, the firmware knows the current in the air. If it stays more than a quarter below that for 1.5 seconds, the screen says "Gear slips". Before that there is no warning. It
  only warns and doesn't stop the motor. A gear that slips but still rubs may go unnoticed.
- Only motors with the 9:22 gears are handled. Another ratio needs other values in `core/cartridge.c`.

## Bluetooth

A paired phone can **read** the last session, the battery and problems. It can't change or start anything.

- **On** for 2 minutes after brushing. It switches off completely before the chip sleeps.
- **Switched off when the motor starts.** The motor doesn't wait for it, so both can overlap for a moment.
- **Pairing:** choose "Pair phone" in the menu and swipe up. The brush is open for pairing for 1 minute and shows a new 6 digit code to type on the
  phone. At any other time, pairing is refused.
- **To read it without an app:** use a general Bluetooth tool such as nRF Connect. The name is "Open Toothbrush", the service
  `6820bd24-0f5f-47b1-9320-e1d59b117764` and the value `e18a1fc4-d398-405c-96d7-fb3d6876a936`. `plus/link.h` describes its 15 bytes.
- **Privacy:** while it is on, anyone nearby can see the name and a fixed address, but no brushing data.

## How it differs from the first, simple board

- **Sleep:** light sleep, which keeps memory and wakes on a touch or a charging pad.
- **Deep sleep:** forgets everything and starts the program again. Starting takes about
  0.3 seconds or more, so the first tap may be missed. Never used on a charging pad. In light sleep the chip looks at the cell once an hour, and moves to
  deep sleep when it is nearly empty (below 3.1 V), if the setting allows it.
- **Motor guard:** the same guard, in a timer interrupt that keeps running while flash is written.
- **Motor current:** read with averaging instead of in step with the PWM. The board's 100 us filter makes that possible. While "Set motor" measures, the samples
  sit on a fixed 250 us grid, which is exactly 5 PWM cycles, so the PWM's own ripple stays out of them.
- **The 100 nF capacitor across the motor** adds a short pulse at each PWM edge. Calculated, it reads as about 10 mA more motor current, which changes neither the
  1.2 A rule nor the motor's ripple near 1 kHz. Check that the driver doesn't take the pulse for a short.
- **"Full":** worked out from the cell voltage, because the charger's own signal isn't wired to the chip. The 5 hour limit stays.
- **Temperature:** the firmware reads the chip's own sensor, which measures **the chip, not the board or the cell**. After a failed or impossible
  reading the motor doesn't start, and a running motor or a charge stops. The chip sits at the head end, far from the motor bridge, so the 50 °C
  stop is a check that the whole handle isn't too warm. **It doesn't protect the bridge.** The current limits do that: above 0.95 A for 0.3 seconds, or
  above 1.2 A for 5 ms, the motor stops. In the first second after a start, 0.95 A is allowed for 0.5 seconds, and up to 1.8 A at once.
- **Charging too hot or cold:** the charger's own thermistor sits on the cell and comes first, without the chip. As a second check the firmware pauses
  charging below 5 °C or above 45 °C on the chip. While charging, the chip is usually warmer than the cell. So the upper limit acts early and may pause a
  charge that was fine, and the lower one is only a rough check once the chip has warmed up. To be measured.
- **Radio:** off while the motor runs, at 0 dBm (1 mW).

## To measure on a board

1. Which way up the picture is, and whether each swipe does what its direction says. How well the small letters can be read through the case.
2. Time from the second tap to the motor starting, awake and asleep.
3. Standby current, and current with Bluetooth on.
4. Motor current reading against a meter.
5. How far the chip's temperature reads above the board and above the cell, right after waking, brushing, charging and with Bluetooth on. Then set
   `CHIP_WARMER_C` in `plus/readings.c`, which is 0 until then: the upper limits act early and the lower ones late.
6. The cell voltage at the end of a charge, which decides when the screen says "full".
7. Whether a current of 1.8 A can be read before the driver limits, which it may do from 2.0 A. Speed at each level, with a phone's slow motion video or a sound spectrum app. How strong the motor's ripple is and whether "Set motor" finds it, with two or three
   motors from different sellers. Whether one step of the main loop stays below 0.25 ms while it measures: it needs the rest for the samples.
8. How long the radio takes to switch off when the motor starts, and whether the supply holds up meanwhile.
9. The dips: whether they can be felt with each drive and at each speed, and whether the motor speeds up again without coming near a current limit. Depth and
   slopes are `CFG_DIP_...` in `core/config.h`, lengths `DIP_...` in `plus/coach.c`.
10. The strain gauge: counts for 200 g, noise with the motor running, drift with temperature, and whether 3.0 V for the bridge is stable from a 3.3 V supply.
    At that voltage the amplifier's inputs must sit in the middle, at 1.5 V, with no room to spare.
11. Motor current in the air and on teeth, at every speed. One calibration has to fit them all, or it needs one for each speed.
12. Standby current of the amplifier. Its datasheet says at most 1 uA.
13. The display module: its supply behind its own regulator with every dot lit and while it blinks between normal and inverted, its standby current, and whether it comes back after a short dip.
14. The touch pads. First the charge delay, `CHARGE_DELAY` in `touchpad.c`: compare the signal of a finger at 30, 25, 20, 15, 10, 5 and 0, take the lowest
    that loses almost nothing, and add 20 %. It is 15 until then, a guess for the 100k resistors. Above about 25, raise the 20 ms between measurements too.
    Then, through the real case: the signal of a finger on each pad, then `touch_scale` and `TOUCH_LEVEL`. Taps and swipes with large and small thumbs, and with wet hands.
    Whether a touch on the down pad also shows as left, up, right or middle, because their lines pass behind it, and the
    same for the left pad on up, and the middle pad on right. The tests assume 10 %. In the PC tests, swipes start to be missed
    more often from about 15 %.
    What a resting thumb, toothpaste foam, a wet case and running water do. Noise with the motor running at every speed, and with Bluetooth and charging on.
    Whether both sleep modes end on a touch, whether the chip keeps its settings, whether its unused channels are really outputs (the datasheet contradicts itself), and its standby current (about 26 uA by its datasheet, probably more with the charge delay).
    Whether its supply stays above 3.0 V when the motor starts: below that it restarts, which stops the motor.
15. How warm the motor bridge, the motor and the cell get: a full session pressed just below the 0.95 A limit, and several jams in a row.
