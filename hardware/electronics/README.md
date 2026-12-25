# Electronics, v0.1

> **Do not order these boards yet.** They still need an independent review, and some
> datasheet points below are unconfirmed.

Two boards, designed for KiCad 10. **Nothing here has been built, powered or
measured.** The checks below prove that the drawings agree with themselves and with
the datasheets we read. They do not prove that the toothbrush is safe.

| | Handle board | Dock board |
|---|---|---|
| Project | [handle/](handle/) | [dock/](dock/) |
| Size | 15.0 x 50.0 x 1.0 mm, **4 layers** | 40.0 x 20.0 x 1.6 mm, 2 layers |
| Parts | One side. Back has no exposed copper | One side |
| kicad-cli ERC | 0 errors, 0 warnings | 0 errors, 0 warnings |
| kicad-cli DRC | 0 errors, 1 warning (silkscreen of U2 touches a pad opening) | 0 errors, 2 warnings (USB socket outline crosses the board edge, on purpose) |
| Unrouted, parity | 0, 0 | 0, 0 |
| Parts cost, single-unit prices, without coils, cell and board | $3.46 | $3.24 |

Prices and stock: [bom.csv](bom.csv), read from LCSC on 2026-12-25. Many parts have a
minimum order quantity, so a first order costs more. For assembly use `fab/bom.csv` and
`fab/cpl.csv` in each board folder; check every rotation in the assembler's preview.

## How it works

Dock: USB-C 5 V, 1.1 A hold resettable fuse, IP6808 wireless transmitter, coil.

Handle, charging: coil, IP6831 receiver (5 V), **separate charger switch Q5**, CN3058E
LiFePO4 charger (179 mA), HY2112-BB cell protection, cell.

Handle, brushing: cell, 1.5 A hold resettable fuse F1, reverse-polarity transistor Q1,
HR8833 bridge with both halves in parallel, 4-pin cartridge connector.

One bridge drives both cartridges: a brushed motor in one direction with PWM
(cartridge A, Oral-B classic) or a sonic motor with 220 to 360 Hz AC (cartridge B).

## Pin table, PY32F002AW15U6, QFN-16

| Pin | Port | Net | Use |
|---|---|---|---|
| 1 | PB1 | DOCK_N | Dock present, **low = on dock**, internal pull-up, EXTI1 |
| 2 | PA12 | CHG_OFF | **High = charger input off.** Low or floating = on |
| 3 | PA13 | SWDIO | Debug |
| 4 | PA14 | SWCLK | Debug |
| 5 | PF2 | NRST | Reset |
| 6 | PA0 | SNS_N | **Low = sensor supply on** (Hall, ID, cell thermistor, green LED) |
| 7 | PA1 | IN2 | TIM1_CH4, AF13 |
| 8 | PA2 | STAT | ADC2, charger state, see below |
| 9 | PA3 | IN1 | TIM1_CH1, AF13 |
| 10 | PA4 | ISEN_F | ADC4, motor current, 0.12 ohm shunt |
| 11 | PA5 | ID_F | ADC5, cartridge ID |
| 12 | PA6 | HALL_F | ADC6, linear Hall button |
| 13 | PA7 | NTC_B | ADC7, controller's own cell thermistor |
| 14 | PB0 | SLP_MCU | High = bridge awake |
| 15 | VCC | VDD | Cell voltage through 4.7 ohm |
| 16 | PA8 | LED | High = red, low = green, input = off |
| 17 | VSS | GND | |

TIM1_CH2 is not used. The button is polled, so only PB1 needs a wake line.

STAT voltage at 5 V receiver output: 0 V off dock; 1.3 V charging; 2.1 V finished;
3.0 V not charging, fault, or charger switched off.

### Changes from the firmware's provisional `board.h`

| Function | Provisional | Board |
|---|---|---|
| Package | TSSOP-20 | QFN-16 (PB2, PB3, PB6, PF0 do not exist) |
| IN1 | PA0, TIM1_CH3 | PA3, TIM1_CH1 |
| IN2 | PA1, TIM1_CH4 | unchanged |
| Bridge sleep | PA2 | PB0 |
| Motor current | PA3, ADC3, 0.10 ohm | PA4, ADC4, **0.12 ohm** (`CFG_SHUNT_MOHM` = 120) |
| Cell thermistor | PA4, ADC4 | PA7, ADC7 |
| Cartridge ID | PA5, ADC5 | unchanged |
| Sensor supply | PA6, polarity not stated | PA0, **active low** |
| CHRG and DONE | PA7 and PB0, digital | One analogue pin, PA2 |
| Dock present | PB1, high = present, pull-down | PB1, **low = present, pull-up** |
| Button | PB2, digital Hall | PA6, analogue |
| LEDs | PB3 green, PB6 red | One pin, PA8 |
| Charger cut-off | PF0, high = off | PA12, high = off |

## Values and calculations

**Charge current.** 1218 / 6.8k = 179 mA, 152 to 206 mA with the chip's 15 % tolerance.
A 600 mAh cell takes about 3.4 to 4 h, inside the 5 h timer. End voltage 3.55 to 3.65 V.
The charger turns about 0.30 W into heat at a 3.3 V cell.

