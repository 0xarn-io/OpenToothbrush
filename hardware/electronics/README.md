# Electronics, v0.1

> **Handle board:** reviewed twice on paper. Order it only as five bare boards for
> bench prototypes. Leave factory assembly until a real motor has been measured, because
> R4 may change again.
>
> **Dock board: do not order.** Its main chip has no confirmed source. Use a bought
> charger first, as the [build guide](../build-guide.md) describes.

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
| Parts cost, single-unit prices, without coils, cell and board | $3.58 | $2.10, **without U1** and without the two parts wired to the coil |

Prices and stock: [bom.csv](bom.csv), read from LCSC on 2026-12-25. Many parts have a
minimum order quantity, so a first order costs more. For assembly use `fab/bom.csv` and
`fab/cpl.csv` in each board folder; check every rotation in the assembler's preview.

**[How to order the handle board](handle/ORDER.md)**: files, settings and an assembly plan.

## How it works

Dock: USB-C 5 V, 1.1 A hold resettable fuse, **thermal switch on two wires (J6, J7)**,
IP6808 wireless transmitter, coil. A thermistor on two wires (J4, J5) sits at the coil.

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
| 10 | PA4 | ISEN_F | ADC4, motor current, 0.08 ohm shunt |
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
| Motor current | PA3, ADC3, 0.10 ohm | PA4, ADC4, **0.08 ohm** (`CFG_SHUNT_MOHM` = 80) |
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

**Motor limit.** The HR8833 cuts current at 200 mV (160 to 240) / 0.08 ohm = 2.5 A
(2.0 to 3.0 A). That is above cartridge A's estimated stall current of about 1.9 A, on
purpose: while the driver limits, it adds pauses the firmware cannot see, and the current
reads too low to trip the stall stop. R4 is 80 milliohm, 1 W. Do not fit another value. Firmware stops at once at 1.2 A, and after 0.3 s above 0.9 A
(cartridge A) or 0.8 A (cartridge B). Supported motor: 2.4 to 3.7 V, **no more than about
0.6 A under brushing load**, stall current below about 2 A. The connector contacts are
rated 1 A. The real running currents of both motors are **unmeasured**, and we found no
source for either one under load. Measure them before trusting these limits.

Below 15 % duty the current reading is low, so early in the soft start the HR8833's own
limit is the main protection.

Both halves of the HR8833 share the one shunt R4. The datasheet confirms parallel use
(p. 11), but its drawing has the sense pins grounded. **Check on the bench** that the
current limit works, and at what current, with the shared shunt.

**Cell overcurrent.** HY2112-BB trips at 135 to 165 mV over two FS8205A transistors,
19.5 to 31.5 milliohm each: about 3 A typical, 2.1 A worst case at 25 C, less when hot.
The trip takes 9 to 15 ms (12 typical, datasheet p. 9). The firmware's own stop also takes
up to about 15 ms, so in a hard jam **either may act first**. A short circuit trips in 200
to 400 us. After a trip the chip **recovers by itself, without the dock**, once the
resistance across the battery output is high enough (p. 12). The datasheet does not give
that resistance. It should be reached, because the controller loses power and R7 then turns
the bridge off, but **test it on the bench**: jam the motor, then see that the brush starts
again off the dock. HY2112-CB is the fallback if
nuisance trips appear. HB must not be used: it trips at 3.65 V, the charge voltage.

**1.5 A fuse against a 2 A motor.** It trips at 3 A, so 2.0 A for 0.3 s does not trip it.
Hold current drops to about 1.2 A when warm, still above the 0.6 A running limit. When
tripped it dissipates about 0.6 to 0.8 W close to the cell.

**Copper.** Calculated from the finished layout, both directions of the motor loop:
each step between cell pad and connector is 0.2 to 18.5 milliohm (the highest is M-).

**CELL+ before the fuse.** J2 sits directly beside F1. This net exists only on the top
layer: no vias, and no copper on the inner layers or on the back, which faces the cell can.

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

