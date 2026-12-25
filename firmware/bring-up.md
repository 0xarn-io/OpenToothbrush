# First power-up of the handle board

For one bare handle board on the bench, with a power supply instead of a cell. Written on 2026-12-25 from the schematic, datasheets and code. **Nobody has followed it yet**, so expect to correct it.

**Do the parts in order. If a check fails, switch off and find out why before going on.** Never connect a cell here: that is stage 4 of the [safety plan](../docs/04-safety-and-waterproofing.md). This page covers most of its stage 3.

Expected values marked ≈ are calculated. Write down what you really measure.

## You need

- Bench supply, 0 to 5 V and 3 A, with an adjustable current limit. A second one for the charging part
- Multimeter. An oscilloscope for part 5
- **CMSIS-DAP debug probe with a reset wire.** For example a Raspberry Pi Pico with the free [debugprobe](https://github.com/raspberrypi/debugprobe/releases) firmware, file `debugprobe_on_pico.uf2`. The ready-made Raspberry Pi Debug Probe has no reset wire. Users report mixed results with ST-Link and this chip
- Resistors: 10k ×3, 3.3k ×2, 3.9k, 33k, 100 Ω. Also 1.5, 2.2, 2.7 and 10 Ω rated 5 W or more
- A 4 x 2 mm magnet

| Point | Where |
|---|---|
| Cell + and cell − | J2 and J3 |
| Ground for the meter and probe | **TP4, not cell −.** The protection chip sits between them |
| Controller supply | TP5 |
| Receiver 5 V | TP6 |
| Motor + and − | TP8 and TP9, or pins 1 and 2 of J1 |
| Debug: SWDIO, SWCLK, reset | TP1, TP2, TP3 |

Fit these stand-ins first:

- 10k from J1 pin 3 to pin 4: cartridge A
- 10k across J7: the controller's thermistor at 25 °C
- 10k across J4: the charger's thermistor at 25 °C

## 1. Power, no firmware

| # | Do | Pass |
|---:|---|---|
| 1.1 | Power off. Measure resistance from J2 to J3, TP5 to TP4, and TP6 to TP4 | No short circuit, once the capacitors have charged |
| 1.2 | Supply at 3.3 V, limit 50 mA, **reversed**: plus to J3 | Almost no current. TP5 stays at 0 V |
| 1.3 | Right way round: plus to J2 | TP5 ≈ 3.3 V. Current below 20 mA |
| 1.4 | Measure across the motor pins | 0 V |

If TP5 stays at 0 V in 1.3, the protection chip may be waiting for a charger, as it can with a new cell. Put 10 Ω 5 W across the cell supply and raise its limit to 500 mA. Then touch a second supply, 5.0 V with a 300 mA limit, to TP6 for a second. Remove the resistor and go back to 50 mA.

## 2. Load the firmware

Build it as the [README](README.md#build-and-test) says. Connect the probe:

| Board | Signal | Pico with debugprobe |
|---|---|---|
| TP1 | SWDIO | GP3 |
| TP2 | SWCLK | GP2 |
| TP3 | Reset | GP1 |
| TP4 | Ground | GND |

**Don't let the probe power the board.** Leave the Pico's 3V3 and VBUS pins unconnected. Its signals are at 3.3 V and can feed a little power into a board that is off, so unplug the four wires whenever the board is off or its supply goes below 3.0 V.

```bash
pip install -r tools/requirements.txt
pyocd pack install py32f002ax5
pyocd load -t py32f002ax5 -M under-reset build-arm/firmware.hex
```

The chip can't be reached while it sleeps, 2 s after its last activity. `under-reset` gets around that, and needs the reset wire.

| # | Do | Pass |
|---:|---|---|
| 2.1 | Load | No error |
| 2.2 | Unplug the probe. Remove power for 5 s, then restore it | Red for ¼ s, then green for ¼ s, then dark. **The motor pins stay at 0 V** |

Any red blinking is a fault code. The [README](README.md#lights) lists them.

## 3. Readings

This shows the firmware's own readings while it runs. It has not been tried with a real probe yet.

```bash
python tools/bench_read.py build-arm/firmware.elf
```

Bring the magnet's **north pole** towards U4 to press the button, and take it away to release. The board now "runs" with no motor, stops by itself after about a second and blinks 4 times. That is correct. Read the values during that time.

| # | Value | Pass |
|---:|---|---|
| 3.1 | `cell_mv` | Within 100 mV of TP5. Note the error |
| 3.2 | `temp_c` | 23 to 27 |
| 3.3 | `id` | 1950 to 2150 |
| 3.4 | `zero` | Below 40. Note it |
| 3.5 | `hall_rest`, no magnet | ≈ 1020. Between 700 and 1400 |
| 3.6 | `hall_mv`, magnet near | Rises. If it falls, the pole is the wrong way round |
| 3.7 | Final press height, in the real case | Rises by at least 80 |

3.7 is the one that decides whether the button works. Do it once the grip and carrier exist.

## 4. Sleep current

Put 100 Ω in series with the supply, **with a wire across it**. Wait until the board sleeps, remove the wire, and measure the voltage across the resistor. 1 mV is 10 uA.

| # | Do | Pass |
|---:|---|---|
| 4.1 | Asleep | ≈ 3 mV (30 uA). Below 5 mV |
| 4.2 | Put the wire back. Wait 1 min, then press the button | It wakes at once |

If it only wakes after a power cut, the sleep timer isn't working. If it blinks 9 times again and again, sleep doesn't stop the watchdog. Both are known risks of this design.

## 5. Motor drive into a resistor

Raise the supply limit to 1 A. Connect 10 Ω 5 W across the motor pins. Put the scope on TP8 and TP9, with its ground on TP4. Don't clip its ground to either motor pin.

| # | Do | Pass |
|---:|---|---|
| 5.1 | Press | Green. Drive rises over 0.6 s. TP8 stays high and TP9 switches at 20 kHz |
| 5.2 | `motor_ma` | ≈ 320, within 10% of the voltage across the resistor **during the driven part**, divided by its value |
| 5.3 | `duty` | ≈ 0.80 |
| 5.4 | Let it finish | Short pauses at 30, 60 and 90 s. Off at 120 s |
| 5.5 | Press, then press again | Second press stops it |
| 5.6 | Change the ID to 3.3k and press | Direction reverses at 260 Hz. Put 10k back |

## 6. Faults

Set the limit to 3 A for the first two rows only. Between rows, wait for the lights to go out.

| # | Do | Pass |
|---:|---|---|
| 6.1 | 2.7 Ω across the motor pins, press | Off within 1 s, 3 blinks. If the drive or leads lose too much, the current stays below 0.9 A and it keeps running: use 2.2 Ω |
| 6.2 | 1.5 Ω | Off within 1 s, 3 blinks. TP5 returns by itself |
| 6.3 | 10 Ω. While running, remove the ID resistor | Off at once, 2 blinks |
| 6.4 | 10 Ω. While running, swap J7 for 3.3k (≈ 52 °C) | Off, 5 blinks |
| 6.5 | J7 open, then J7 shorted, pressing each time | Never starts |
| 6.6 | Probe unplugged, 10 Ω. While running, lower the supply slowly | Off near 2.8 V, 1 blink |
| 6.7 | Dark board, lower the supply further | TP5 drops to 0 near 2.1 V. It may need TP6 to switch on again, as in part 1 |
| 6.8 | 10 Ω. While running: `pyocd cmd -t py32f002ax5 -M attach -c halt` | Motor pins at 0 V within 1 s. Then remove the probe and power for 5 s |

6.8 stops the processor, as a crash would. Only the watchdog can then switch the motor off, so this is the most important row.

## 7. Charging, with a fake cell

Fake cell: 3.2 V, limit 500 mA, on J2 and J3 **with 10 Ω 5 W across it**, so that it can absorb the charge. Feed TP6 from the second supply: **5.0 V, limit 300 mA, never above 5.5 V**. Remove the motor load.

| # | Do | Pass |
|---:|---|---|
| 7.1 | Connect TP6 | Slow green blink, `charger=charging`. TP6 supply gives 150 to 210 mA |
| 7.2 | Press the button | Nothing. Motor pins at 0 V |
| 7.3 | J7 at 3.9k (≈ 48 °C), then 33k (≈ 0 °C), then open, then shorted | Charging stops each time, red flash every 2 s. It resumes at 10k |
| 7.4 | J7 at 10k. J4 at 3.9k, 33k, open and shorted | Charging stops each time. **Shorted is the doubtful one** |
| 7.5 | Raise the fake cell slowly to 3.65 V | Current falls away and green turns steady, at 3.55 to 3.65 V |
| 7.6 | Remove TP6 | Lights go out, asleep about 2 s later. Motor never moves |
| 7.7 | Load a build with `CFG_CHARGE_MAX_MS=60000u` and charge at 3.2 V | Stops after 1 min, 8 blinks. **Then load the normal build again** |

Protection chip, with TP6 disconnected: raise the fake cell from 3.6 V slowly to 3.8 V. TP5 to TP4 may stay up through the chip's own diode, so measure from J3 to TP4 instead. It must jump from almost 0 to about 0.6 V, between 3.72 and 3.78 V. Never go above 3.9 V.

## 8. Real motor

Still on the supply, at 3.3 V and 3 A. Hold the cartridge in a clamp, not in your hand.

| # | Do | Pass |
|---:|---|---|
| 8.1 | Run with no load, then with a head on and brushing load | Note `motor_ma`. **Below 600 under load**, or the limits need new values |
| 8.2 | Head speed, from slow-motion video or a tuner app | 63 to 73 Hz under load |
| 8.3 | Hold the shaft still, at 3.3 V and again at 3.0 V | Off within 0.5 s, every time in 10 tries |
| 8.4 | Press again after each jam, **without touching TP6** | Runs again. If it is dead, the protection chip didn't release |
| 8.5 | Run beside the magnet at its rest position | No false stops in 10 sessions |

8.1 and 8.3 set the final values of R4, `CFG_SHUNT_MOHM` and the limits in `core/cartridge.c`. Until they are known, don't order assembled boards.

## Results

Copy this for each board.

```
Board no.:            Date:            Firmware commit:
Failed or changed steps:
3.1 cell error      mV     3.4 zero           3.5 Hall rest      mV
3.7 press rise      mV     4.1 sleep      uA  5.2 current error   %
6.7 cut-off         V      protection      V  7.1 charge current mA
8.1 motor, free     mA     loaded         mA  8.2 speed          Hz
```
