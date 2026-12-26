# Safety and waterproofing plan

For the first prototype of the [design brief](02-design-brief.md), v0.3, which has a display, a joystick and Bluetooth. Written 2026-12-25 from datasheets, regulations and calculation. **No test here has been run, and this is not a certification claim.**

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
| Charging too cold or too hot | The cell allows 0 to 45 °C [S]. The charger watches a thermistor on the cell and stops by itself at about 3 and 41 °C [C] | A cell at down to -1 °C could still charge at worst, so the firmware also pauses charging below 5 °C or above 45 °C. It measures the controller chip, not the cell, so this is only a rough second check. Not tested yet. There is only [one thermistor on the cell](#one-thermistor-on-the-cell) |
| Charging that never ends | We found no safety timer in the charger datasheet [S]. Firmware counts time and can switch the charger off | Test it on the board |
| Too much voltage from the receiver | The charger's absolute limit is 6.5 V [S] | The receiver must be regulated, or clamped below that |
| Short circuit | Protection chip, then a resettable fuse at the cell contact | Fuse is in the circuit. Test it on the bench |
| Cell fitted backwards | A guard ring stops a flat end touching the front contact | **It needs a button-top cell.** Some 14500 LiFePO4 cells are flat-top [S] and will not connect |
| Ordinary Li-ion cell fitted | It is only undercharged. Firmware refuses above 3.9 V | A partly charged one still looks normal |
| Cell vents in a sealed housing | Membrane vent in the tail cap | Flow is neither calculated nor tested. The gas is flammable, mainly hydrogen [R] |
| Brushed motor sparks near vented gas | Cartridge A's motor shares the sealed space with the cell. The motor is locked out on the charger, and [stops when the controller is hot](#one-thermistor-on-the-cell) | The controller does not measure the cell. A gas barrier has not been studied |
| Cell slowly emptied in storage | Standby is estimated at 0.2 mA, so a full cell lasts about 3 to 4 months [C]. The protection chip then disconnects | Charge before storing. Recharge a cell found empty only while watching it |
| Cell rubs on the board | 0.3 mm gap, no exposed pads on the back | Add insulating film at least 0.1 mm thick |
| Metal object on the Qi pad heats up | The pad's own metal detection, if it has it | Use a Qi-certified pad and do the coin test on the exact model |

**Protection chip.** The charger can reach 3.65 V. These figures are from the [HY2112 datasheet](https://elektrotanya.com/sites/default/files/comment/2020/06/hy2112_hycon.pdf) [S]; trip voltage is ±25 mV.

| Suffix | Overcharge trip | Current sense | Verdict |
|---|---:|---:|---|
| AB | 3.75 V | 100 mV | Voltage fits. About 2 A, so cartridge A's stall may trip it |
| **BB** | 3.75 V | 150 mV | **First choice.** About 3 A |
| CB | 3.75 V | 200 mV | Second choice. About 4 A |
| HB | 3.65 V | 200 mV | **Do not use.** It can trip at 3.625 V, below the charger's maximum |

The currents assume about 50 mΩ for the FS8205A pair [J]; check its datasheet. The HY2112 datasheet also says the part is not intended for equipment affecting the human body [S]. That is acceptable for a prototype, but a product needs a different part or the maker's agreement.

#### One thermistor on the cell

The earlier board had two thermistors on the cell. The display version keeps only the charger's, because the controller has no pin left. The board work decided on 2026-12-25 not to add a second sensor. Instead, the charger's own limits are tighter, so that it protects the cell without the controller.

| If the thermistor | What happens |
|---|---|
| loses a wire | Charging stops [S] |
| shorts | Charging should stop, because of a 1 kΩ resistor. Calculated, not tested: the datasheet says that a grounded pin turns the check off, but not at what voltage [S] |
| **comes loose from the cell** | **Still open until tested.** A printed plug should prevent it. If it happens, the thermistor reads too cool, so the charger can go on while the cell is too hot. The lower stop temperature does not fix this |

**What limits the danger of a loose thermistor today.** None of these detects it:

- **Fixing.** A soft printed plug presses the thermistor on the middle of the cell, and the closed housing holds the plug in place. **Print the plug 0.4 mm longer than drawn,** or it only touches and does not press. It is drawn, but not printed or tested. It has to be put back whenever the cell is changed.
- **Time.** The firmware stops charging after 5 hours. A normal charge takes 3 to 4, so a cell can be hot for hours first. The charger chip has no timer of its own that we found.
- **Current and voltage.** Charging is limited to about 0.2 A, and ends at 3.65 V at most, whatever the thermistor says.
- **Controller temperature.** In the [draft firmware for the button version](https://github.com/0xarn-io/OpenToothbrush/pull/14), the controller reads its own chip's sensor. The motor does not start above 44 °C and stops above 50 °C. Charging pauses below 5 °C and above 45 °C. If the sensor fails, the motor does not start or stops, and charging pauses. **This is the chip, not the board or the cell,** and how much warmer it reads has not been measured. The older handle's firmware has the same motor limits but reads the joystick sensor.

Do the loose thermistor test in [stage 4](#stage-4-real-cell). Until it has passed, **put a separate thermometer on the cell for every charge, and stop at 45 °C.** Charging stays watched after that too, as the [stop rules](#stop-rules) say.

**Charger settings** for the CN3058E [C, from the datasheet]:

- The board uses 6.8 kΩ, which sets about 179 mA, or 152 to 206 mA with tolerance. That suits both cells we checked; one limits charging to 250 mA.
- Thermistor divider: two 15 kΩ resistors side by side from the input to TEMP, and 1 kΩ in series with the thermistor. The charger's limits are 45% and 80% of its input, each ±2.5 points [[datasheet](https://datasheet.lcsc.com/datasheet/pdf/c2fba8a9dda740799823fd0325227819.pdf?productCode=C112011), p. 5].
- **Use only a 10 kΩ ±1%, B25/50 3950 ±1% thermistor,** such as [C13879](https://www.lcsc.com/product-detail/C13879.html). A common B3435 type would stop charging only at about 43 °C, or 47 °C at worst.

  | Charging stops at [C] | Typical | Range with part tolerances |
  |---|---:|---:|
  | Hot | 40.8 °C | 37.1 to 44.8 °C |
  | Cold | 2.8 °C | -1.1 to 6.5 °C |

- An open thermistor suspends charging. The controller can also stop charging, with a switch on the charger's input. **Never stop charging by pulling TEMP low: that turns the temperature check off.**
- Charge timer: 5 hours. A normal charge takes 3 to 4.
- **The controller now also runs the screen and Bluetooth.** Cell protection, the charger's own full stop and its thermistor work without it, and must stay that way.

### Water

| Path | Risk | Control |
|---|---|---|
| Boot | Tears or tires. It twists ±25 degrees at 70 Hz, about 6 million times a year [C] | Test it alone first. Replace on a schedule once life is known |
| Backup shaft seal | Rubs on the shaft, about 20 m per session [C] | Silicone grease; smooth steel shaft |
| Tail and front plugs | Printed walls can weep between layers, and the wall behind the coil is only 1.2 mm | Coat them. Test each plug alone |
| O-rings | Scratches from a rough bore or a sharp edge | Chamfer the housing; grease |
| Warm to cold | A handle closed at 40 °C and cooled to 15 °C pulls about 8 kPa of suction, like 0.8 m more water [C] | The vent equalises it; the cycle test below checks it |
| Vent membrane | Toothpaste clogs it or lifts its edge | Recess it; rinse; include it in the soak test |
| Touch controls, planned | None. The thumb works through the closed wall | The wall stays unbroken, so there is no pad seal to test or replace |
| Joystick, older handle | None through the wall. The nub moves outside the housing, and a sensor reads its magnet through it | Water gets behind the nub, so rinse it. Look for mould and rust |
| Display | None through the wall. It sits inside the clear housing | Damp or fog under the window means a leak: stop using it |
| Longer handle, about 12 mm more than the first design | More length to bend or crack when dropped | Repeat the drop test on the final length |
| Printed resin housing cracks | The body is [tough resin](05-bill-of-materials.md#resin-for-the-housing), but the clear window is more brittle. Not tested yet | Round every inside corner; no threadlocker on the resin. Drop-test the final body, then repeat the leak test. Do not use a cracked body |
| Printed resin housing leaks | A print flaw, a rough O-ring face, or the joint around the window | Sand the O-ring faces smooth. Test every body alone before any electronics go in |

At 1 m depth, water pushes on a plug with only about 3.4 N, or 6.2 N with the cooling suction added [C]. The screws hold easily; leakage is the problem, not strength.

### Mouth, skin and moving parts

| Hazard | Control |
|---|---|
| Head comes off | 20 N pull test on every head type [J]. The neck key and shaft fit are unmeasured, so expect to iterate |
| Shaft pulls out of the handle | **Add a shoulder or cross-pin.** Friction alone is not enough. Glue alone is not either, unless the joint survives a pull test after soaking and after the jam test |
| **Skin contact with the grip** | The hand holds it wet every day. **Print it in a TPU whose maker shows [skin-contact tests](11-display-version-parts.md#soft-grip).** Stop using it if the skin gets red or itchy |
| Water stays under the soft grip | Mould can grow there. Make the grip removable, and take it off to rinse and dry |
| Water or foam looks like a touch, or hides one | The firmware stops the motor by [these rules](#how-touch-stops-the-motor). A start needs two short taps, and a held touch never starts it. Test it on the [bench](#stage-3-electronics-on-the-bench-supply-instead-of-a-cell) |
| **Remaining risk:** the touch chip answers and its readings move, but it cannot feel the finger | A tap then does nothing, and the motor runs until the brushing time ends. The 3 min guard is the backstop. To stop sooner, put the brush on its charging pad. Otherwise take it out of the mouth and wait |
| Joystick magnet, 6 x 2 mm, comes loose (older handle) | **Seal it completely inside the flexible nub with epoxy.** Pull and bend the nub before use, and stop using it if the TPU tears. A swallowed magnet is dangerous, and two are far worse |
| Screw or spring comes loose | Screws sit below the surface |
| Joystick pressed by accident, or by another magnet (older handle) | The motor is off on the charger by hardware, and stops after 3 min at most. A failed sensor stops it too |
| The warning for pressing too hard is wrong | It is a hint, not a protection. There is no warning if the gauge is missing, fails or was never calibrated. It must never change a safety limit. The two motor dips only lower the speed, never raise it. The motor's own stall stop works without the gauge |
| The gauge's metal strip bends for good or breaks | A hard stop limits how far it bends [not drawn in the final case yet]. After a hard drop, check the reading on a kitchen scale |
| Display glass breaks | It is inside the housing. If the housing or glass is cracked, do not use the brush |
| Bluetooth starts or changes something | It must never start the motor or change a safety limit. Pairing has to be opened by touch. The radio stays off while the motor runs |
| Head jams or bites | Firmware stops on a stall within about 0.3 s. The output is limited by the motor's small power |
| The pinion slips, or gear teeth break, in a jam | The motor then spins freely and the brush stops. The pinion is meant to slip first. All pieces stay inside the sealed body. Not tested |
| Pinch at the neck | Keep the gap around the shaft covered by the boot |
| Materials near the mouth | Only commercial heads go in the mouth. Boot: platinum-cure silicone sold for food or skin contact. **Housing resin: the makers' claims we found cover skin, not the mouth,** and only for parts washed and cured as instructed. The neck gets wet with saliva, so its material is still open |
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
| [EU 2014/53/EU](https://eur-lex.europa.eu/eli/dir/2014/53/oj), radio equipment | The brush now has Bluetooth, with our own antenna circuit | It [covers radio, electrical safety and interference together](https://vde.com/resource/blob/2257746/305090fb24a3738e51dbe4a523c4be35/red-kundeninformation-en-data.pdf) [R]. We use a bare chip, so there is no tested radio module to rely on |
| 21 CFR 872.6865 | US class for powered toothbrushes | Treated as a medical device by the FDA [R] |

These matter if anyone sells or gives away finished units. A personal build is a different case, but the hazards are the same.

## How touch stops the motor

As written in the [draft touch firmware](https://github.com/0xarn-io/OpenToothbrush/pull/15). **It has only been tested on a PC, never on a real chip.** The times are first guesses.

| What happens | The motor stops after |
|---|---|
| A single tap | About 0.1 s from lifting the finger |
| The touch chip or its data lines go silent, or the chip restarts | 0.1 s |
| The chip answers, but keeps adjusting itself | 0.5 s |
| The pads are covered without a break, by a thumb or by water | 8 s. From 3 s the screen says "Lift thumb" |
| Every reading is completely frozen | 10 s, and the touch chip is reset |
| The brush is put on a charging pad | At once, by hardware |
| The brushing time ends | At the time set in the menu |
| Motor guard, which needs neither the touch chip nor the data lines | 3 min |

After any of these stops, only a new double tap starts the motor again.

## Test plan

Write down the date, handle number, print settings and result for each. A failed test means fix and restart that stage. Limits without a source are ours [J].

**Kit:** current-limited bench supply, multimeter, thermocouple or thermistor logger, kitchen scale or luggage scale, water-indicator paper, a 1 m pipe or deep bucket, dummy cell weight, stopwatch.

### Stage 1. Parts alone, no cell

| Test | Method | Pass |
|---|---|---|
| Housing leak | The empty housing, closed with its real plugs, indicator paper inside, 30 min at 1 m. Repeat for every printed body | Paper dry |
| Window joint leak | First the printed test cup with its window, filled with water and left on paper for a day. Then the real body with its glued window, held under water with the window down, 30 min at 1 m. Look along the whole joint. Repeat the body test after the drop test | Paper dry; no water in the joint |
| Coil wire hole leak | The body with the coil's two wires through the hole behind the cell, and the hole, groove and pocket filled with epoxy. Indicator paper inside at the hole, 30 min at 1 m. Then pull each wire gently and repeat | Paper dry; the epoxy has not come loose |
| Plug leak | Plug in a short printed piece of the housing, indicator paper inside, 30 min at 1 m | Paper dry |
| Boot leak | Same, with the shaft fitted | Paper dry |
| Crank life | Run the drive on a bench supply for 10 h with a head on, brush lightly loaded | Under 10% change in speed or current; no metal dust; no new rattle; no visible wear on the gear teeth |
| Boot life | Run 10 h in water with a little toothpaste, then repeat the boot leak test | Paper dry; no tears at 10x magnification |
| Speed | Phone slow-motion video or audio spectrum | 63 to 73 Hz loaded |

Ten hours is 300 two-minute sessions, or five months at two a day. It shows early failure, not full life.

### Stage 2. Sealed handle, dummy cell, no electronics

1. **Quick bubble check.** Block the vent. Close the handle at 20 °C and hold it in 45 °C water for 2 min. No steady bubbles.
2. **Immersion.** Vent open, 30 min at 1 m. Paper dry.
3. **Warm to cold.** 15 min in 40 °C water, then straight into 15 °C water for 15 min. Five cycles. Paper dry.
4. **Pull.** Head: 20 N for 10 s. Shaft, plugs and boot: 50 N for 1 min. Joystick nub: 20 N for 10 s [J]. Nothing moves or loosens.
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
| Thermistor hot, cold, open, **shorted** | Swap in fixed resistors | The charger stops in all four **by itself**, with the controller held in reset |
| Controller's own limits | Cool the controller below 5 °C, then warm it above 45 °C while charging. Warm it above 50 °C with the motor running | Charging pauses; the motor stops and does not start again above 44 °C. In the firmware, but not tested on a board |
| Timer | Shorten it in a test build | Charging stops |
| Receiver overvoltage | Put the brush as close to the pad's coil as possible with no load. Repeat with every pad model | Charger input stays below 6 V |
| Stall | Hold the shaft. Also jam it suddenly at full speed, ten times | Stops within 0.5 s; protection does not trip; supply does not collapse; no gear tooth or crank part breaks |
| Frozen firmware | Halt the main loop in a test build, also with the screen and Bluetooth busy | Motor off by watchdog |
| Touch signal | Through the real case, log the signal of a finger on each pad, with a small and a large thumb | Every pad gives a clear signal, well above its noise. Set the thresholds from these numbers |
| Touch, wet | Motor running. Try a resting thumb, toothpaste foam, a wet case, a hollow full of water, and running water | The motor stops as in the [stop rules](#how-touch-stops-the-motor), and never starts by itself. Note every tap that is missed |
| Touch noise | Nobody touching. Log every pad with the motor off, starting, running and stalled | No false taps or swipes |
| Touch chip's supply | Watch its 3.3 V supply on an oscilloscope while the motor starts and stalls, with the supply set to the voltage of a nearly empty cell | Stays above 3.0 V, and the chip reports no restart |
| Touch chip fault | While running, unplug the chip, short its two data lines, then hold it in reset | Motor stops within 0.1 s, and starts again only after a double tap |
| Strain gauge fault | Unplug the gauge, then short its two signal wires, while running | No warning, and the screen never says the pressure is right. Motor, stall stop and time limit work as before |
| Display fault | Disconnect the display, then short its two data lines | Motor stops, or keeps working normally. Never runs on without control |
| Coin on the pad | Steel coin, 10 min, watched, on a tile | Coin and pad below 60 °C |

### Stage 4. Real cell

1. **Open housing, outdoors or on a tile, watched.** Full charge. Log cell temperature and voltage every 5 min. Pass: cell stays under 40 °C, ends at 3.55 to 3.65 V, finishes within 5 h. Stop at 45 °C.
2. **Closed handle, vent fitted, watched.** Same limits. The outside stays under 40 °C.
3. **Loose thermistor, open housing, watched.** Only after steps 1 and 2 pass. Lift the thermistor about 2 mm off the cell and charge again with a separate thermometer on the cell. Note the difference between the two. Stop at 45 °C. This shows how much a loose thermistor hides. It does not make one safe.
4. **Run time.** Full charge, then 2 min on and 2 min off until it stops. Pass: at least 28 minutes of running, or a week at two sessions a day. The estimate is a little under 75 minutes.
5. **Hot run.** Run 10 min without a break in a 25 °C room, with the time limit removed. Outside under 40 °C, motor case under 60 °C.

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
| 2 | Controller reads a second thermistor and can cut the charger's input. 5 h timer | Brief, PCB, firmware. **Replaced in the display version** by [tighter charger limits](#one-thermistor-on-the-cell) |
| 3 | Receiver output regulated or clamped below 6.5 V | Brief, PCB |
| 4 | Resettable fuse, about 1.5 A hold, beside the cell contact | Brief, PCB |
| 5 | Button-top cell only; mark polarity inside the housing | Brief, CAD |
| 6 | Vent is required, not optional. The draft CAD already has a 2.5 mm hole and 8 mm patch (now 3 mm and 10 mm); use 3 mm or more if there is room, and confirm gas can get past the cell and coil to reach it | Brief, CAD |
| 7 | Shaft held by a shoulder or cross-pin, not friction | Brief, CAD |
| 8 | Insulating film between cell and board; joystick magnet sealed inside its nub | Brief, CAD |
| 9 | Qi-certified pad that passes the coin test. This replaces the thermal cut-out planned for our own dock | Parts list, bench |

## Biggest things we do not know

1. Whether the vent can pass gas fast enough from a failing cell. We have no figure for this cell. This is why charging stays supervised.
2. How long the boot lasts at ±25 degrees.
3. Whether printed crank parts last beyond a few hours.
4. The real grip of an Oral-B head on our shaft and neck.
5. Whether the charger really stops when its thermistor shorts, and how to notice one that has come loose from the cell.
6. How long the flexible joystick lasts before it tears.
