# Display version: plan

One **ESP8684H4X** (ESP32-C2, 4 MB flash) runs the motor, charging, joystick, display and Bluetooth.
The board is described in `hardware/plus.md`. The simple board and its firmware stay as they are.

**State on 2026-12-25:** the settings and the conversion of readings are written and tested on a PC. The rest is
planned. Nothing has run on a chip.

## Settings

Changed from the joystick menu, and later over Bluetooth. Standard choices are in bold.

| Setting | Choices | Effect on the battery |
|---|---|---|
| Speed | Gentle (50 Hz), Medium (60 Hz), **Normal (70 Hz)** | Small. Current stays about the same, at a lower voltage |
| Brushing time | 1 min, **2 min**, 2.5 min | Brushing uses about 6 mAh a minute |
| Bluetooth | Off, **After brushing**, Always | "After brushing" means a few minutes, about 1 to 2 mAh a day. "Always" adds about 60 mAh a day: a charge then lasts about 6 days instead of 20 |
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

| Part | Path | Shared with the simple board |
|---|---|---|
| Brushing, faults, charging, motor limits | `core/` | Yes, the same files |
| Settings and conversion of readings | `plus/` | No |
| Chip layer | `port/esp32c2/`, planned | No |
| Menu, display, Bluetooth | planned | No |

The joystick, menu and Bluetooth can ask for a speed level or a session length. They can't drive the motor or change a limit.
Bluetooth can't start the motor. Pairing needs a joystick press.

The toolkit is ESP-IDF 6.1.1 with its NimBLE Bluetooth stack.

## Differences from the simple board

- **Sleep:** light sleep, which keeps memory and wakes on the joystick or the dock.
- **A press is never lost:** the joystick sensor looks every 20 ms and holds its signal until the chip reads it.
- **Joystick failure:** if the sensor stops answering, the motor stops.
- **Motor guard:** the same guard, in a timer interrupt that keeps running while flash is written.
- **Motor current:** read with averaging instead of in step with the PWM. The board's 100 us filter makes that possible.
- **"Full":** worked out from the cell voltage, because the charger's own signal isn't wired to the chip. The 5 hour limit stays.
- **Temperature:** comes from the joystick sensor, on the board and not on the cell. A failed or impossible reading stops the motor and the charge. The
  2 to 43 °C charging window must be widened for this board, because the electronics are warmer than the cell. The charger's own
  thermistor protects the cell without the chip.
- **Radio:** off while the motor runs, with limited transmit power.

## To measure on a board

1. Time from a press to the motor starting, awake and asleep.
2. Standby current, and current with Bluetooth on.
3. Motor current reading against a meter.
4. The joystick sensor's temperature against a thermometer on the cell, brushing and charging.
5. The cell voltage at the end of a charge, which decides when the screen says "full".
6. Speed at each level.
