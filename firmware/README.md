# Firmware

**The brush is now built around the [display version](plus/README.md).** Its firmware uses `core/` and its tests from here. The rest of this page is
about the first, simple board without a display (PY32F002A). That version is no longer developed. Its files stay for reference, and as a second check of `core/` in an emulator.

Firmware for the toothbrush handle. Written on 2026-12-25 with no hardware: **it has never run on a real chip.**

It follows the [design brief](../docs/02-design-brief.md) (D6, D7) and the [safety plan](../docs/04-safety-and-waterproofing.md).

**Have a board in front of you?** Follow the [first power-up](bring-up.md).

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
| Idle for 2 s, or full for 1 min | Sleeps. The charger is held off during sleep on the dock, so nothing charges unwatched. A handle left on the dock is not topped up until it is lifted and put back, or the button is pressed |

### Button

The button is a magnet and a linear Hall sensor, which gives a voltage rather than on or off. The firmware learns the resting level and looks for a rise of 40 mV. Asleep, the controller wakes 20 times a second, powers the sensor for a fraction of a millisecond and looks. A button held for 10 s is treated as stuck and ignored until released.

### Lights

Both colours share one pin, so only one can be on at a time. At power-on, red and then green light for a quarter of a second each.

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
4. **Board:** a pull-down on the driver's sleep pin keeps the motor off while the controller is in reset.

## Layout

| Path | Contents |
|---|---|
| `core/` | All behaviour, as plain C with no hardware access. `config.h` and `cartridge.c` hold every tunable number |
| `plus/` | Settings and readings for the version with a display, and [its plan](plus/README.md) |
| `port/port.h` | The seven functions a different controller must provide |
| `port/py32f002a/` | The PY32F002A version. **`board.h` holds the pinout** |
| `tests/` | PC tests, an emulator test and a register check |
| `tools/bench_read.py` | Shows the readings of a running board over the debug wires |
| `bring-up.md` | First power-up and bench tests |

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

GitHub runs the PC tests, the chip build and the emulator on every pull request that touches the firmware. The finished `firmware.hex` is attached to each run.

For the bench tests in the safety plan, add for example `-DCMAKE_C_FLAGS=-DCFG_CHARGE_MAX_MS=60000u`. Never use such a build on teeth.

## What was checked

- **PC tests:** full sessions, every fault, charging, and 600 random sessions checked at each millisecond against safety rules, such as "the motor is never on with dock power present".
- **Emulator:** the compiled firmware sleeps, wakes on the button and on the dock, drives both cartridges, locks out on the dock, recovers from a hung main loop, and keeps the motor off after a sudden power cut. The chip model is ours, so it can repeat our own misreadings of the manual.
- **Registers:** addresses and bits match Puya's header at compile time.
- **Size:** about 6 KB of 20 KB flash, and 184 bytes of static RAM out of 3 KB.

## What is assumed

- **Pinout:** matches the handle board in `hardware/electronics`, read from its schematic.
- **Motor current:** the board averages the shunt signal over 100 us, about two PWM cycles, and the shunt carries nothing in the off part of each cycle. The firmware divides by the duty to get the motor current. Below 15% duty it divides by 15%, so it reads low there.
- **Charger state:** read as one voltage. 0.65 to 1.73 V is charging, 1.73 to 2.55 V is finished, anything else is neither.
- **Button:** a press raises the sensor output by at least 82 mV, with the magnet's north pole facing the board. If it is fitted the other way round, change `CFG_HALL_RISING`.
- **Cartridge ID:** 10k for A, 3.3k for B, each against a 10k pull-up. 5.6k, 18k and 33k are reserved for later cartridges, with 1k and 68k spare. All of those refuse to run until they are added to `core/cartridge.c`.
- **Cartridge A speed:** set from a simulation of the drive, with a seller's figures for the FF-180SH-2290 and assumed frictions. It gives 71 Hz with no brush, 67 Hz in normal use and 53 Hz when pressed hard. With a nearly empty cell, pressing hard slows it to about 44 Hz.
- **Current limits:** 1.2 A stops within about 15 ms. For the first 0.8 s after a start or a quadrant pause, cartridge A may take 1.5 A, because the slotted drive needs a burst of about 1.3 A to start under heavy pressure; 0.9 A for A or 0.8 A for B stops after 0.3 s. The driver starts to limit by itself at 2.0 A or more, and then the reading is too low, but a simulated jam still stops at every tolerance. **This needs the 0.080 ohm R4.** With 0.12 ohm a jammed motor might not be stopped. In the simulation, pressing hard draws 0.8 A, so hard brushing may trip the 0.9 A stop. That is left as it is, on the safe side, because the connector is rated 1 A. The limits are guesses until a motor is measured.
- **Cell limits:** starts above 3.0 V, warns below 3.15 V, stops below 2.8 V under load, because the driver needs 2.7 V.

## What needs a board

1. Sleep current. Our estimate is about 25 uA for the controller and the button sensor, plus up to 6 for the cell protection.
2. That the low-power timer wakes the chip. If it doesn't, the button is dead in sleep, but the dock still wakes the handle.
3. That a software reset stops the watchdog, which sleep depends on. If not, the brush would blink fault 9 repeatedly instead of sleeping.
4. The motor current reading, which has no amplifier, against a meter.
5. Head speed, stall current and the current limits, with a real motor.
6. Whether the button misreads beside a running motor or on the dock, and the real size of a press. A false press stops the motor.
7. A jammed motor, off the dock. The cell protection may cut the power before the firmware stops the motor. The brush should then restart by itself, with the motor off, and run again on a press.
8. The frequency search for cartridge B.
