# Display version

One **ESP8684H4X** (ESP32-C2, 4 MB flash) runs the motor, charging, joystick, display, light and Bluetooth.
The board is described in `hardware/plus.md`. This is the only version still being developed.

**State on 2026-12-25:** everything below is written, except changing settings and updates over Bluetooth,
and the Bluetooth choice "Always". The shared code, settings, menu and
joystick are tested on a PC. The chip layer compiles on GitHub. **Nothing has run on a chip.**

![What the display shows](screens.png)

These pictures come from the tests (`tests <folder>` writes them), not from a real display. The screen stands upright: 32 dots wide and 128 tall,
about 5.6 x 22 mm. Only six small letters fit side by side, so every word on it has at most six and the times are large digits.

## Joystick

| | Motor off | Brushing |
|---|---|---|
| Press | Start | Stop |
| Up, down | Open the menu, then change the setting | Speed |
| Left, right | Open the menu, then choose the setting | Nothing |

A press always starts or stops the motor, also from inside the menu.

## Settings

Changed from the joystick menu, and later over Bluetooth. Standard choices are in bold.
**Bluetooth "Always" isn't written yet,** so the menu doesn't offer it. The chip has to sleep between radio signals for that, which needs a real board.

| Setting | Choices | Effect on the battery |
|---|---|---|
| Speed | Gentle (50 Hz), Medium (60 Hz), **Normal (70 Hz)** | Small. Current stays about the same, at a lower voltage |
| Brush time | 1 min, **2 min**, 2.5 min | Brushing uses about 6 mAh a minute |
| Bluetooth | Off, **After use**, Always | "After use" means a few minutes, about 1 to 2 mAh a day. "Always" adds about 60 mAh a day: a charge then lasts about 6 days instead of 20 |
| Screen stays on | 5 s, **10 s**, 20 s after the last press | Under 1 mAh a day |
| Light | Off, **On** | Small. Only lit while brushing |
| Least press | 50 g, **80 g**, 110 g | None. Only shown with a strain gauge |
| Most press | 150 g, 200 g, **250 g** | None. Only shown with a strain gauge |
| Deep sleep | Never, **Nearly empty**, Always | "Always" saves about 3 to 4 mAh a day, so about 23 days instead of 20. The joystick still wakes it, but it starts a little slower |

All battery figures are estimates for a 600 mAh cell and brushing twice a day. The cell only guarantees 480 mAh, about a fifth less.

- **Speed changes at once,** also with joystick up and down while brushing. Brushing time changes from the next start.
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

The joystick, menu and Bluetooth can ask for a speed level or a session length. They can't drive the motor or change a limit.
Bluetooth can't start the motor. Pairing has to be opened with the joystick.

Build it with ESP-IDF 6.1.1: `idf.py build` in `port/esp32c2`. GitHub also builds it for every pull request.
Bluetooth uses the NimBLE library that comes with it.

**Display:** the Waveshare 0.91 inch OLED module, 128 x 32, SSD1306, on four wires. It has no reset line, so the firmware switches it off and sets it
up from the start after every restart. While it is on, everything is sent again every 2 seconds, so it also comes back after a short dip of its supply.
The panel's own supply is limited to 7.5 V and is switched off whenever the display is.
To turn the picture by 180 degrees, change `SCREEN_TURNED` in `board.h`.
The brush works the same if the display is missing or fails.

**First bench test:** a development board with an ESP32-C2, the Waveshare display module and a TMAG5273A1 breakout, wired to the pins in
`port/esp32c2/main/board.h`. Many C2 boards have a 26 MHz crystal. For those, set `CONFIG_XTAL_FREQ_26=y` instead of 40.
For serial output, build with `idf.py -DBENCH_LOG=1 build`. The light shares that pin and stays dark then.
If the joystick sensor sits differently on the breakout, change `JOY_TO_HEAD` and `JOY_TO_RIGHT` in `plus/joystick.h`.

## The light: are you brushing well?

A light bar above the screen, lit by two small RGB LEDs (NeoPixels), shows how hard you press. The screen says the same in words.

| Light | Screen | Meaning |
|---|---|---|
| Steady green | Just right | Pressure between the two limits |
| **Blinking** red | Press softer | Too hard |
| Steady, very dim white | Press more | Touching the teeth too lightly |
| Dark | Time left | In the air, switched off, or **not known** |

Colour is never the only sign: only "too hard" blinks, and "too light" is much dimmer than "right".

- **The strain gauge decides.** The motor's load only tells brushing from running in the air. In our simulation it shows how slippery the bristles are at least
  as much as how hard you press.
- **It never says "right" without a reason.** It stays dark if there is no gauge, if the gauge fails, stands still or was never calibrated, or if
  the gauge feels pressure while the motor runs as if in the air.