**Asleep.** Estimated about 30 uA in total. The sensor is on for about 0.25 ms per look. A full 600 mAh cell lasts over two years.

**Receiver enable.** N_EN goes to ground through R30, 10k, so the receiver is on whenever
it has power. The maker's start-up circuit (IP6831 V1.13 p. 8, figure 3) is **not on the
board, not even as empty footprints**: it would have cut into the cell return or the
charger feed. To try it, remove R30 and wire it to R30's upper pad.

**Dock heat sensing.**

| Part | Choice | Facts |
|---|---|---|
| Thermistor, J4 and J5 | Semitec 103JT-025, 10k 1 % | B25/85 3435 (Semitec S08-U007 p. 1). The old on-board Murata part is 3380 at 25/50 and 3434 at 25/85, so the curve is the same. Film type for the 0.8 mm space; **check the thickness**, the 0.5 mm figure is from listings. About $0.67 |
| Thermal switch, J6 and J7 | Xucheng KSD9700-60/5JSB, LCSC C156510 or C51934108, about $0.42 | Normally closed, opens at 60 +-5 C, closes by itself near 40 C. About 19 x 7.4 x 3.6 mm **from a shop listing**. Fits the 20 x 8 x 5 mm pocket. Metal case: insulate it |

**The switch's DC rating is not confirmed for the part we chose.** Its maker states only
250 V AC, 5 A. Another maker (Infeimi) rates its own KSD9700 at 5 V DC 1 A for 50,000
operations and 12 V DC 5 A for 20,000. The dock fuse holds 1.1 A and trips at 2.2 A.
Test the switch at 5 V and 2.2 A, or buy one with a written DC rating. Thermik's C01 has
one (12 V DC, 60 C available) but is 9 mm wide and does not fit the pocket. The switch
closes again when it cools, so a lasting fault makes the dock cycle. Never bridge J6 and J7.

**Dock chip.** The datasheet names IP6808_5W (V1.0 p. 2 and p. 12). We found no seller for it. LCSC sells
only IP6808_NF (C515682), which is probably blank. U1 is therefore marked **not orderable,
needs the seller's confirmation**. Ask for "IP6808 with the 5 W firmware loaded", and ask:

- What must pins 7 and 8 connect to? The pin table calls them DM and DP (p. 3), the maker's
  drawings SEL2 and SEL1 (p. 11 and 13), with no connection shown. **Unknown.** They are open here.
- Does the 5 W firmware read the thermistor? The datasheet says the 5 W design does not
  need one (p. 8). If it is ignored, only the thermal switch acts on heat.

**Fallback for the first prototype:** a bought 5 V transmitter with metal detection, in place
of this board. Keep the thermal switch in its 5 V lead.

