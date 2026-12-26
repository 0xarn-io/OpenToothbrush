# Design brief, v0.3

Status: proposal for the first prototype. Nothing has been built or tested.

**Changed in v0.3:** Arnau dropped the simple version on 2026-12-25. Every brush now has a display, a joystick and Bluetooth, with the screen above the thumb and the joystick mid-handle. **Changed again the same day:** the housing will be printed in resin, and [touch controls](11-display-version-parts.md#touch-controls) replace the joystick. There are no buttons. The joystick notes below describe the older handle. The circuit and pins are in the [display version](../hardware/plus.md), which wins where this page differs. The case and board for this layout are drawn, but not built. The board [cannot be ordered yet](05-bill-of-materials.md#before-ordering-the-boards).

**Being changed now:** on 2026-12-25 Arnau picked a thicker handle, 161 mm long, with the board beside the motor, and a strain gauge that shows [whether you press right](11-display-version-parts.md#strain-gauge). On 2026-12-26 Arnau chose a [1.3 inch screen](11-display-version-parts.md#display) without a light ring, and a [130 toy motor with one pair of gears](#motor-and-gears). The case is now drawn 143 mm long without the neck, with the 130 motor, as a draft in [PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11). The sizes on this page are still those of the 25 mm handle.

**Changed in v0.2:** the Oral-B classic round head is now the main head and the first cartridge. Other brands follow through further cartridges. The cartridge letters have swapped: **A is now Oral-B classic, B is Sonicare-type.**

Evidence is in the [research summary](01-research-summary.md). Shaft dimensions and head motion are in [head interface](03-head-interface.md). Hazards, standards and tests are in the [safety plan](04-safety-and-waterproofing.md).

## The product in one paragraph

A repairable electric toothbrush handle with a housing printed in resin and a printed chassis. The motor, shaft and seal form a **cartridge** that can be swapped. The first cartridge drives Oral-B classic round heads. A second one drives Sonicare-type heads in the same handle with the same electronics, and more can follow. It charges wirelessly on a bought Qi pad, so the handle has no charging port and no button hole. The goal is $25 in parts. The [priced list](05-bill-of-materials.md) currently comes to about $53 without VAT.

## Goals and how we will judge them

| Goal | Requirement for v1 | Check |
|---|---|---|
| Oral-B classic heads first | A genuine Oral-B classic head and at least two third-party copies fit, stay on and oscillate | Fit test; hold 20 N axial pull (provisional figure); 63 to 73 Hz under load |
| Other brands | The cartridge interface accepts a Sonicare-type drive without changing the handle | Fit a dummy cartridge B; build it next |
| Cheap | Parts at or below $25 for one unit, without head, tools or shipping | Priced list |
| Easy to print | FDM, 0.4 mm nozzle, 180 mm bed, no supports on sealing faces | Print it |
| **Buildable at home** (Arnau, 2026-12-25) | Every part is printed, bought as a standard part, or made with hand tools: saw, file, hand drill, pliers, soldering iron. **No machine shop** | [Home-build review](../hardware/home-build.md); someone builds one that way |
| Waterproof | No water inside after 30 min at 1 m, the usual IPX7 condition | Immersion with indicator paper, before **and** after a wear test |
| Safe | No mains in the product; safe charging; no small part can come loose in the mouth | Checks listed below |
| Repairable | Cell and cartridge replaced with a screwdriver and no glue | Do it |

Out of scope for v1: building cartridge B, Oral-B iO, a phone app, certification.

## Architecture

```text
  head | boot | TOP PLUG + CARTRIDGE | chassis: PCB beside cell | BOTTOM PLUG
       |      | motor, shaft, seal   | 14500 LiFePO4            | charging coil
       |<--------- plastic tube, 25 mm outside, 21 mm inside ---------->|
                                                                 [ Qi pad ]  
```

The CAD gives 163.3 mm for the tube with both ends. With cartridge A it is 176.3 mm to the top of the neck and about 215 mm to the tip of the shaft. **These are for the dropped version.** With the display, the closed handle is 172.8 mm, or 187.8 mm with the neck.

## Decisions

### D1. Heads: swappable cartridges, Oral-B classic first

| Cartridge | Heads | Drive | Status |
|---|---|---|---|
| **A** | Oral-B classic round heads and compatibles | DC motor turning a crank that rocks the shaft | **v1, main** |
| B | Sonicare click-on type and compatibles | Bought sonic motor with a Sonicare-type shaft end added | Next; reserve the interface now |
| C and later | Oral-B iO, other sonic brands | iO needs a straight-line drive. The others need their shafts measured | Not designed |

- **Why cartridges:** the groups need different motion, not only a different shape. The cartridge swaps both together, with the seal.
- **Cartridge interface:** same plug diameter, same O-rings, two motor contacts and one ID resistor so the firmware picks the right drive and refuses an unknown cartridge. **On the new board the resistor sits on the board and the motor is soldered,** so the firmware can no longer tell which cartridge is fitted. Whoever changes the drive must change the resistor too. The motor of cartridge A hangs below the plug, so reserve the space under it.
- **Head seat:** an Oral-B classic head needs two things from the handle: a D-shaped shaft that oscillates, and a **fixed, keyed neck** that stops the head's sleeve from turning. Neither has been measured. See [head interface](03-head-interface.md#oral-b-classic-values-for-cad).
- **Rejected:** one shaft with printed adapters for everything. It would let a head attach but not move properly, and adds a part that could detach in the mouth.

<a name="d2-drive-for-cartridge-a-motor-crank-and-rocker-no-gears"></a>

### D2. Drive for cartridge A: motor, gears, crank and rocker

#### Motor and gears

**Changed on 2026-12-26.** Arnau chose a common **130 toy motor**, because it is easy to find and replace. It turns too fast for the crank, so it gets one pair of gears. **All figures are simulated or calculated. Nothing has been built or measured.** The draft drawing is in [PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11).

| Item | Value |
|---|---|
| Motor | [About 15,000 rpm at 3 V](10-first-order.md#4-amazones-the-motor-and-its-gear) with no load; 13,000 to 17,000 is usable |
| Pinion | 9 teeth, module 0.5, bought, cut to 3 mm long, pressed on the 2 mm motor shaft |
| Ring gear | 22 inner teeth, printed in Tough 1500 |
| Gear shaft | Hardened steel pin, 2 x 14 mm, in two MR52ZZ ball bearings. It carries the ring gear and the crank. A third MR52ZZ runs on the crank pin |
| Ratio | 2.44 to 1. The crank still turns 4,200 rpm for 70 swings a second, and the motor about 10,300 |
| Distance between the two shafts | 3.25 mm |

| Simulated at 70 swings a second | Older FF-180SH-2290, no gears | 130 with gears |
|---|---:|---:|
| Motor current: in the air / normal / pressing hard | 0.19 / 0.34 / 0.64 A | 0.30 / 0.46 / 0.75 A |
| Voltage needed: normal / pressing hard | 2.64 / 3.27 V | 2.61 / 3.06 V |
| Current from the cell, normal brushing | 0.28 A | 0.38 A |
| Current when jammed, 3.2 V cell | 1.6 A | about 2.1 A |

- **Without gears it does not work.** A 130 slow enough for the crank is too weak: a 6,200 rpm one falls to about 27 swings a second when you press hard. A faster one takes about 1.3 A.
- **Teeth.** The ring's tooth spaces are cut to the path of the pinion, plus 0.12 mm on each side. In the calculation they turn freely with the shafts 0.1 mm closer or further apart. That assumes standard pinion teeth, so print a test ring for the real ones.
- **Motors differ.** With fixed firmware values, a 13,000 rpm motor brushes at about 55 swings a second and a 17,000 rpm one at about 78. A new motor needs a speed check or a calibration.
- **Sudden jams push about twice as hard** as with the older motor, because the fast rotor stores more energy. If the brush stops dead, we calculate 110 to 200 N on the crank pin. Normal brushing gives 2 to 3 N.
- **The pinion is the part that gives way.** It is pressed on and never glued, so that it can slip on the motor shaft. It should slip between 10 and 25 N mm. The motor makes about 3.6 N mm at most. That brings a jam down to about 60 to 70 N in most positions, and 135 N in the worst. This is still more than the small bearings are rated for, about 50 N, so a hard jam can dent them.
- **Test the grip:** clamp a 50 mm arm to the pinion and hold the shaft. It should hold 20 g at the arm's end and slip before 50 g. A new pinion may grip harder, and then its teeth may break first. If so, open the hole a little with a 2.0 mm drill, turned by hand.
- **Still open:** wear and noise of the gears, and how long a cheap motor's brushes last. We found no figures.

#### Crank and rocker

**Changing.** To meet the home-build goal, the bench rig now uses a **slotted rocker**: a small ball bearing on the crank pin runs in a slot in a printed rocker on the brush shaft. The crank throw is 2.27 mm, which gives the same 49 degrees of swing. Crank and rocker are printed and glued on. In [simulation](../simulation/drive#how-this-drive-was-chosen) it needs the least current, 0.55 A under hard pressing, but it may knock.

The draft handle in [PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11) uses the slotted rocker too. It still has to pass the [rig test](../hardware/first-print.md#3-bench-rig). The linkage below is the older design.

```text
  crank shaft ---- crank pin ---- link ---- rocker arm on the output shaft
  turns 4,200 rpm  throw 1.6 mm   4.8 mm    3.93 mm, swings 49 degrees in total
```

One turn of the crank gives one full oscillation, so 63 to 73 Hz needs 3,800 to 4,400 rpm there. **The table and notes below were written for the older motor,** which turned the crank directly.

| Item | Starting value | Notes |
|---|---:|---|
| Motor, older | FF-180SH-2290, plain 2 mm shaft | Replaced by the [130 motor](#motor-and-gears). We still [make the crank](../hardware/first-print.md#make-the-crank) |
| Crank speed, no load | about 6,100 rpm at 3 V | The 130 motor's 15,000 rpm divided by 2.44. The older motor gave about 6,200 |
| Motor axis to output shaft axis | 5.5 mm | Puts the shaft off-centre in the nose |
| Crank throw `crank_r` | 1.6 mm | For the linkage. The slotted rocker uses 2.27 mm |
| Rocker arm `rocker_r` | 3.93 mm | About 2.5 times the throw gives 49 degrees. Shorter gives more |
| Link, centre to centre | 4.8 mm | 2 mm steel pins |
| Shaft bearings | four MR63ZZ ball bearings | 3 x 6 x 2.5 mm, in two pairs. Stainless for a brush in use |
| Output shaft | 3.0 mm stainless rod | At the top of the estimated range, so the tip can be filed down to fit. It cannot be made larger |

- **Calculated:** total swing 49 degrees, worst transmission angle 52 degrees, and forward and return strokes within 8% of equal time. The [simulation compared several drives](../simulation/drive#how-this-drive-was-chosen) and recommended these sizes.
- **Why 50 degrees:** Braun reports 42 to 60 degrees **at the brush**. The angle at the handle shaft of current models is unknown, so the rocker length must stay a named parameter.
- **Why the older design had no gears:** its motor was slow enough. An [independent teardown](https://pallavaggarwal.in/2024/01/17/teardown-electric-toothbrush-oral-b/) of a battery Oral-B shows a 180-size motor with a narrow lever mechanism directly in front of it and no gear visible, though the housing hides part of it.
- **Precedent:** Braun's [US5311633A](https://patents.google.com/patent/US5311633A/en) describes the same crank, link and rocker, with a gear stage before it and the crank supported at both ends.
- **Print or buy:** the linkage would need its crank, link and rocker in metal, because the link's hole wears and a jam could break the rocker. Few people can make those at home, which is why the slotted rocker is tried first. It has no plastic hole that rubs. Buy the pin, the rod for the shaft and the ball bearings.
- **Simulated current, older motor with the linkage:** about 0.34 A in normal brushing and 0.65 A when pressing hard. Friction and other inputs are assumed, so [measure it on the rig](../hardware/first-print.md#3-bench-rig). The simple calculation, without seal and bearing friction, is the [drive check](../hardware/mechanical/drive-check.md).
- **Better than before:** the crank now has its own shaft and bearings, so the motor's bearing no longer takes its side load.
- **Fallback, for a first test only:** the drive unit from a dead Oral-B handle, as [ArsonBrush](https://github.com/Smartlinuxcoder/arsonbrush) does.
- **Rejected:** ready-made N20 gearmotors, because every one we found is far too slow; the 3 V FK-180SH-3240, because it draws 1.5 A at its rated load.

**Cartridge B** keeps the earlier plan: a 16 mm, 3.7 V sonic motor from $5, driven at 220 to 360 Hz, with firmware finding the best frequency from motor current. The same H-bridge runs both.

### D3. Cell: one replaceable 14500 LiFePO4, 3.2 V, about 600 mAh

- **Why:** more tolerant chemistry than ordinary Li-ion. It can still vent if abused.
- **Button-top cells only.** The guard ring that blocks a reversed cell also stops a flat-top cell from making contact.
- Its voltage suits the motor driver and charger directly. The controller, display and touch chip run from a 3.3 V supply.
- **Safer mix-up:** if someone fits an ordinary Li-ion 14500, a 3.6 V charger only undercharges it. In the reverse design, a 4.2 V charger would overcharge a LiFePO4 cell. All parts on the battery rail must therefore tolerate 4.2 V.
- **Enough voltage for cartridge A:** at 70 Hz the motor should need about 2.6 V of the 3.2 V available in normal brushing, and 3.1 V when you press hard.
- **Runtime, cartridge A:** about 75 minutes, or 35 two-minute sessions, from the 480 mAh that the cell guarantees. This counts only the motor, at a simulated 0.38 A from the cell, so expect a little less. The older motor would give about 100 minutes.
- **Runtime, cartridge B:** about 80 minutes at 370 mA. Its drive fundamental is a calculated 91% of the motor's rated 3.7 V condition.
- **Rejected:** Li-ion 14500 (easier to buy, more power, less tolerant; the fallback if D2 is too weak); NiMH AA (very safe, but needs a boost converter); built-in pouch cell (not replaceable).

### D4. Charging: wireless, on a bought Qi pad

- **Why:** nothing passes through the wall, and no exposed metal corrodes or shorts.
- Handle: receiver coil, then a CN3058E LiFePO4 charger set to about 200 mA. Expect three to four hours.
- **No dock of our own.** Arnau dropped it on 2026-12-25. A bought Qi pad with a small printed stand replaces it. Any pad is the aim, but [none has been tried yet](05-bill-of-materials.md#qi-pads-and-the-receiver-coil). Run it from a certified USB supply. **We do not design anything connected to mains.**
- The motor is locked out while charging. A thermistor on the cell stops charging outside about 3 to 41 °C.
- The charger's limits should keep the cell below 45 °C without the controller, by calculation. In the cold they can be about 1 °C too low, so the firmware should refuse to charge below 5 °C. There is only [one thermistor on the cell](04-safety-and-waterproofing.md#one-thermistor-on-the-cell). The controller must also be able to switch off the charger's input, and does so after 5 hours. It must never stop charging by pulling the charger's TEMP pin low.
- The receiver output must stay below the charger's 6.5 V absolute limit.
- **Rejected:** USB-C port under a flap (depends on the user closing it, and may be plugged in wet); pogo contacts (cheaper and the fallback, but corrode); Oral-B or Sonicare chargers (undocumented and mains-powered).

### D5. Sealing: smooth tube, printed plugs, rubber boot

**Changed on 2026-12-25:** Arnau chose a housing printed in resin instead of the bought tube. The new body is being drawn. The wall, plug and O-ring notes below still describe the tube. In the new body, the front plug takes two 23 x 1.5 mm O-rings, squeezed 20%. Every printed body must pass the [immersion test](04-safety-and-waterproofing.md#stage-1-parts-alone-no-cell) before any electronics go in.

| Leak path | Solution |
|---|---|
| Wall | Extruded polycarbonate or acrylic tube, not a printed wall. Polycarbonate preferred for drops |
| Both ends | Printed plug with two 18 x 1.5 mm O-rings against the smooth bore. Starting groove diameter 18.6 mm: 20% squeeze, 3% stretch |
| Shaft | Silicone boot clamped to both the shaft and the plug, with at least 8 mm of free sleeve, 0.8 mm wall. At ±25 degrees the shaft surface moves about 0.65 mm each way, so the sleeve twists by about 8% strain and nothing slides |
| Shaft, backup | An inner greased O-ring or lip seal, which does slide, behind the boot. The space between them is closed, because a drain would let water past the boot |
| Joystick | None. A magnet in the flexible nub is read through the wall by a 3-axis magnetic sensor |
| Plug screws | Radial M2 screws, placed **outside** the O-rings |

- The boot now twists four times further than in v0.1. Its fatigue life is unknown, so test the boot alone first: at 70 Hz, one year of use is about 6 million cycles.
- Print plugs upright so the grooves are round, then coat or smooth the sealing faces. PETG or ASA; not PLA.
- If 25 x 21 mm tube is hard to find, change the tube parameter in the CAD. A fully printed and coated tube is the fallback and must pass the same immersion test.
- The charging stand has a drain and does not hold water around the brush.
- **Gas release:** a waterproof membrane vent in the tail is required. It equalises pressure, but it is not proven to relieve a failing cell, so **no prototype is charged unattended**.
- The shaft needs a shoulder or cross-pin so it cannot be pulled out of the plug. The glued collar on the bench rig is not enough by itself. See the [safety plan](04-safety-and-waterproofing.md).

### D6. Electronics

| Function | Part | Reason |
|---|---|---|
| Controller | ESP8684H4X (ESP32-C2) | $1.41; Bluetooth, and enough memory for the display |
| 3.3 V supply | TPS63900 | $1.00; draws 75 nA by itself |
| Display | 1.3 inch OLED module, 64 x 128, SH1107 | [Why this one](11-display-version-parts.md#display) |
| Force, planned | NAU7802 with a glued strain gauge | $1.95; it measures how hard you press |
| Motor driver | HR8833, both halves in parallel | $0.36; limits the current at 1.3 to 2.0 A by itself. The 130 motor's calculated stall current is about 2.1 A, so ramp up slowly and stop quickly on a stall |
| Charger | CN3058E | $0.24; made for LiFePO4, 3.6 V |
| Cell protection | HY2112 family with FS8205A | About $0.18; **use suffix BB, or CB; never HB**, which can trip below the charger's maximum. [Why](04-safety-and-waterproofing.md#cell-and-charging) |
| Fuse | Resettable, about 1.5 A hold | Beside the cell contact, in case the protection fails |
| Joystick | TMAG5273A1 magnetic sensor, read through the wall | $3.39. It also gives the board's temperature |
| Temperature | 10k NTC on the cell | $0.02 |

- Board: 15 x 71.5 mm on 2 layers, parts on one side. Most parts stay under 2 mm. The two cable plugs are 2.95 mm high, and J6 has only about 0.3 mm to the tube wall. Beside a 14.5 mm cell in a 21 mm bore, the space is 17.4 mm wide at the board's top face and 13.8 mm wide 2 mm above it, so keep tall parts near the centre line.
- Put insulating film between the cell and the board.
- Fit a 100 nF capacitor across cartridge A's motor terminals, inside the cartridge. Brushed motors are electrically noisy.
- Add test pads for programming, a cartridge ID input and a motor current shunt.

### D7. Firmware behaviour

- Press to start with a soft ramp. Pause every 30 s, stop at 2 min.
- Independent watchdog and a hard 3 min limit.
- Stop on low cell, overcurrent, overtemperature, unknown cartridge or charger present.
- Cartridge A: run one way only, 20 to 50 kHz PWM, target 70 Hz. Correct the duty for cell voltage and motor current. No frequency sweep.
- Cartridge A stall: if current stays near its limit for more than about 0.3 s, stop. The user is pressing too hard or the head is jammed.
- Cartridge B: sweep 220 to 360 Hz at start and settle on the best frequency. This method is unproven.
- When you press too hard, [the motor dips twice and the screen blinks](11-display-version-parts.md#strain-gauge). The strain gauge decides this, not the motor load.

## Safety rules

1. Only commercial brush heads enter the mouth. No printed part goes past the head's collar.
2. The head must pass the pull test on every cartridge and adapter. A loose head is a choking hazard.
3. No mains, and no exposed live contact on the handle.
4. All prototype charging is supervised, on a non-flammable surface. The first charge is done with the tube open, and the closed handle is charged only with the vent fitted.
5. No one uses a prototype in the mouth until immersion, pull, temperature and drop checks pass.
6. No claim of IPX7 or IEC compliance without testing to the standard.

## Parts and cost

The priced list, with shops that deliver to Spain, is the [bill of materials](05-bill-of-materials.md). It is the only place prices are kept.

Parts for one brush come to €63.05 with VAT, or about $56 without. **That misses the $25 goal.** The list shows [options](05-bill-of-materials.md#ways-to-lower-the-cost) that could bring it to about $54. A first build costs much more, because many parts come in packs.

## Main risks

| Risk | Effect | Response |
|---|---|---|
| Our shaft or neck does not fit Oral-B classic heads (**likely at first**) | v1 loses its main feature | Measure a real handle or head; print gauge pins; file the tip to fit; keep dimensions as CAD parameters |
| **Gear teeth strip or wear, or the gears whine** | No brushing, or a loud brush | The pinion is meant to slip on its shaft in a jam. Jam and wear tests on the bench rig first; the pinion is cheap to replace |
| Crank, link or bearings wear, rust, rattle or get loud | Short life, weak brushing | Bench run of 10 hours before use; metal or acetal parts; outer crank support |
| The motor barely fits: 20.2 mm in a 21 mm bore | Cannot assemble, or rubs | Measure motor and tube first; no printed wall around its wide side; larger tube if needed |
| The rocker or shaft comes loose | Weak brushing, or a loose head | Pin or flat on the shaft, not friction alone; a shoulder inside the plug so the shaft cannot pull out |
| Boot leaks, tires or stiffens the drive | Water damage or weak brushing | Test the boot alone, first |
| 3.2 V drive is too weak | Poor cleaning | Compare against a commercial brush; fall back to Li-ion |
| Coil heating next to the cell | Cell damage | 200 mA limit, thermistor, spacing; measure on the bench |
| Joystick misreads near the motor | Unwanted start or stop | Keep the sensor away from the motor's magnet; filter while running; test it on the bench |

## Next stages

**CAD (SolidCraft):** make tube, O-ring, motor, cell and shaft sizes named parameters. Start with the top plug, boot and shaft, then chassis, bottom plug and the stand for the Qi pad. Build cartridge A to the D2 table, with the provisional Oral-B values in [head interface](03-head-interface.md) as parameters. Print the shaft tip and neck as gauges first; cut no metal to those values. The motor no longer fits inside the plug, so it needs its own cradle below it.

**PCB (KiCad or Kelvin):** handle board first, to the outline in D6. There is no dock board any more. Starting resistor values and the protection suffix are in the [safety plan](04-safety-and-waterproofing.md#cell-and-charging).

**Bench, once parts exist:** head fit, then crank mechanism, then boot and immersion, then drive strength, then charging temperature. The [test plan](04-safety-and-waterproofing.md#test-plan) gives methods and pass limits.

## For Arnau to decide

These do not block CAD or PCB work:

1. **Measurements.** Do you own an Oral-B classic handle or head? Calliper readings of its [shaft and neck](03-head-interface.md#calliper-list) would remove the biggest unknown.
2. **Licence.** The suggestion is CERN-OHL-S for hardware and MIT for firmware. Until one is chosen, do not copy files from the projects reviewed; their licences conflict or are missing.