- **It judges pressure only,** not where or how well you brush.
- The limits, 80 to 250 g (0.8 to 2.5 N), are close to those of Oral-B's iO brushes. A change has to last half a second, so that the light doesn't flicker.

**Calibration,** once for each brush, with a kitchen scale. Choose the speed you brush at first, then "Set gauge" at the end of the menu:

1. Push up. Leave the brush untouched, push up again and wait.
2. Press the brush head on the scale until it shows 200 g. Push up, and hold it there for about 2 seconds.
3. Hold the brush in the air and press to start. After about 4 seconds the screen says "Gauge is set".

Pushing down, or leaving the page, gives up and keeps the old calibration. So does a failed step.
At each start the zero is corrected by up to 30 g if the brush runs in the air for the first two seconds or so. A larger difference is ignored, because
then you are probably pressing already.

**Parts:** two WS2812B-2020-**V6** in a chain and a NAU7802 amplifier. Older WS2812B types don't work well from 3.3 V and use too much current when dark.
The LEDs share the pin that is used for flashing (TXD), so they flicker while flashing. At power-on the chip prints a few lines there, which can light them for
a moment, until the firmware clears them as its first step. Waking from the normal light sleep doesn't print anything. The text can be switched off for good
with the chip's one-time UART_PRINT_CONTROL eFuse. The firmware doesn't do that by itself, because it can't be undone.

## Bluetooth

A paired phone can **read** the last session, the battery and problems. It can't change or start anything.

- **On** for 2 minutes after brushing. It switches off completely before the chip sleeps.
- **Switched off when the motor starts.** The motor doesn't wait for it, so both can overlap for a moment.
- **Pairing:** choose "Pair phone" in the menu and push the joystick up. The brush is open for pairing for 1 minute and shows a new 6 digit code to type on the
  phone. At any other time, pairing is refused.
- **To read it without an app:** use a general Bluetooth tool such as nRF Connect. The name is "Open Toothbrush", the service
  `6820bd24-0f5f-47b1-9320-e1d59b117764` and the value `e18a1fc4-d398-405c-96d7-fb3d6876a936`. `plus/link.h` describes its 15 bytes.
- **Privacy:** while it is on, anyone nearby can see the name and a fixed address, but no brushing data.

## How it differs from the first, simple board

- **Sleep:** light sleep, which keeps memory and wakes on the joystick or the dock.
- **Deep sleep:** forgets everything and starts the program again. The joystick sensor still holds its wake-up levels and the
  measurement that woke the chip, so a press still counts. Never used on the dock. In light sleep the chip looks at the cell once an hour, and moves to
  deep sleep when it is nearly empty (below 3.1 V), if the setting allows it.
- **A press is never lost:** the joystick sensor looks every 20 ms and holds its signal until the chip reads it.
- **Joystick failure:** if the sensor stops answering, the motor stops.
- **Motor guard:** the same guard, in a timer interrupt that keeps running while flash is written.
- **Motor current:** read with averaging instead of in step with the PWM. The board's 100 us filter makes that possible.
- **"Full":** worked out from the cell voltage, because the charger's own signal isn't wired to the chip. The 5 hour limit stays.
- **Temperature:** the firmware reads the joystick sensor, which measures **the board and not the cell**. A failed or impossible reading stops the
  motor and the charge.
- **Charging too hot or cold:** the charger's own thermistor sits on the cell and comes first, without the chip. As a second check the firmware pauses
  charging below 5 °C or above 45 °C on the board. While charging, the board is usually warmer than the cell. So the upper limit acts early and may pause a
  charge that was fine, and the lower one is only a rough check once the board has warmed up. To be measured.
- **Radio:** off while the motor runs, at 0 dBm (1 mW).

## To measure on a board

1. Which way up the picture is, and which way each joystick direction goes. How well the small letters can be read through the case.
2. Time from a press to the motor starting, awake and asleep.
3. Standby current, and current with Bluetooth on.
4. Motor current reading against a meter.
5. The joystick sensor's temperature against a thermometer on the cell, brushing and charging.
6. The cell voltage at the end of a charge, which decides when the screen says "full".
7. Speed at each level.
8. How long the radio takes to switch off when the motor starts, and whether the supply holds up meanwhile.
9. The light at 3.3 V, the lowest its datasheet allows, how bright it should be through the case, and whether two LEDs light the bar evenly.
10. The strain gauge: counts for 200 g, noise with the motor running, drift with temperature, and whether 3.0 V for the bridge is stable from a 3.3 V supply.
    At that voltage the amplifier's inputs must sit in the middle, at 1.5 V, with no room to spare.
11. Motor current in the air and on teeth, at every speed. One calibration has to fit them all, or it needs one for each speed.
12. Standby current of the light and the amplifier. Their datasheets say at most 1 uA each.
13. The display module: its supply behind its own regulator with every dot lit, its standby current, and whether it comes back after a short dip.
