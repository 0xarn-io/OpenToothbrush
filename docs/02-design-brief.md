# Design brief, v0.1

Status: proposal for the first prototype. Nothing has been built or tested.
Evidence is in the [research summary](01-research-summary.md). Shaft dimensions and head motion are in [head interface](03-head-interface.md).

## The product in one paragraph

A repairable sonic toothbrush handle made from a plastic tube, two printed plugs and a printed chassis. The motor, shaft and seal form a **cartridge** that can be swapped. The first cartridge drives Sonicare-type heads. A later one drives Oral-B round heads in the same handle with the same electronics. It charges wirelessly from a 5 V USB dock, so the handle has no charging port and no button hole. Target parts cost is about $21.

## Goals and how we will judge them

| Goal | Requirement for v1 | Check |
|---|---|---|
| Multi-vendor heads | Sonicare-type heads from at least three makers fit and stay on | Fit test; hold 20 N axial pull (provisional figure) |
| Cheap | Parts at or below $25 for one unit, without head, tools or shipping | Priced list |
| Easy to print | FDM, 0.4 mm nozzle, 180 mm bed, no supports on sealing faces | Print it |
| Waterproof | No water inside after 30 min at 1 m, the usual IPX7 condition | Immersion with indicator paper, before **and** after a wear test |
| Safe | No mains in the product; safe charging; no small part can come loose in the mouth | Checks listed below |
| Repairable | Cell and cartridge replaced with a screwdriver and no glue | Do it |

Out of scope for v1: Oral-B iO, apps, wireless data, displays, certification.

## Architecture

```text
  head | boot | TOP PLUG + CARTRIDGE | chassis: PCB beside cell | BOTTOM PLUG
       |      | motor, shaft, seal   | 14500 LiFePO4            | charging coil
       |<--------- plastic tube, 25 mm outside, 21 mm inside ---------->|
                                                                 [ USB dock ]
```

Estimated body length is 130 mm: boot and nose 14, motor 40, wiring 6, cell and contacts 56, coil and cap 14.

## Decisions

### D1. Heads: swappable cartridges, Sonicare-type first

| Cartridge | Heads | Drive | Status |
|---|---|---|---|
| A | Sonicare click-on type and compatibles | Off-the-shelf sonic motor with a Sonicare-type shaft end added | **v1** |
| B | Oral-B round heads, not iO | Small DC gearmotor with a crank | v2; reserve the interface now |

- **Why:** the two groups need different motion, not only a different shape. The cartridge swaps both together, with the seal.
- **Cartridge interface:** same plug diameter, same O-rings, two motor contacts and one ID resistor so the firmware picks the right drive and refuses an unknown cartridge.
- **Rejected:** one shaft with printed adapters for everything. It would let an Oral-B head attach but not clean properly, and adds a part that could detach in the mouth.
- **Shaft end (changed after further research):** the motor's own shaft is probably 4 mm, too big for Sonicare heads. The prototype shortens it and joins a 3 mm steel rod with two flats, using a metal collar inside the sealed cartridge. See [the options](03-head-interface.md#does-the-chosen-motor-fit).
- Other sonic brands are no longer promised; at least one says its heads do not fit Philips.

### D2. Drive: bought sonic motor, H-bridge, frequency tuned in firmware

- 16 mm, 3.7 V sonic motor, from $5. Chosen over a printed gearbox because it has no gears to wear.
- Drive 220 to 360 Hz. At start, sweep and settle on the best frequency for the fitted head, using motor current. This detection method is unproven.
- The same H-bridge can run cartridge B's DC motor.
- **Rejected:** home-wound actuator (hard to repeat); eccentric vibration motor (shakes the handle rather than driving the head).

### D3. Cell: one replaceable 14500 LiFePO4, 3.2 V, about 600 mAh

- **Why:** more tolerant chemistry than ordinary Li-ion. It can still vent if abused.
- Its voltage suits the chosen chips directly, so no regulator is needed.
- **Safer mix-up:** if someone fits an ordinary Li-ion 14500, a 3.6 V charger only undercharges it. In the reverse design, a 4.2 V charger would overcharge a LiFePO4 cell. All parts on the battery rail must therefore tolerate 4.2 V.
- **Cost of the choice:** at 3.2 V and full duty, the calculated drive fundamental is 91% of the motor's rated 3.7 V, 80% duty condition.
- **Runtime:** about 80 minutes, or 40 two-minute sessions, or 20 days at two per day. This assumes 370 mA and 85% usable capacity.
- **Rejected:** Li-ion 14500 (easier to buy, more power, less tolerant; the fallback if D2 is too weak); NiMH AA (very safe, but needs a boost converter); built-in pouch cell (not replaceable).

### D4. Charging: wireless, 5 V dock

- **Why:** nothing passes through the wall, and no exposed metal corrodes or shorts.
- Handle: receiver coil, then a CN3058E LiFePO4 charger set to about 200 mA. Expect three to four hours.
- Dock: USB-C input and a potted transmitter, run from any certified USB supply. **We do not design anything connected to mains.**
- The motor is locked out while charging. A thermistor on the cell stops charging outside the temperature window.
- **Rejected:** USB-C port under a flap (depends on the user closing it, and may be plugged in wet); pogo contacts (cheaper and the fallback, but corrode); Oral-B or Sonicare chargers (undocumented and mains-powered).

### D5. Sealing: smooth tube, printed plugs, rubber boot