**Charge temperature.** R20 7.15k and R21 750k with a 10k B3950 thermistor give a window
of about 3 to 42 C. R22 (1k in series) makes a shorted thermistor read "too hot".
The thermistor is a separate pair of pads from the controller's.

**Motor limit.** The HR8833 cuts current at 200 mV (160 to 240) / 0.12 ohm = 1.67 A
(1.33 to 2.0 A). Firmware must therefore detect a stall **below 1.3 A**. Supported motor:
2.4 to 3.7 V, 0.8 A continuous, any stall current (it is clipped), for 0.3 s at most.
The connector contacts are rated 1 A.

**Cell overcurrent.** HY2112-BB trips at 135 to 165 mV over two FS8205A transistors,
19.5 to 31.5 milliohm each: about 3 A typical, 2.1 A worst case at 25 C, less when hot.
An early trip stops the brush, which is the safe direction. HY2112-CB is the fallback if
nuisance trips appear. HB must not be used: it trips at 3.65 V, the charge voltage.

**1.5 A fuse against a 2 A motor.** It trips at 3 A, so 2.0 A for 0.3 s does not trip it.
Hold current drops to about 1.2 A when warm, still above the 0.8 A running limit. When
tripped it dissipates about 0.6 to 0.8 W close to the cell.

**Copper.** Calculated from the finished layout, both directions of the motor loop:
each step between cell pad and connector is 2.4 to 18.5 milliohm (the highest is M-).

**Receiver tuning (needs the bench).** Coil 11.8 uH; about 14 uH assumed once ferrite and
the dock coil are close.

- Series: Cs = 1 / ((2 pi x 100 kHz)^2 x 14 uH) = 181 nF. Fitted C16 + C17 = 100 + 82 nF.
  C18 is empty for trimming. At 11.8 uH the answer would be 215 nF.
- Parallel: Cd = 1 / ((2 pi x 1 MHz)^2 x 11.8 uH - 1/Cs) = 2.17 nF. Fitted C19 = 2.2 nF.

**Dock tank.** 6.3 uH with 4 x 100 nF C0G resonates at 100.3 kHz.

**Coils.**

| Side | Part | Size | Note |
|---|---|---|---|
| Handle | Wurth 760308101219, 11.8 uH, 0.75 ohm max | 15 x 0.6 mm | About $7, from a distributor listing; the most expensive part |
| Dock | TDK WT303012-12F2-ID, 6.3 uH | 30.0 x 2.15 mm | $4.68, only 6 in stock |
| Dock, cheaper | YX-A11-R301508-RT0825, 6.5 uH | check drawing | $0.31, only 33 in stock |

TDK WR151580-48F2-G (27 uH) is cheaper for the handle but needs all tuning values redone.

**Button.** DRV5053RA linear Hall, on the sensor supply with 10 nF. Resting output about
1.02 V. The calculated field change of at least 4.1 mT gives at least 82 mV, typically
about 200 mV. **Fit the magnet with its north pole facing the board**: the reading then
rises on a press. Firmware may accept either direction. Wait 100 us after switching the
supply on, then sample.

No digital Hall switch fits a 1.5 mm press. The closest (DRV5032AJ) needs under 3 mT at rest and
over 9.5 mT pressed, which is about 4.8 mm of travel with the 4 x 2 mm magnet. The board
also accepts a TS-1088 push switch **instead of** the Hall sensor, on the same spot.

**Asleep.** Estimated 20 to 30 uA in total (sensor about 7, controller 9 to 11,
protection up to 6, the rest leakage). A full 600 mAh cell lasts over two years.

## What each single fault does

| Fault | Result | What still protects |
|---|---|---|
| Firmware hangs | Watchdog resets; bridge sleep pin is pulled low | R7, HR8833 current limit |
| Bridge transistor shorted | Motor may run on, up to stall current | Bridge thermal shutdown, HY2112, F1. **No independent motor switch** |
| Motor stalls | Current clipped at 1.33 to 2.0 A | Firmware stop at 0.3 s |
| Motor output shorted | HR8833 overcurrent stop | HY2112, F1 |
| Charger fails shorted | Cell pulled towards 5 V | HY2112 opens at 3.75 V; controller opens Q5 |
| HY2112 or FS8205A fails | No second-level protection | Charger limit, controller, F1 |
| Q5 fails shorted | Controller cannot stop charging | CN3058E, HY2112 |
| Q5 fails open | No charging | Safe |
| Charger thermistor open or shorted | Charging pauses (short: by calculation) | Controller's own thermistor |
| Receiver output too high | SMF5.0A clamps near 6.4 to 7 V | Backup only: the charger's absolute maximum is 6.5 V |
| Cell inserted backwards | Q1 blocks it and the whole board stays off | **Only off the dock.** On the dock the charger can partly turn Q1 on and push a small current through the reversed cell, with the controller unpowered. The case has a guard ring that keeps a reversed cell off the front contact |
| Brush on dock and button pressed | Q4 holds the bridge asleep in hardware | Firmware also refuses |
| Dock MOSFET shorted | Tank current rises | USB supply limit, F1 |
| Coin or key on the dock | It can heat | IP6808 foreign-object detection, thermistor |

