# Safety and waterproofing plan

For the first prototype of the [design brief](02-design-brief.md), v0.2. Written 2026-12-25 from datasheets, regulations and calculation. **No test here has been run, and this is not a certification claim.**

Tags: **[S]** source read by us, **[R]** seen only in search results or a summary, **[C]** our calculation, **[J]** our own judgement or chosen limit.

## Stop rules

1. No charging in the closed handle until the gas vent is fitted and its air path is checked.
2. No unattended charging of any prototype, vent or not. The vent is not proven for a failing cell.
3. No use in the mouth until every test in [stage 5](#stage-5-before-first-mouth-use) passes on that same handle.
4. First users are informed adults who built it or watched it tested. No children.
5. After a leak, a drop with visible damage, or a hot or swollen cell: stop, take the cell out if it is cool, and do not reuse the cell.
6. Never puncture, short, overcharge or heat a real cell to see what happens. Fault tests use a bench supply in place of the cell.

## Hazards and what the design does

### Cell and charging

| Hazard | Control | Still open |
|---|---|---|
| Overcharge | Charger stops at 3.55 to 3.65 V [S]. A separate protection chip disconnects above that | Pick the right chip suffix, below |
| Charging too cold or too hot | The cell allows 0 to 45 °C [S]. The charger watches a thermistor on the cell | **If the thermistor shorts, the charger silently ignores temperature** [S] |
| Charging that never ends | We found no safety timer in the charger datasheet [S]. Firmware counts time | Firmware needs a real way to cut charging |
| Too much voltage from the receiver | The charger's absolute limit is 6.5 V [S] | The receiver must be regulated, or clamped below that |
| Short circuit | Protection chip, then a resettable fuse at the cell contact | Fuse is new; not yet in the design |
| Cell fitted backwards | A guard ring stops a flat end touching the front contact | **It needs a button-top cell.** Some 14500 LiFePO4 cells are flat-top [S] and will not connect |
| Ordinary Li-ion cell fitted | It is only undercharged. Firmware refuses above 3.9 V | A partly charged one still looks normal |
| Cell vents in a sealed tube | Membrane vent in the tail cap | Flow is neither calculated nor tested. The gas is flammable, mainly hydrogen [R] |
| Brushed motor sparks near vented gas | Cartridge A's motor shares the sealed space with the cell. The motor is locked out on the dock, and stops when the cell is hot | Lower the running limit to 50 °C. A gas barrier has not been studied |
| Cell rubs on the board | 0.3 mm gap, no exposed pads on the back | Add insulating film at least 0.1 mm thick |
| Metal object on the dock heats up | Supply current limit | Add a thermal cut-out; do the coin test |

**Protection chip.** The charger can reach 3.65 V. These figures are from the [HY2112 datasheet](https://elektrotanya.com/sites/default/files/comment/2020/06/hy2112_hycon.pdf) [S]; trip voltage is ±25 mV.

| Suffix | Overcharge trip | Current sense | Verdict |
|---|---:|---:|---|
| AB | 3.75 V | 100 mV | Voltage fits. About 2 A, so cartridge A's stall may trip it |
| **BB** | 3.75 V | 150 mV | **First choice.** About 3 A |
| CB | 3.75 V | 200 mV | Second choice. About 4 A |
| HB | 3.65 V | 200 mV | **Do not use.** It can trip at 3.625 V, below the charger's maximum |

The currents assume about 50 mΩ for the FS8205A pair [J]; check its datasheet. The HY2112 datasheet also says the part is not intended for equipment affecting the human body [S]. That is acceptable for a prototype, but a product needs a different part or the maker's agreement.

**Charger settings** for the CN3058E [C, from the datasheet]:

- 6.09 kΩ sets 200 mA, ±15%. That suits both cells we checked; one limits charging to 250 mA.
- Thermistor divider, for a 10k B3950 part: 5.76 kΩ from the input to TEMP, 115 kΩ from TEMP to ground. Charging runs from about 3 to 42 °C, and part tolerance should keep the hot limit below 45 °C.
- An open thermistor suspends charging. A shorted one does not, so **the controller needs its own second thermistor on the cell** and must stop charging with a switch on the charger's input. **Never stop charging by pulling TEMP low: that turns the temperature check off.**
- Charge timer: 5 hours. A normal charge takes 3 to 4.

### Water

| Path | Risk | Control |
|---|---|---|
| Boot | Tears or tires. It twists ±25 degrees at 70 Hz, about 6 million times a year [C] | Test it alone first. Replace on a schedule once life is known |
| Backup shaft seal | Rubs on the shaft, about 20 m per session [C] | Silicone grease; smooth steel shaft |
| Tail and front plugs | Printed walls can weep between layers, and the wall behind the coil is only 1.2 mm | Coat them. Test each plug alone |
| O-rings | Scratches from a rough bore or a sharp edge | Chamfer the tube; grease |
| Warm to cold | A handle closed at 40 °C and cooled to 15 °C pulls about 8 kPa of suction, like 0.8 m more water [C] | The vent equalises it; the cycle test below checks it |
| Vent membrane | Toothpaste clogs it or lifts its edge | Recess it; rinse; include it in the soak test |
| Tube cracks | Polycarbonate can crack near drilled holes and with some threadlockers [J] | No threadlocker on the tube; deburr holes; inspect |

At 1 m depth, water pushes on a plug with only about 3.4 N, or 6.2 N with the cooling suction added [C]. The screws hold easily; leakage is the problem, not strength.

### Mouth, skin and moving parts

| Hazard | Control |
|---|---|
| Head comes off | 20 N pull test on every head type [J]. The neck key and shaft fit are unmeasured, so expect to iterate |
| Shaft pulls out of the handle | **Add a shoulder or cross-pin.** Friction alone is not enough. Glue alone is not either, unless the joint survives a pull test after soaking and after the jam test |
| Magnet, screw or spring comes loose | Pot or cap the button magnet. Screws sit below the surface. A swallowed magnet is dangerous |
| Head jams or bites | Firmware stops on a stall within about 0.3 s. The output is limited by the motor's small power |
| Pinch at the neck | Keep the gap around the shaft covered by the boot |
| Materials near the mouth | Only commercial heads go in the mouth. Boot: platinum-cure silicone sold for food or skin contact |
| Hygiene of printed parts | Layer lines hold water and paste. Coat and smooth the neck, which sits under the head. Remove the head and rinse after use; do not share |
| Grease and metal dust | They must stay behind the boot. Look for grey residue at the neck after the wear test |
| Heat | Running heats the handle little: under 2 K for a 2 min session at 1 W [C]. Charging is the hotter case, about 0.4 W in the charger chip [C] |

## Standards, for reference

We have not bought or tested to any of these. Read the current text before relying on a detail.

| Document | Why it matters | What we know it asks for |
|---|---|---|
| [IEC 60335-2-52:2021](https://webstore.iec.ch/en/publication/67807), used with IEC 60335-1 | Safety of household oral hygiene appliances, battery ones included | The 2021 edition added a drop test for hand-held parts [S, public abstract only] |
| [ISO 20127:2025](https://cdn.standards.iteh.ai/samples/82097/86215a169a74496ba55187aa03f7ffe0/ISO-20127-2025.pdf) | Powered toothbrushes | Tuft retention, mechanical strength, chemical resistance, bristle ends, electrical safety [S, contents and sample only] |
| IEC 60529, IPX7 | Immersion | 30 min at 1 m [R]. Still water, so it does not cover wear, soap or heat |
| [EU 2023/1542](https://eur-lex.europa.eu/legal-content/EN/TXT/HTML/?uri=CELEX:32023R1542), Article 11 | Batteries in products sold in the EU | From 18 Feb 2027, users must be able to remove portable batteries with common tools, with instructions. There is a narrow exception for washable appliances [S]. Our screw-in design already fits the main rule |
| 21 CFR 872.6865 | US class for powered toothbrushes | Treated as a medical device by the FDA [R] |

These matter if anyone sells or gives away finished units. A personal build is a different case, but the hazards are the same.

## Test plan

Write down the date, handle number, print settings and result for each. A failed test means fix and restart that stage. Limits without a source are ours [J].

**Kit:** current-limited bench supply, multimeter, thermocouple or thermistor logger, kitchen scale or luggage scale, water-indicator paper, a 1 m pipe or deep bucket, dummy cell weight, stopwatch.

### Stage 1. Parts alone, no cell

| Test | Method | Pass |
|---|---|---|
| Plug leak | Plug in a short tube, indicator paper inside, 30 min at 1 m | Paper dry |
| Boot leak | Same, with the shaft fitted | Paper dry |
| Crank life | Run the drive on a bench supply for 10 h with a head on, brush lightly loaded | Under 10% change in speed or current; no metal dust; no new rattle |
| Boot life | Run 10 h in water with a little toothpaste, then repeat the boot leak test | Paper dry; no tears at 10x magnification |
| Speed | Phone slow-motion video or audio spectrum | 63 to 73 Hz loaded |

Ten hours is 300 two-minute sessions, or five months at two a day. It shows early failure, not full life.

### Stage 2. Sealed handle, dummy cell, no electronics

1. **Quick bubble check.** Block the vent. Close the handle at 20 °C and hold it in 45 °C water for 2 min. No steady bubbles.
2. **Immersion.** Vent open, 30 min at 1 m. Paper dry.
3. **Warm to cold.** 15 min in 40 °C water, then straight into 15 °C water for 15 min. Five cycles. Paper dry.
4. **Pull.** Head: 20 N for 10 s. Shaft, plugs and boot: 50 N for 1 min. Nothing moves or loosens.
5. **Drop.** With the dummy weight, 1 m onto hard floor, on each end and on two sides. No cracks, no loose parts.
6. **Soak.** 24 h in toothpaste slurry, then rinse. No swelling, clouding, or lifted vent edge.
7. **Repeat steps 2 and 4.** This repeat is the result that counts.

### Stage 3. Electronics on the bench, supply instead of a cell

Use a supply with a resistor load across it, so it can absorb charge current. Limit it to 500 mA for charging tests.

| Fault | Method | Pass |
|---|---|---|
| Full cell | Raise the fake cell from 3.2 V | Charging ends by 3.65 V |
| Protection | Bypass the charger and raise the voltage slowly to 3.8 V | Disconnects between 3.72 and 3.78 V |
| Low cell | Lower the voltage | Motor stops near 2.8 V; protection opens near 2.1 V |
| Thermistor hot, cold, open, **shorted** | Swap in fixed resistors | Charging stops in all four |
| Timer | Shorten it in a test build | Charging stops |
| Receiver overvoltage | Move the dock coil as close as possible with no load | Charger input stays below 6 V |
| Stall | Hold the shaft | Stops within 0.5 s; protection does not trip; supply does not collapse |
| Frozen firmware | Halt the main loop in a test build | Motor off by watchdog |
| Coin on the dock | Steel coin, 10 min, watched, on a tile | Coin and dock below 60 °C |

### Stage 4. Real cell

1. **Open tube, outdoors or on a tile, watched.** Full charge. Log cell temperature and voltage every 5 min. Pass: cell stays under 40 °C, ends at 3.55 to 3.65 V, finishes within 5 h. Stop at 45 °C.
2. **Closed handle, vent fitted, watched.** Same limits. The outside stays under 40 °C.
3. **Run time.** Full charge, then 2 min on and 2 min off until it stops. Pass: at least 28 minutes of running, or a week at two sessions a day. The estimate is 60 to 100 minutes.
4. **Hot run.** Run 10 min without a break in a 25 °C room, with the time limit removed. Outside under 40 °C, motor case under 60 °C.

### Stage 5. Before first mouth use

- Stages 1 to 4 passed on this handle, and it was not opened since the last immersion test.
- Immersion repeated with the real electronics but **no cell**; then cell fitted, tail plug greased and closed.
- Head pull test repeated with the exact head to be used.
- No sharp edges, loose parts, smell or grey residue at the neck.
- First use: one adult, 30 s, light pressure, over a sink. Then check for water, heat and looseness.
- Repeat the immersion and pull checks after 1 week, 1 month, and every time the handle is opened.

## Changes this plan makes to the design

Changes marked "brief" are already written into the [design brief](02-design-brief.md).

| # | Change | For |
|---|---|---|
| 1 | Protection suffix BB, or CB. Never HB | Brief, PCB |
| 2 | Controller reads a second thermistor and can cut the charger's input. 5 h timer | Brief, PCB, firmware |
| 3 | Receiver output regulated or clamped below 6.5 V | Brief, PCB |
| 4 | Resettable fuse, about 1.5 A hold, beside the cell contact | Brief, PCB |
| 5 | Button-top cell only; mark polarity inside the tube | Brief, CAD |
| 6 | Vent is required, not optional. The draft CAD already has a 2.5 mm hole and 8 mm patch (now 3 mm and 10 mm); use 3 mm or more if there is room, and confirm gas can get past the cell and coil to reach it | Brief, CAD |
| 7 | Shaft held by a shoulder or cross-pin, not friction | Brief, CAD |
| 8 | Insulating film between cell and board; button magnet potted or capped | Brief, CAD |
| 9 | Thermal cut-out in the dock | Brief, dock PCB |

## Biggest things we do not know

1. Whether the vent can pass gas fast enough from a failing cell. We have no figure for this cell. This is why charging stays supervised.
2. How long the boot lasts at ±25 degrees.
3. Whether printed crank parts last beyond a few hours.
4. The real grip of an Oral-B head on our shaft and neck.