| Leak path | Solution |
|---|---|
| Wall | Extruded polycarbonate or acrylic tube, not a printed wall. Polycarbonate preferred for drops |
| Both ends | Printed plug with two 18 x 1.5 mm O-rings against the smooth bore. Starting groove diameter 18.6 mm: 20% squeeze, 3% stretch |
| Shaft | Silicone boot clamped to both the shaft and the plug. At ±6 degrees the shaft surface moves only about 0.2 mm, so the boot twists and nothing slides |
| Shaft, backup | An inner O-ring and a drain gap between the two seals |
| Button | None. A magnet in the outer grip is read through the wall by a Hall sensor |
| Plug screws | Radial M2 screws, placed **outside** the O-rings |

- Print plugs upright so the grooves are round, then coat or smooth the sealing faces. PETG or ASA; not PLA.
- If 25 x 21 mm tube is hard to find, change the tube parameter in the CAD. A fully printed and coated tube is the fallback and must pass the same immersion test.
- The dock has a drain and does not hold water around the shaft.
- **Unresolved:** a sealed handle needs a way to release gas if the cell vents. The candidate is a hydrophobic vent patch in the bottom plug. Decide this before any prototype is charged unattended.

### D6. Electronics

| Function | Part | Reason |
|---|---|---|
| Controller | PY32F002A, TSSOP-20 | $0.21; 1.7 to 5.5 V, so it runs from the cell |
| Motor driver | DRV8837 | $0.25; 1.8 A; logic from 1.8 V; 120 nA sleep |
| Charger | CN3058E | $0.24; made for LiFePO4, 3.6 V |
| Cell protection | HY2112 family with FS8205A | About $0.18; **choose the suffix so it trips above the charger's 3.6 V** |
| Button | UHE4913 Hall switch or similar | $0.08; about 3 uA |
| Temperature | 10k NTC on the cell | $0.02 |
| Status | One two-colour LED through the clear tube | |

- Board: up to 16 x 50 mm, parts on one side, 2 mm maximum height. Beside a 14.5 mm cell in a 21 mm bore, the space is 17.4 mm wide at the board's top face and 13.8 mm wide 2 mm above it, so keep tall parts near the centre line.
- Add test pads for programming, a cartridge ID input, a motor current shunt and a footprint for a tactile switch in case the Hall button misreads near the motor.
- **Alternatives:** ATtiny1616 (easier tools, about $1.05); ESP32 (radio we do not need).

### D7. Firmware behaviour

- Press to start with a soft ramp. Pause every 30 s, stop at 2 min.
- Independent watchdog and a hard 3 min limit.
- Stop on low cell, overcurrent, overtemperature, unknown cartridge or charger present.
- A sharp rise in motor load may be usable as an "easing off" warning at a target near 250 g. Treat as an experiment.

## Safety rules

1. Only commercial brush heads enter the mouth. No printed part goes past the head's collar.
2. The head must pass the pull test on every cartridge and adapter. A loose head is a choking hazard.
3. No mains, and no exposed live contact on the handle.
4. First charges are supervised, on a non-flammable surface, with the cell outside the tube.
5. No one uses a prototype in the mouth until immersion, pull, temperature and drop checks pass.
6. No claim of IPX7 or IEC compliance without testing to the standard.

## Rough parts list, one unit

"Listed" prices were read on 2026-12-25 from the linked motor page or a JLCPCB parts search. The rest are estimates.

| Item | USD | Basis |
|---|---:|---|
| Sonic motor with shaft | 5.00 | Listed |
| Steel rod and collar for the shaft end | 1.00 | Estimate |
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
| **Total** | **20.78** | Excludes shipping, minimum orders, assembly, USB supply and head |

A first build will cost more, because boards and tube come in minimum quantities.

## Main risks

| Risk | Effect | Response |
|---|---|---|
| The bought motor's shaft does not fit Sonicare-type heads (**likely**) | v1 loses its main feature | Add a 3 mm shaft end; get the motor drawing before ordering; keep shaft dimensions as CAD parameters |
| The added shaft joint slips or loosens | Weak brushing, or a loose head | Metal collar, not printed; torque and pull tests before any use |
| Boot leaks or stiffens the drive | Water damage or weak brushing | Test the boot alone, first |
| 3.2 V drive is too weak | Poor cleaning | Compare against a commercial brush; fall back to Li-ion |
| Coil heating next to the cell | Cell damage | 200 mA limit, thermistor, spacing; measure on the bench |
| Hall button misreads near the motor | Unwanted start or stop | Filter while running; tactile switch footprint |

## Next stages

**CAD (SolidCraft):** make tube, O-ring, motor, cell and shaft sizes named parameters. Start with the top plug, boot and shaft, then chassis, bottom plug and dock. Use the Sonicare values in [head interface](03-head-interface.md) as draft parameters, and leave cartridge B's shaft undesigned. Also produce the gauge pins listed there.

**PCB (KiCad or Kelvin):** handle board first, to the outline in D6, then the dock. Read the CN3058E and HY2112 datasheets in full before fixing resistor values and suffix. We used listings and secondary pages for those two.

**Bench, once parts exist:** shaft fit, then boot and immersion, then drive strength, then charging temperature.

## For Arnau to decide

These do not block CAD or PCB work:

1. **Measurements.** Which brushes or heads do you own? Calliper readings of one Sonicare-type shaft and one Oral-B shaft would remove the biggest unknown.
2. **Licence.** The suggestion is CERN-OHL-S for hardware and MIT for firmware. Until one is chosen, do not copy files from the projects reviewed; their licences conflict or are missing.
