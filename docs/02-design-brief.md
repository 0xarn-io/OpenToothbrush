# Design brief, v0.2

Status: proposal for the first prototype. Nothing has been built or tested.

**Changed in v0.2:** the Oral-B classic round head is now the main head and the first cartridge. Other brands follow through further cartridges. The cartridge letters have swapped: **A is now Oral-B classic, B is Sonicare-type.**

Evidence is in the [research summary](01-research-summary.md). Shaft dimensions and head motion are in [head interface](03-head-interface.md). Hazards, standards and tests are in the [safety plan](04-safety-and-waterproofing.md).

## The product in one paragraph

A repairable electric toothbrush handle made from a plastic tube, two printed plugs and a printed chassis. The motor, shaft and seal form a **cartridge** that can be swapped. The first cartridge drives Oral-B classic round heads. A second one drives Sonicare-type heads in the same handle with the same electronics, and more can follow. It charges wirelessly from a 5 V USB dock, so the handle has no charging port and no button hole. Target parts cost is about $25.

## Goals and how we will judge them

| Goal | Requirement for v1 | Check |
|---|---|---|
| Oral-B classic heads first | A genuine Oral-B classic head and at least two third-party copies fit, stay on and oscillate | Fit test; hold 20 N axial pull (provisional figure); 63 to 73 Hz under load |
| Other brands | The cartridge interface accepts a Sonicare-type drive without changing the handle | Fit a dummy cartridge B; build it next |
| Cheap | Parts at or below $25 for one unit, without head, tools or shipping | Priced list |
| Easy to print | FDM, 0.4 mm nozzle, 180 mm bed, no supports on sealing faces | Print it |
| Waterproof | No water inside after 30 min at 1 m, the usual IPX7 condition | Immersion with indicator paper, before **and** after a wear test |
| Safe | No mains in the product; safe charging; no small part can come loose in the mouth | Checks listed below |
| Repairable | Cell and cartridge replaced with a screwdriver and no glue | Do it |

Out of scope for v1: building cartridge B, Oral-B iO, apps, wireless data, displays, certification.

## Architecture

```text
  head | boot | TOP PLUG + CARTRIDGE | chassis: PCB beside cell | BOTTOM PLUG
       |      | motor, shaft, seal   | 14500 LiFePO4            | charging coil
       |<--------- plastic tube, 25 mm outside, 21 mm inside ---------->|
                                                                 [ USB dock ]
```

Estimated body length is 138 mm: boot and nose 14, crank mechanism 16, motor 32, wiring 6, cell and contacts 56, coil and cap 14. The head neck and shaft stick out beyond that.

## Decisions

### D1. Heads: swappable cartridges, Oral-B classic first

| Cartridge | Heads | Drive | Status |
|---|---|---|---|
| **A** | Oral-B classic round heads and compatibles | DC motor turning a crank that rocks the shaft | **v1, main** |
| B | Sonicare click-on type and compatibles | Bought sonic motor with a Sonicare-type shaft end added | Next; reserve the interface now |
| C and later | Oral-B iO, other sonic brands | iO needs a straight-line drive. The others need their shafts measured | Not designed |

- **Why cartridges:** the groups need different motion, not only a different shape. The cartridge swaps both together, with the seal.
- **Cartridge interface:** same plug diameter, same O-rings, two motor contacts and one ID resistor so the firmware picks the right drive and refuses an unknown cartridge. The motor of cartridge A hangs below the plug, so reserve the space under it.
- **Head seat:** an Oral-B classic head needs two things from the handle: a D-shaped shaft that oscillates, and a **fixed, keyed neck** that stops the head's sleeve from turning. Neither has been measured. See [head interface](03-head-interface.md#oral-b-classic-values-for-cad).
- **Rejected:** one shaft with printed adapters for everything. It would let a head attach but not move properly, and adds a part that could detach in the mouth.

### D2. Drive for cartridge A: motor, crank and rocker, no gears

```text
  motor shaft ---- crank pin ---- link ---- rocker arm on the output shaft
  turns 4,200 rpm  throw 1.2 mm   5.5 mm    3.0 mm, swings 50 degrees in total
```

One motor turn gives one full oscillation, so 63 to 73 Hz needs only 3,800 to 4,400 rpm.

