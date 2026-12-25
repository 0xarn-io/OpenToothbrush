# Display version

One **ESP8684H4X** (ESP32-C2, 4 MB flash) runs the motor, charging, joystick, display and Bluetooth.
The board is described in `hardware/plus.md`. This is the only version still being developed.

**State on 2026-12-25:** everything below is written, except changing settings and updates over Bluetooth,
and the Bluetooth choice "Always". The shared code, settings, menu and
joystick are tested on a PC. The chip layer compiles on GitHub. **Nothing has run on a chip.**

![What the display shows](screens.png)

These pictures come from the tests (`tests <folder>` writes them), not from a real display. The screen stands upright: 32 dots wide and 128 tall,
about 5 x 21 mm. Only six small letters fit side by side, so every word on it has at most six and the times are large digits.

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

**Display:** ER-OLED0.87-1, 0.87 inch, 128 x 32, SSD1316. Its datasheet gives no start-up commands, so these follow the controller's
datasheet and the u8g2 library's setup for a similar panel. The panel's own supply is limited to 7.5 V and is switched off whenever the display is.
To turn the picture by 180 degrees, change `SCREEN_TURNED` in `board.h`.
The brush works the same if the display is missing or fails.

**First bench test:** a development board with an ESP32-C2, a 0.91 inch SSD1306 module and a TMAG5273A1 breakout, wired to the pins in
`port/esp32c2/main/board.h`. Many C2 boards have a 26 MHz crystal. For those, set `CONFIG_XTAL_FREQ_26=y` instead of 40.
For the SSD1306 module, build with `idf.py -DBENCH_SCREEN=1 build`. It has the same dots, so the picture is the same, but larger.
If the joystick sensor sits differently on the breakout, change `JOY_TO_HEAD` and `JOY_TO_RIGHT` in `plus/joystick.h`.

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
