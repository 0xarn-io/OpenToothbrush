# Firmware

Firmware for the toothbrush handle. Written on 2026-12-25 with no hardware: **it has never run on a real chip.**

It follows the [design brief](../docs/02-design-brief.md) (D6, D7) and the [safety plan](../docs/04-safety-and-waterproofing.md).

## What it does

| Situation | Behaviour |
|---|---|
| Press the button | Soft start over 0.6 s. Press again to stop |
| Every 30 s | Motor pauses for 0.4 s. Stops at 2 min |
| Cartridge A, Oral-B classic | Motor turns one way, 20 kHz PWM, aimed at 70 Hz at the head. Corrected for cell voltage and load |
| Cartridge B, Sonicare-type | Motor reversed at 260 Hz. A 220 to 360 Hz search for the best frequency is written and tested, but **off** until proven on a bench |
| No cartridge, or an unknown one | Refuses to start |
| Cell above 50 °C | Stops. Won't start again until it is below 45 °C |
| Two full sessions in a row | The second starts once the motor has rested for about 2 s |
| On the dock | Motor locked out. Charging stops below 2 °C, above 43 °C, after 5 h, or if the thermistor is open or shorted. After a fault, or 4 h too hot or cold, it sleeps with charging cut |
| Idle for 2 s, or full for 1 min | Sleeps. The charger input is cut during sleep, so nothing charges unwatched. A handle left on the dock is not topped up until it is lifted and put back, or the button is pressed |

### Lights

| Light | Meaning |
|---|---|
| Green, steady | Running, or fully charged |
| Green, slow blink | Charging |
| Red blink while running or just after | Cell low |
| Red, short flash every 2 s | On the dock but not charging: too hot, too cold, or badly placed |
| Red, counted blinks, shown twice | Fault, below |

| Blinks | Fault |
|---:|---|
| 1 | Cell empty |
| 2 | Cartridge missing, unknown or changed |
| 3 | Stall or short circuit |
| 4 | Motor not connected |
| 5 | Too hot or too cold |
| 6 | Sensor failure |
| 7 | Cell voltage too high, possibly the wrong type of cell |
| 8 | Charging took too long |
| 9 | Internal: the watchdog or the motor guard acted |

## If something goes wrong

Each layer works without the ones above it.

1. **Application:** stops the motor on any fault.
2. **Guard, in the 1 ms interrupt:** cuts the motor if the main loop is silent for 50 ms, or after 3 minutes. Only a reset clears it.
3. **Watchdog:** resets the chip after 0.5 s. The motor stays off and the fault is shown.
4. **Board:** needs a pull-down on the driver's sleep pin, so the motor is off while the controller is in reset.

## Layout

| Path | Contents |
|---|---|
| `core/` | All behaviour, as plain C with no hardware access. `config.h` and `cartridge.c` hold every tunable number |
| `port/port.h` | The seven functions a different controller must provide |
| `port/py32f002a/` | The PY32F002A version. **`board.h` holds the pinout** |
| `tests/` | PC tests, an emulator test and a register check |

## Build and test

PC tests need CMake and any C compiler:

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Firmware needs `arm-none-eabi-gcc` and Ninja. It produces `firmware.hex`:

```bash
cmake -S . -B build-arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=port/py32f002a/toolchain.cmake
cmake --build build-arm
```

Emulator test, about 20 s: see the top of `tests/emulate.py`. Register check: see the top of `tests/regs_check.c`.

For the bench tests in the safety plan, add for example `-DCMAKE_C_FLAGS=-DCFG_CHARGE_MAX_MS=60000u`. Never use such a build on teeth.

## What was checked

- **PC tests:** full sessions, every fault, charging, and 600 random sessions checked at each millisecond against safety rules, such as "the motor is never on with dock power present".
- **Emulator:** the compiled firmware sleeps, wakes on the button, drives both cartridges, locks out on the dock and recovers from a hung main loop. The chip model is ours, so it can repeat our own misreadings of the manual.
- **Registers:** addresses and bits match Puya's header at compile time.
- **Size:** about 5 KB of 20 KB flash, and 148 bytes of static RAM out of 3 KB.

## What is assumed

- **Pinout:** provisional. It was chosen before the board was drawn.
- **Button:** the port still reads a digital Hall switch. The board will use a linear sensor (`hardware/interface.md`). The code that learns its resting level is in `core/hall.c` and tested, but not connected until the pins are fixed.
- **Board:** 0.1 ohm low-side motor shunt; the cell thermistor on its own divider; dock power sensed before the charger's input switch; that switch on by default, so a flat cell can recover.
- **Cartridge ID:** 10k for A, 3.3k for B, each against a 10k pull-up.
- **Cartridge A speed:** calculated from the seller's 6,300 rpm at 3 V and an estimated 2 A stall current: about 70 Hz lightly loaded and 64 Hz at 0.5 A.
- **Current limits:** 1.4 A stops at once; 0.9 A for A or 0.8 A for B stops after 0.3 s. These are guesses until a motor is measured.
- **Cell limits:** starts above 3.0 V, warns below 3.15 V, stops below 2.7 V under load.

## What needs a board

1. Sleep current. The datasheet suggests roughly 5 uA for the controller, plus about 3 uA for the Hall switch.
2. That a software reset stops the watchdog, which sleep depends on. If not, the brush would blink fault 9 repeatedly instead of sleeping.
3. That the ADC trigger lands in the driven part of the PWM cycle, and that a 0.1 ohm shunt gives a clean reading without an amplifier. Below about 15% duty it will read low.
4. Head speed, stall current and the current limits, with a real motor.
5. Whether the button misreads beside a running motor. A false press stops the motor.
6. The frequency search for cartridge B.