| Item | Starting value | Notes |
|---|---:|---|
| Motor | [FF-180SH-2282](https://lampatronics.com/product/dc-motor-ff-180sh-2282-2-4-4-5vdc-9300rpm-with-swing-arm-for-electric-toothbrush-electric-hair-clipper-electric-shaver) | Body 20.2 x 15.3 x 31.6 mm. Sold for toothbrushes with a brass crank already on its shaft |
| Motor speed, no load | 6,300 rpm at 3 V | Seller's figure. About 6,700 rpm at 3.2 V by scaling, so there is margin under load |
| Motor axis to output shaft axis | 5.5 mm | Puts the shaft off-centre in the nose |
| Crank throw `crank_r` | 1.2 mm | **The bought crank's throw is not stated.** Measure it, then set the rocker |
| Rocker arm `rocker_r` | 3.0 mm | About 2.5 times the throw gives 50 degrees. Shorter gives more |
| Link, centre to centre | 5.5 mm | 2 mm steel pins |
| Output shaft | 3.0 mm stainless rod | At the top of the estimated range, so the tip can be filed down to fit. It cannot be made larger |

- **Calculated:** total swing 49 degrees, worst transmission angle 51 degrees, and forward and return strokes within 8% of equal time. A 1.45 mm throw gives 60 degrees with everything else unchanged.
- **Why 50 degrees:** Braun reports 42 to 60 degrees **at the brush**. The angle at the handle shaft of current models is unknown, so the rocker length must stay a named parameter.
- **Why no gears:** the usual reason for gears is a motor that is too fast. This one is slow enough. An [independent teardown](https://pallavaggarwal.in/2024/01/17/teardown-electric-toothbrush-oral-b/) of a battery Oral-B shows a 180-size motor with a narrow lever mechanism directly in front of it and no gear visible, though the housing hides part of it.
- **Precedent:** Braun's [US5311633A](https://patents.google.com/patent/US5311633A/en) describes the same crank, link and rocker, with a gear stage before it and the crank supported at both ends.
- **Print or buy:** print the bracket and the first link and rocker. Buy the pins, the shaft and two plain bushes. If printed parts wear, cut the link and rocker from acetal or brass.
- **Main weakness:** the crank hangs on the end of the motor shaft, so the motor's own bearing takes the side load. If it wears or rattles, add an outer support for the crank pin.
- **Fallbacks, in order:** a gear stage of about 2:1 with a separate crank spindle, as in the patent; or, for a first test only, the drive unit from a dead Oral-B handle, as [ArsonBrush](https://github.com/Smartlinuxcoder/arsonbrush) does.
- **Rejected:** ready-made N20 gearmotors, because every one we found is far too slow; the 3 V FK-180SH-3240, because it draws 1.5 A at its rated load.

**Cartridge B** keeps the earlier plan: a 16 mm, 3.7 V sonic motor from $5, driven at 220 to 360 Hz, with firmware finding the best frequency from motor current. The same H-bridge runs both.

### D3. Cell: one replaceable 14500 LiFePO4, 3.2 V, about 600 mAh

- **Why:** more tolerant chemistry than ordinary Li-ion. It can still vent if abused.
- **Button-top cells only.** The guard ring that blocks a reversed cell also stops a flat-top cell from making contact.
- Its voltage suits the chosen chips directly, so no regulator is needed.
- **Safer mix-up:** if someone fits an ordinary Li-ion 14500, a 3.6 V charger only undercharges it. In the reverse design, a 4.2 V charger would overcharge a LiFePO4 cell. All parts on the battery rail must therefore tolerate 4.2 V.
- **Enough voltage for cartridge A:** at 70 Hz the motor should need roughly 2.5 V of the 3.2 V available.
- **Runtime, cartridge A:** about 60 to 100 minutes, or 30 to 50 two-minute sessions. This assumes 0.3 to 0.5 A average and 85% usable capacity. The current is a calculation, not a measurement.
- **Runtime, cartridge B:** about 80 minutes at 370 mA. Its drive fundamental is a calculated 91% of the motor's rated 3.7 V condition.
- **Rejected:** Li-ion 14500 (easier to buy, more power, less tolerant; the fallback if D2 is too weak); NiMH AA (very safe, but needs a boost converter); built-in pouch cell (not replaceable).

### D4. Charging: wireless, 5 V dock

- **Why:** nothing passes through the wall, and no exposed metal corrodes or shorts.
- Handle: receiver coil, then a CN3058E LiFePO4 charger set to about 200 mA. Expect three to four hours.
- Dock: USB-C input and a potted transmitter, run from any certified USB supply. **We do not design anything connected to mains.**
- The motor is locked out while charging. A thermistor on the cell stops charging outside about 3 to 42 °C.
- The controller also reads the thermistor, because the charger ignores a shorted one. It must be able to switch off the charger's input, and does so after 5 hours. It must never stop charging by pulling the charger's TEMP pin low.
- The receiver output must stay below the charger's 6.5 V absolute limit. The dock needs a thermal cut-out.
- **Rejected:** USB-C port under a flap (depends on the user closing it, and may be plugged in wet); pogo contacts (cheaper and the fallback, but corrode); Oral-B or Sonicare chargers (undocumented and mains-powered).

### D5. Sealing: smooth tube, printed plugs, rubber boot

| Leak path | Solution |
|---|---|
| Wall | Extruded polycarbonate or acrylic tube, not a printed wall. Polycarbonate preferred for drops |
| Both ends | Printed plug with two 18 x 1.5 mm O-rings against the smooth bore. Starting groove diameter 18.6 mm: 20% squeeze, 3% stretch |
| Shaft | Silicone boot clamped to both the shaft and the plug, with at least 8 mm of free sleeve, 0.8 mm wall. At ±25 degrees the shaft surface moves about 0.65 mm each way, so the sleeve twists by about 8% strain and nothing slides |
| Shaft, backup | An inner greased O-ring or lip seal, which does slide, and a drain gap between the two seals |
| Button | None. A magnet in the outer grip is read through the wall by a Hall sensor |
| Plug screws | Radial M2 screws, placed **outside** the O-rings |

- The boot now twists four times further than in v0.1. Its fatigue life is unknown, so test the boot alone first: at 70 Hz, one year of use is about 6 million cycles.
- Print plugs upright so the grooves are round, then coat or smooth the sealing faces. PETG or ASA; not PLA.
- If 25 x 21 mm tube is hard to find, change the tube parameter in the CAD. A fully printed and coated tube is the fallback and must pass the same immersion test.
- The dock has a drain and does not hold water around the shaft.
- **Gas release:** a waterproof membrane vent in the tail is required. It equalises pressure, but it is not proven to relieve a failing cell, so **no prototype is charged unattended**.
- The shaft needs a shoulder or cross-pin so it cannot be pulled out of the plug.

### D6. Electronics

| Function | Part | Reason |
|---|---|---|
| Controller | PY32F002A, TSSOP-20 | $0.21; 1.7 to 5.5 V, so it runs from the cell |
| Motor driver | DRV8837 | $0.25; 1.8 A; logic from 1.8 V; 120 nA sleep. Cartridge A's calculated stall current is about 2 A, so ramp the PWM up and stop quickly on a stall |
| Charger | CN3058E | $0.24; made for LiFePO4, 3.6 V |
| Cell protection | HY2112 family with FS8205A | About $0.18; **use suffix BB, or CB; never HB**, which can trip below the charger's maximum. [Why](04-safety-and-waterproofing.md#cell-and-charging) |
| Fuse | Resettable, about 1.5 A hold | Beside the cell contact, in case the protection fails |
| Button | UHE4913 Hall switch or similar | $0.08; about 3 uA |
| Temperature | 10k NTC on the cell | $0.02 |
| Status | One two-colour LED through the clear tube | |

- Board: up to 16 x 50 mm, parts on one side, 2 mm maximum height. Beside a 14.5 mm cell in a 21 mm bore, the space is 17.4 mm wide at the board's top face and 13.8 mm wide 2 mm above it, so keep tall parts near the centre line.
- Put insulating film between the cell and the board.
- Fit a 100 nF capacitor across cartridge A's motor terminals, inside the cartridge. Brushed motors are electrically noisy.
- Add test pads for programming, a cartridge ID input, a motor current shunt and a footprint for a tactile switch in case the Hall button misreads near the motor.
- **Alternatives:** ATtiny1616 (easier tools, about $1.05); ESP32 (radio we do not need).

### D7. Firmware behaviour

- Press to start with a soft ramp. Pause every 30 s, stop at 2 min.
- Independent watchdog and a hard 3 min limit.
- Stop on low cell, overcurrent, overtemperature, unknown cartridge or charger present.
- Cartridge A: run one way only, 20 to 50 kHz PWM, target 70 Hz. Correct the duty for cell voltage and motor current. No frequency sweep.
- Cartridge A stall: if current stays near its limit for more than about 0.3 s, stop. The user is pressing too hard or the head is jammed.
- Cartridge B: sweep 220 to 360 Hz at start and settle on the best frequency. This method is unproven.
- A rise in motor load may be usable as an "easing off" warning. Oral-B warns above 2.4 N, about 250 g. Treat as an experiment.

## Safety rules

1. Only commercial brush heads enter the mouth. No printed part goes past the head's collar.
2. The head must pass the pull test on every cartridge and adapter. A loose head is a choking hazard.
3. No mains, and no exposed live contact on the handle.
4. All prototype charging is supervised, on a non-flammable surface. The first charge is done with the tube open, and the closed handle is charged only with the vent fitted.
5. No one uses a prototype in the mouth until immersion, pull, temperature and drop checks pass.
6. No claim of IPX7 or IEC compliance without testing to the standard.

## Rough parts list, one unit

"Listed" prices were read on 2026-12-25 from the linked motor page or a JLCPCB parts search. The rest are estimates.

| Item | USD | Basis |
|---|---:|---|
| Motor with brass crank, FF-180SH-2282 | 7.00 | [Listed](https://es.aliexpress.com/item/1005006113128843.html) at €6.09 with tax; rounded up in dollars |
| Shaft rod, pins, bushes, link and rocker | 3.00 | Estimate |
| 14500 LiFePO4 cell | 4.00 | Estimate; listings we saw ran from about 3 to well over 10 |
| Wireless coil pair and dock electronics | 4.00 | Estimate |
| Chips and thermistor from D6 | 0.98 | Listed |
| Passives, LED, connectors | 0.40 | Estimate |
| Board, one of five | 1.00 | Estimate |
| Tube | 2.00 | Estimate |
| O-rings | 0.40 | Estimate |
| Silicone for boot | 0.50 | Estimate |
| Screws, magnet, contacts | 0.50 | Estimate |
| Filament | 1.00 | Estimate |
| Membrane vent, fuse, insulating film | 0.70 | Estimate |
| **Total** | **25.48** | Excludes shipping, minimum orders, assembly, USB supply and head |

This is about $5 more than v0.1 and **just over the $25 goal**. The motor is the first place to save: similar 180-size motors without a crank are listed at $2 to $5, but then we must make the crank.

A first build will cost more, because boards and tube come in minimum quantities.

## Main risks

| Risk | Effect | Response |
|---|---|---|
| Our shaft or neck does not fit Oral-B classic heads (**likely at first**) | v1 loses its main feature | Measure a real handle or head; print gauge pins; file the tip to fit; keep dimensions as CAD parameters |
| Crank, link or bushes wear, rattle or get loud | Short life, weak brushing | Bench run of 10 hours before use; metal or acetal parts; outer crank support |
| The motor barely fits: 20.2 mm in a 21 mm bore | Cannot assemble, or rubs | Measure motor and tube first; no printed wall around its wide side; larger tube if needed |
| The rocker or shaft comes loose | Weak brushing, or a loose head | Pin or flat on the shaft, not friction alone; a shoulder inside the plug so the shaft cannot pull out |
| Boot leaks, tires or stiffens the drive | Water damage or weak brushing | Test the boot alone, first |
| 3.2 V drive is too weak | Poor cleaning | Compare against a commercial brush; fall back to Li-ion |
| Coil heating next to the cell | Cell damage | 200 mA limit, thermistor, spacing; measure on the bench |
| Hall button misreads near the motor | Unwanted start or stop | Filter while running; tactile switch footprint |

## Next stages

**CAD (SolidCraft):** make tube, O-ring, motor, cell and shaft sizes named parameters. Start with the top plug, boot and shaft, then chassis, bottom plug and dock. Build cartridge A to the D2 table, with the provisional Oral-B values in [head interface](03-head-interface.md) as parameters. Print the shaft tip and neck as gauges first; cut no metal to those values. The motor no longer fits inside the plug, so it needs its own cradle below it.

**PCB (KiCad or Kelvin):** handle board first, to the outline in D6, then the dock. Starting resistor values and the protection suffix are in the [safety plan](04-safety-and-waterproofing.md#cell-and-charging).

**Bench, once parts exist:** head fit, then crank mechanism, then boot and immersion, then drive strength, then charging temperature. The [test plan](04-safety-and-waterproofing.md#test-plan) gives methods and pass limits.

## For Arnau to decide

These do not block CAD or PCB work:

1. **Measurements.** Do you own an Oral-B classic handle or head? Calliper readings of its [shaft and neck](03-head-interface.md#calliper-list) would remove the biggest unknown.
2. **Licence.** The suggestion is CERN-OHL-S for hardware and MIT for firmware. Until one is chosen, do not copy files from the projects reviewed; their licences conflict or are missing.
