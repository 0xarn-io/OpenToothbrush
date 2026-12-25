# Design review, round 2: circuit boards

Reviewed 2026-12-25. This follows [round 1](06-design-review.md). **[Round 3](08-design-review-3.md) has the current status.**

| Work | Version | How |
|---|---|---|
| Handle and dock boards | `49081bc`, project-thread-ra7lg4 | Traced every connection from the schematic, compared it with the chip datasheets, checked positions against the interface sheet, re-ran KiCad's checks |
| Firmware | `7474bde`, project-thread-5iunv0 | Read against the new boards. It still has the old pins, and that work is under way |

**Do not order the dock board yet (H5).** The handle board has no wiring error that we found, but fix M8 before ordering it. Nothing has been built or measured.

## Findings

### High

**H5. The dock's main chip may arrive blank.** *(board)*
The parts list orders `IP6808_NF`. The [datasheet](https://datasheet.lcsc.com/datasheet/pdf/7466987fd41c4b69a9e7974bdc2f7e13.pdf?productCode=C515682) names only the `_5W`, `_10W` and `_10W_DC` versions, each with its own firmware. A [distributor](https://en.chipsourcetek.com/Charge-Chip/2595.html) of the sister part `IP6808_UA_NF` describes the "NF" version as an empty chip without a program. We infer the same here; the maker has not confirmed it.

A blank chip would not charge. The datasheet also warns that the wrong firmware can cause high voltage at the receiver. The board leaves the chip's CC pins unconnected, so loading firmware over USB-C, as in the maker's circuit, is not possible. Only the TEST pads remain.

*Suggested:* ask the seller for a chip already loaded with the 5 W firmware, or use a bought Qi transmitter that detects metal objects ([our choice](08-design-review-3.md#charger-for-the-first-prototype)).

**H6. Starting the motor could look like a button press, and stop it.** *(firmware)*
The DRV5053 gives a fixed voltage, but the controller measures it against the cell voltage. When the motor pulls the cell down, the reading rises, exactly as a press does. We ran the firmware's `hall.c` with this sensor's figures. **A 40 mV drop was enough for a false press.** The motor could easily cause more than that.

The code was written for the SS39ET, whose output follows its supply.
*Suggested:* convert the reading to millivolts with the internal reference before `hall_update`. Then raise `CFG_HALL_PRESS`. The board notes calculate at least 82 mV for a press and about 200 mV typically, so start near 40 mV to press and 20 mV to release.

### Medium

**M8. Unfused cell voltage reaches the back of the board.** *(board, CAD)*
Eight CELL+ vias sit 2 to 3 mm from the front edge, before fuse F1. Only solder mask covers them, and the cell is 0.3 mm behind. The cell's metal can is its negative side. Wear through the mask and the cell's sleeve would short the cell with no fuse in the way.
*Suggested:* put the CELL+ pad beside F1 and keep that net on the top layer. The insulating film between board and cell stays mandatory either way.

**M9. The current reading is an average, but the firmware treats it as a peak.** *(board, firmware)*
R5 and C7 filter over 100 µs, two PWM cycles. The firmware expects the value while the bridge is on. The reading is therefore too low by the duty cycle:

| Duty | Real current | Firmware reads |
|---:|---:|---:|
| 60% | 900 mA | 540 mA |
| 80% | 900 mA | 722 mA |
| 100% | 900 mA | 898 mA |

The stall limit then acts late and the speed correction is too weak. The figures already include the new 0.12 ohm shunt.
*Suggested:* divide by the duty in firmware, with a lower limit on the divisor. Or change C7 to about 1 nF. *Later correction: neither is enough while the driver limits the current, see [H7](08-design-review-3.md#new-finding).*

**M10. The firmware's hard current limit may never be reached.** *(firmware)*
The driver itself clips at 1.33 to 2.0 A. The firmware's immediate stop is at 1.4 A. *Suggested:* lower it to 1.2 A and rely on the 0.3 s stall stop above 0.9 A.

**M11. The ADC trigger now collides with a motor pin.** *(firmware)*
The code uses TIM1 channel 1 only to time the ADC. The board puts IN1 on that channel. *Suggested:* time the ADC from channel 2, which no pin uses. The fault code that keeps the trigger running must move too, or it would drive the motor input.

**M12. The receiver cannot follow the maker's start-up circuit.** *(board)*
The IP6831 datasheet enables the output only once the rectifier voltage is high enough, and says to keep a place for resistor R3, 10k to ground. Our board ties the enable pin to ground, which matches fitting R3. That is allowed, but it starts under load at once. With small coils and a wide gap, start-up is the weak point.
*Suggested:* use a 10k resistor to ground, plus empty places for the transistor and three resistors.

**M13. The dock's temperature sensor is on the board, not at the coil.** *(board, CAD)*
TH1 is near the board's middle, so it may miss a hot coin. It also acts through the IP6808 itself. The safety plan asks for a separate cut-out.
*Suggested:* bring the thermistor to the coil face on wires, and add a thermal switch in the 5 V line.

### Low

| # | Finding | Owner |
|---|---|---|
| L7 | A new cell may leave the handle dead. The HY2112 datasheet says discharge may stay off until a charger is connected. Add "place it on the dock once" to the assembly steps | CAD, firmware docs |
| L8 | The driver needs at least 2.7 V. The firmware stops at 2.7 V under load. Use 2.8 V | Firmware |
| L9 | The motor-open limit of 20 mA is only about 3 ADC steps. Raise it or remove it until measured | Firmware |
| L10 | The 10 µF capacitor C19702 (C8, C14, C15, C26) showed no stock at LCSC. Pick another | Board |
| L11 | F1 is on the board, so the wire from the cell contact to it is unprotected. Keep it short and insulated | CAD |

## The open questions

| Question | Answer |
|---|---|
| IP6831 pins and circuit | **Match** the datasheet, version 1.13, including the pad size. One deviation: M12 |
| IP6808 pins and circuit | **Match** the maker's 5 W circuit, page 11. Exceptions: the CC pins, and the USB data pins, which the maker's drawing labels SEL1 and SEL2. Ask the seller about those too |
| HR8833 halves in parallel | **Confirmed.** Datasheet page 11 shows this connection and gives double the current. It shows the sense pins grounded, so our shared shunt needs a bench check |
| CN3058E with a shorted thermistor | **Not settled.** The datasheet says a grounded TEMP pin turns monitoring off, but gives no voltage for "grounded". With R22 the pin sits at about 0.6 V, or 12% of the input, which should read as "too hot". Test it. The controller's own thermistor is the backup |
| HY2112's exclusion | **It matters if this is ever sold or given away.** The datasheet says the part cannot be used where extreme reliability is needed, and names equipment affecting the human body. Prototypes on your own bench are a choice you can make. Before that changes, pick a protection chip without this limit, or get the maker's written approval |

**Added 2026-12-25, after the review:** the board work compared [second sources](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/electronics/README.md#second-sources) on paper. The HR8833 can be replaced by TI's DRV8833PWPR, and the CN3058E by the CN3158. No second maker was found for the HY2112-BB, and no part with the same pins for the IP6831. None of this has been tried, and I have not checked it myself.

## Round 1 findings, checked again

| Finding | Status |
|---|---|
| H1 button | Board: solved with a linear sensor. Firmware: see H6 |
| H2 charger cut-off | Solved. Q6 drives Q5's gate to the full 5 V, and a floating pin leaves charging on |
| H3 two thermistors | Solved. Separate parts, pads and dividers |
| H4 heat limit | In the firmware: stops above 50 °C, restarts below 45 °C |
| M3 dock detection | Solved with a transistor. It also holds the motor driver asleep without any firmware |
| L1 red LED, L2 green LED, L6 receiver stock | Solved |

## What agrees

- KiCad 10 finds no electrical errors, no unrouted connections and no mismatch between schematic and board. Three silkscreen warnings remain, as the board notes say.
- The protection chip and its transistor pair match their datasheets. So do the motor driver, charger, Hall sensor and controller pins.
- The board is 15 x 50 mm, with four layers. No pads enter the slots, and the back mask has no openings.
- The sensor, light, thermistor pads and connectors are where the interface sheet puts them.
- The calculated tuning, charging current and temperature window follow from the fitted values.

## Not checked

The bench is the only way to settle coil coupling, receiver voltage peaks, metal detection, heating and radio noise. We did not check assembly rotations or the gerber files, apart from the back solder mask.