### Residual risks

- Foreign-object detection was tuned by the chip maker for another coil. Metal on the
  dock can get hot. Test it before anyone leaves the dock unattended.
- The dock's thermal stop (about 47 C, restarts at about 35 C) goes through the IP6808
  itself. It is not an independent cut-out.
- The HY2112 datasheet says the part is not intended for equipment that affects the human
  body. Use it for prototypes only.
- The chargers, receiver and coil heat a sealed tube with the cell. Not simulated.
- The system is not Qi certified, and no EMC test has been done.

## Datasheet points

| Point | Status |
|---|---|
| PA3 = TIM1_CH1 on AF13, PA1 = TIM1_CH4 on AF13 | Confirmed, PY32F002A datasheet table 3-3, p. 29 |
| HR8833: both inputs low = coast, both high = brake | Confirmed, datasheet p. 8 |
| HR8833: sleep low turns the outputs off | Confirmed, with the TI DRV8833 text |
| HR8833: external 20 kHz PWM | **Not confirmed.** No limit stated; timing figures allow it |
| HR8833: two bridges in parallel | **Not confirmed** for this part; shown for the TI DRV8833 |
| HY2112-BB voltages and 150 mV trip | Confirmed, datasheet p. 6 table 1 |
| FS8205A resistance and pinout | Confirmed, Tech Public datasheet p. 1 and 2 |
| CN3058E current formula, end voltage, 6.5 V maximum, TEMP limits | Confirmed |
| Shorted thermistor stops the CN3058E | **Not confirmed**, calculated |
| IP6831 pinout, 5.0 to 5.1 V, 400 mA, OUT maximum 7 V, N_EN levels | Confirmed, V1.13 |
| IP6831 coil inductance range | **Not confirmed**, not stated |
| IP6831 output with sudden coil movement | **Not confirmed**, not stated |
| DRV5053RA supply 2.5 to 38 V, start 50 us maximum | Confirmed, TI SLIS153D p. 5 and 6 |
| Hall supply is about 2.67 V at a 2.7 V cell | Calculated |
| Magnetic field at the sensor | **Not confirmed**, calculated for N35 |
| IP6808 pinout | Confirmed, datasheet p. 11 |
| IP6808 "_NF" order code carries the 5 W firmware | **Not confirmed**, ask the supplier |
| FF-180SH-2282 stall current | **Not confirmed**, no manufacturer datasheet found |
| Factory accepts 0.4/0.2 mm vias on 4 layers without a surcharge | **Not confirmed** |

## Firmware requirements

1. **Start-up:** bridge sleep low, PA12 as input, then read reset cause.
2. **Asleep:** wake about 20 times a second by timer. PA0 low, wait 100 us, read PA6,
   PA0 high. Keep PA12 as input or low off the dock (driving it high costs 3 uA).
3. **Before a start:** not on dock; ID ratio near 50 % (A, 10k) or 25 % (B, 3.3k), anything
   else refused; cell above 3.0 V; cell temperature valid.
4. **Running:** A in one direction, 20 to 50 kHz PWM, soft ramp. B alternates at 220 to
   360 Hz. Pause every 30 s, stop at 2 min, hard stop at 3 min.
5. **Stop on:** more than 1.1 to 1.2 A for 0.3 s, cell low, too hot, ID change, dock present.
   The bridge needs 2.7 V at its supply pin, so stop slightly above 2.7 V, not below it.
6. **Charging:** read own thermistor; PA12 high if it is out of range, if the cell passes
   3.8 V, or after 5 h. **Never** pull the charger's TEMP pin low to stop charging.
7. **Watchdog** always on. Reset must leave the bridge asleep.

## Deviations from the interface

- Four copper layers and 0.4/0.2 mm vias. Two layers did not route fully at this size.
- Thermistor pads sit at 18 to 33 mm from the front edge, spread, not in one row.
- C16 and C17 are X7R, for size and cost. They drift with voltage and temperature.

Heights that matter: cartridge and coil connectors 2.95 mm, push switch (if fitted) 2.0,
charger 1.75, SOT-23 1.4, 0805 capacitors 1.25, F1 and HR8833 1.2, receiver and controller 0.8.
All are inside the height profile. In the STEP of the handle the front-left board corner is the origin; the board spans X 0 to 15 and Y 0 to -50 mm. Dock: USB-C 3.2 mm; **it has no 3D model in the STEP**.

## First power-up

Do not connect a cell first. Use a current-limited 3.3 V supply on CELL+ and CELL- at
50 mA. Check TP5 (supply), then program through TP1, TP2, TP3 and TP4. Test the charger with a 5 V
limited supply on TP6 and a resistor load before using any cell.

Test pads: TP1 SWDIO, TP2 SWCLK, TP3 reset, TP4 ground, TP5 supply, TP6 receiver 5 V,
TP8 M+, TP9 M-. TP7 (rectifier) was dropped for space; probe C22.