| Module | Metal detection | Price |
|---|---|---|
| ST STEVAL-ISB047V1, 5 W mode from 5 V USB | Stated by ST | Not found, check stock |
| [Btree 5 W module](https://www.amazon.com/dp/B0CLJK94LV) | Stated by the listing only | Not read |
| [Adafruit 2162](https://www.adafruit.com/product/2162) | **Not mentioned**, so do not leave it unattended | $26.95, in stock |

None was tested, and their coils differ from the 30 mm coil in the dock drawing.

## What each single fault does

| Fault | Result | What still protects |
|---|---|---|
| Firmware hangs | Watchdog resets; bridge sleep pin is pulled low | R7, HR8833 current limit |
| Bridge transistor shorted | Motor may run on, up to stall current | Bridge thermal shutdown, HY2112, F1. **No independent motor switch** |
| Motor stalls | Firmware stops at once above 1.2 A, or after 0.3 s above 0.9 A (A) or 0.8 A (B) | HR8833 limit at 2.0 to 3.0 A, HY2112, F1. **Test by holding a real shaft**, at a full and a nearly empty cell |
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
| Coin or key on the dock | It can heat | IP6808 foreign-object detection, thermistor at the coil, thermal switch at the coil edge |
| IP6808 hangs or a dock MOSFET shorts, coil overheats | Heat at the coil | Thermal switch opens the 5 V at about 60 C, without the chip |
| Thermal switch fails closed | No independent heat cut-out | Thermistor through the IP6808, F1 |
| Thermal switch fails open | Dock is dead | Safe |
| R30 (receiver enable) open | N_EN floats, charging may stop | Not a hazard by itself |

### Residual risks

- Foreign-object detection was tuned by the chip maker for another coil. Metal on the
  dock can get hot. Test it before anyone leaves the dock unattended.
- The dock thermistor's stop (about 47 C, restarts at about 35 C) goes through the IP6808
  itself, and the 5 W firmware may not use it. The thermal switch is the independent cut-out,
  but it senses the coil edge, not a coin in the middle.
- The HY2112 datasheet says the part is not intended for equipment that affects the human
  body. Use it for **bench prototypes only**, not in a brush that is sold or given away.
  Pick another part first.
- CN3058E with a shorted thermistor: not settled, needs a bench test.
- The chargers, receiver and coil heat a sealed tube with the cell. Not simulated.
- The system is not Qi certified, and no EMC test has been done.

## Datasheet points

| Point | Status |
|---|---|
| PA3 = TIM1_CH1 on AF13, PA1 = TIM1_CH4 on AF13 | Confirmed, PY32F002A datasheet table 3-3, p. 29 |
| HR8833: both inputs low = coast, both high = brake | Confirmed, datasheet p. 8 |
| HR8833: sleep low turns the outputs off | Confirmed, with the TI DRV8833 text |
| HR8833: external 20 kHz PWM | **Not confirmed.** No limit stated; timing figures allow it |
| HR8833: two bridges in parallel | Confirmed, datasheet p. 11, but drawn with grounded sense pins. **Shared shunt: bench check** |
| HY2112-BB voltages and 150 mV trip | Confirmed, datasheet p. 6 table 1 |
| HY2112-BB overcurrent delay 9 to 15 ms, recovery without a charger | Confirmed, p. 9 and 12. Release resistance **not stated** |
| FS8205A resistance and pinout | Confirmed, Tech Public datasheet p. 1 and 2 |
| CN3058E current formula, end voltage, 6.5 V maximum, TEMP limits | Confirmed |
| Shorted thermistor stops the CN3058E | **Not settled**, calculated only. Bench test |
| IP6831 pinout, 5.0 to 5.1 V, 400 mA, OUT maximum 7 V, N_EN levels | Confirmed, V1.13 |
| IP6831 coil inductance range | **Not confirmed**, not stated |
| IP6831 output with sudden coil movement | **Not confirmed**, not stated |
| DRV5053RA supply 2.5 to 38 V, start 50 us maximum | Confirmed, TI SLIS153D p. 5 and 6 |
| Hall supply is about 2.67 V at a 2.7 V cell | Calculated |
| Magnetic field at the sensor | **Not confirmed**, calculated for N35 |
| IP6808 pinout | Confirmed, datasheet p. 11 |
| IP6808 "_NF" order code carries the 5 W firmware | **Not confirmed**, probably blank |
| IP6808 pins 7 and 8 in the 5 W version | **Unknown**, see above |
| IP6808 thermistor used by the 5 W firmware | **Unknown**, p. 8 says not needed |
| KSD9700-60 DC rating | **Not stated** by its maker |
| Running current of both motors under load | **Unmeasured**, no source found |
| FF-180SH-2282 stall current | **Not confirmed**, no manufacturer datasheet found |
| 0.4/0.2 mm vias on 4 layers | JLCPCB makes them, but [they cost more](https://jlcpcb.com/capabilities/pcb-capabilities) than 0.45 mm ones. Amount not stated |

## Firmware requirements

1. **Start-up:** bridge sleep low, PA12 as input, then read reset cause.
2. **Asleep:** wake about 20 times a second by timer. PA0 low, wait 100 us, read PA6,
   PA0 high, about 0.25 ms in all. Keep PA12 as input or low off the dock (driving it high costs 3 uA).
3. **Before a start:** not on dock; ID ratio near 50 % (A, 10k) or 25 % (B, 3.3k), anything
   else refused; cell above 3.0 V; cell temperature valid.
4. **Running:** A in one direction, 20 to 50 kHz PWM, soft ramp. B alternates at 220 to
   360 Hz. Pause every 30 s, stop at 2 min, hard stop at 3 min.
5. **Stop on:** 1.2 A at once; more than 0.9 A (A) or 0.8 A (B) for 0.3 s; cell low, too hot, ID change, dock present.
   The bridge needs 2.7 V at its supply pin, so stop slightly above 2.7 V, not below it.
6. **Charging:** read own thermistor; PA12 high if it is out of range, if the cell passes
   3.8 V, or after 5 h. **Never** pull the charger's TEMP pin low to stop charging.
7. **Watchdog** always on. Reset must leave the bridge asleep.

## Deviations from the interface

- Four copper layers and 0.4/0.2 mm vias. Two layers did not route fully at this size.
- Thermistor pads sit at 18 to 33 mm from the front edge, spread, not in one row.
- The IP6831 start-up circuit is left out, for space. Only its 10k resistor is fitted.
- C16 and C17 are X7R, for size and cost. They drift with voltage and temperature.

Heights that matter: cartridge and coil connectors 2.95 mm, push switch (if fitted) 2.0,
charger 1.75, SOT-23 1.4, 0805 capacitors 1.25, 0603 capacitors 1.1 at most, F1 and HR8833 1.2, receiver and controller 0.8.
All are inside the height profile. In the STEP of the handle the front-left board corner is the origin; the board spans X 0 to 15 and Y 0 to -50 mm. Dock: USB-C 3.2 mm. Its 3D model is a plain block we drew from the footprint and that height, not the maker's.

## Second sources

If a part is out of stock. Compared on paper from the datasheets, not tried. Stock read on 2026-12-25.

| Part | Replacement | Notes |
|---|---|---|
| R4, 80 milliohm 1 % 1 W | UNI-ROYAL TL061WF800MT5E (C48579210), NCT LRAN12CFTR080 (C50314688), Yageo PE1206FRF470R08L | Same value, so the firmware does not change. The Yageo one had only 143 in stock |
| U2, HR8833 | **TI DRV8833PWPR** (C50506), sold by many shops | Same pins and the same 200 mV current limit. About $1.59 instead of $0.36 |
| U5, CN3058E | CN3158 (C559032) | Same pins and thermistor limits. Charges 2.5 % slower with the same R2 value. Same maker, and also mainly sold in China |
| U1, HY2112-BB | HY2112-CB (C168764), about 14,000 in stock | Only as described under cell overcurrent. **No second maker found.** Buy spares |
| U6, IP6831 | **None with the same pins.** | Only LCSC and JLCPCB. Buy spares. A later board could use TI's BQ51013B, which needs a new layout |
| U1 of the dock, IP6808 | None | The reason not to order the dock board |

## First power-up

**Follow the full [bench procedure](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-5iunv0/firmware/bring-up.md).** In short:

Do not connect a cell first. Use a current-limited 3.3 V supply on CELL+ and CELL- at
50 mA. Check TP5 (supply), then program through TP1, TP2, TP3 and TP4. Test the charger with a 5 V
limited supply on TP6 and a resistor load before using any cell.

Test pads: TP1 SWDIO, TP2 SWCLK, TP3 reset, TP4 ground, TP5 supply, TP6 receiver 5 V,
TP8 M+, TP9 M-. TP7 (rectifier) was dropped for space; probe C22.
