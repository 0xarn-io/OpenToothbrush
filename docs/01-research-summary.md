# Research summary

Desk research done on 2026-12-25. Nothing here has been measured on physical parts.
Each finding is marked:

- **[S]** read in the linked source
- **[M]** measured by us from a published CAD file, not from hardware
- **[R]** seen only in a search result summary; the page itself was not read
- **[I]** our inference
- **[?]** not established; needs a measurement or a test

The decisions that follow from this are in the [design brief](02-design-brief.md).

## Main findings

1. No open project we found combines a sealed handle, multi-vendor heads and a cheap build.
2. There is no universal head interface. Heads fall into families that differ in both shape **and motion**, so a printed adapter alone cannot make every head work.
3. Cheap sonic motors are sold with the output shaft already fitted (from $5). The shaft belongs to the motor, so the practical way to change head family is to change the motor cartridge.
4. Water entering at the shaft is the recurring failure in the commercial teardowns we read. The shaft seal is the hardest part of the design.
5. We found only second-hand shaft dimensions for Sonicare and rough estimates for Oral-B. **Calliper measurements are needed before the interface CAD can be final.** Details are in [head interface](03-head-interface.md).

## Earlier open projects

| Project | What it is | Useful to us | Limits |
|---|---|---|---|
| [OpenBrush, Burg Halle](https://github.com/GTsutsk/OpenBrush) (2025) | Electric, rotary. 130-size DC motor, printed crank gearbox, 14500 or 18650 cell (its manual names both), TP4056 USB-C charger board, printed grip or acrylic tube grip [S] | Closest precedent. Chassis that slides into a tube; off-the-shelf parts; a published STEP assembly with a 3.0 mm, 65 mm long brush axis [M] | CC BY-NC 4.0, so its files cannot go into a project that allows commercial use. The manual lists seals but we found no ingress test. A sonic version is listed as "in development" [S] |
| [ArsonBrush](https://github.com/Smartlinuxcoder/arsonbrush) (Dec 2025) | Reuses an Oral-B DC motor. STM32C0, DRV8833, IMU, pogo-pin dock, 21700 cell [S] | H-bridge drive; a 12 mm wide board; considered LiFePO4 to avoid a regulator [S] | GPL-3.0. Its bill of materials totals EUR 90.56, of which EUR 60 is assembled boards [S]. Needs a donor brush |
| [ESP-Toothbrush, Espressif](https://developer.espressif.com/blog/esp32c2-smart-electric-toothbrush/) (2024) | ESP32-C2, LCD, 18350 cell, TP4056, TC118S motor driver, wireless charging [S] | Shows a small H-bridge is enough for a sonic motor | Display and Wi-Fi add cost and sealing work we do not need |
| [ElectricToothbrush, deng-weihong](https://github.com/deng-weihong/ElectricToothbrush) (2024) | ESP32 sonic brush with screen, acrylic shell, charging dock [S] | Contains a CAD model of a sonic motor and shaft (below) | No licence stated, so use it as reference only |
| [OpenBrush, Cambridge](https://mobile-systems.cl.cam.ac.uk/papers/openbrush25.pdf) (UbiComp 2025) | **Manual** brush with a load cell in the neck, IMU and Pi Pico [S] | Method for measuring brushing force, useful on a test rig | Not a drive or sealing reference |
| [Goodwell](https://newatlas.com/goodwell-open-source-toothbrush-lifetime/35017) (2014) | **Manual** metal handle with screw-on attachments and published attachment CAD [S] | The idea of publishing the interface as a specification | Its own interface, not vendor heads. The Crowd Supply page refused our fetch, so details come from press coverage. The attachment CAD release is [R] |
| [A Toothbrush Hacked, in Three Parts](https://hackaday.com/2025/04/02/a-toothbrush-hacked-in-three-parts) (2025) | Firmware reverse engineering of a cheap AliExpress brush [S] | Background only | Not a design |

## How vendor heads attach and move

### Head families

| Family | Motion the handle must supply | Attachment | Who shares it |
|---|---|---|---|
| Sonicare click-on | Shaft twists a few degrees about its own axis at about 260 Hz | Push-on over a metal shaft; generic head patents show a flat and a spring clip [I] | All Sonicare click-on handles, plus many third-party heads |
| Other sonic brands (Oclean, Xiaomi, Usmile and similar) | Same kind of motion | Similar shaft, but fit is brand-specific | [Oclean says its heads fit Oclean handles](https://oclean.com/products/oclean-brush-head) [R]. Cross-brand fit [?] |
| Oral-B oscillating-rotating (not iO) | Shaft twists slower and through a larger angle [I]; a linkage in the head turns the round brush | Push-on over a shaped shaft | [All Oral-B handles except iO and Pulsonic](https://oralb.com/en-us/which-replacement-brush-head-fits-my-oral-b-toothbrush/) [S], plus third-party heads |
| Oral-B iO | **Linear** up-and-down stroke; the head converts it to rotation | Magnetic pin | iO only [S] |

### Evidence for the motion

- Sonicare: an H-bridge drives a coil with alternating pulses, and the magnet twists the shaft by a few degrees ([Shirriff teardown](https://www.righto.com/2016/09/sonicare-toothbrush-teardown.html)) [S]. A Philips patent uses 259 Hz as its worked example ([US7979938B2](https://patents.google.com/patent/US7979938B2/en)) [S]. Another gives a total in-mouth sweep of 9 to 12 degrees, about ±4.5 to ±6 degrees ([US10512529B2](https://patents.google.com/patent/US10512529B2/en)) [S]. Patents describe embodiments, not a given retail model.
- Oral-B non-iO: replacement-head patents describe a head that turns the shaft's twist into brush rotation about a perpendicular axis ([US9439741B2](https://patents.google.com/patent/US9439741B2/en)) [S]. A Braun FDA filing gives 63 to 73 Hz and 42 to 60 degrees at the brush ([K061199](https://www.accessdata.fda.gov/cdrh_docs/pdf6/k061199.pdf)) [S].
- Oral-B iO: a linear magnetic motor and a deflection mechanism in the head ([iFixit teardown](https://www.ifixit.com/News/43726/a-teardown-peek-inside-oral-bs-seriously-connected-io-toothbrush)) [S].

**Consequence [I]:** Sonicare-type heads can share one sonic drive. An Oral-B head on that drive would see only a few degrees of input, so its brush would barely sweep even if it fitted. Oral-B needs its own drive. iO needs a third kind and is not worth supporting.

### Shaft geometry found so far

This is one generic sonic motor, **not a Sonicare or Oral-B shaft**. Sonicare draft values and all later findings are in [head interface](03-head-interface.md).

Sonic motor model in the deng-weihong repository [M], distances from the shaft tip:

| Distance | Section |
|---|---|
| 0 to 5 mm | 2.0 x 4.0 mm, half of the round removed |
| 5 to 9 mm | Ramp from 2.0 up to 4.0 mm |
| 9 mm to motor | 4.0 mm diameter |
| about 16 to 17 mm | Neck, 3.0 mm diameter |
| about 22 to 26 mm | Neck, 3.24 mm diameter |
| about 34 mm | Motor face; body is 14.7 x 15.5 mm, about 38 mm long, plus a rear section of about 10 mm |

A Braun patent for a sonic brush attachment describes the same general form: a D-shaped tip that forces one orientation, a detent groove, and a diameter of 3 to 5 mm, "for example 4 mm" ([US20050108838A1](https://patents.google.com/patent/US20050108838A1/en)) [S].

Third-party head makers use a sleeve with a flat plus a metal spring clip to take up tolerance and hold the head ([US20210100346A1](https://patents.google.com/patent/US20210100346A1/en), [US9827079B1](https://patents.google.com/patent/US9827079B1/en)) [S].

### What one multi-vendor handle needs

- **Within the sonic family:** a common shaft, possibly with thin adapters. An adapter only works where the head's bore is larger than the shaft; it cannot make a shaft smaller.
- **Between sonic and Oral-B:** a different motor. One handle can still do it if the motor, shaft and seal form a cartridge that plugs into a common body.

## Drive options

Available sonic motors:

| | [NFP-161242-020-02](https://nfpshop.com/product/16mm-3-7v-dc-sonic-motor-low-nosie-model-nfp-161242-020-02-used-as-electric-toothbrush-motor) [S] | [Constar 1640ZDF](http://www.constarmotor.com/productinfo/4379.html) [S] |
|---|---|---|
| Size | 16 mm, shaft 36.3 mm | 16 x 40 mm, 25 g |
| Voltage | 3.7 V | 3.7 V |
| Frequency | 360 Hz, 80% duty | 220 to 360 Hz range |
| No-load current | 74 mA | 85 to 90 mA |
| Load current | not given | 350 to 370 mA |
| Starting current | not given | 0.9 to 1.0 A |
| Life | not given | 2,000 h |
| Price | $5.00 for one, $2.35 at 100 | On request |

Neither page says which heads fit its shaft.

These motors are resonant, so the head's inertia shifts the best frequency. That matters more for us than for a vendor, because our heads vary.

## Water, printing and hygiene

- **Shaft leaks are the known weak point.** Shirriff attributes his Sonicare's failure to water seeping in around the shaft [S]. A [second teardown](https://newscrewdriver.com/2023/09/18/philips-sonicare-hx6530-actuator) found rust and deposits past the rubber seal [S]. An [EEVblog commenter](https://www.eevblog.com/forum/repair/sonicare-tootbrush-teardown-and-repair/) says water collects on the shaft while the brush stands in its charger, and stores theirs head down [S].
- **FDM walls are not reliably watertight** without coating or smoothing, according to [Formlabs](https://formlabs.com/global/blog/watertight-3d-printing/) (which sells competing resin printers) [S].
- **Layer grooves hold residue and bacteria** and are hard to clean, according to [Prusa](https://help.prusa3d.com/en/article/food-safe-fdm-printing_112313/) [S]. Printed parts should stay out of the mouth.

## Safety references

- [IEC 60335-2-52:2021](https://webstore.iec.ch/en/publication/67807) covers household oral hygiene appliances, including battery ones, and is used with IEC 60335-1. The 2021 edition added a drop test for hand-held parts [S]. We read only the public abstract, so **this project makes no compliance claim**.
- A powered-brush trial compared 75, 150, 225 and 300 g of brushing force. A later patent says gains above 150 g were negligible at 120 s, and one commercial brush signals excess force at 250 g ([search record](https://bvbvf1.bib-bvb.de/vufind/PrimoRecord/cdi_proquest_miscellaneous_73262358)). [R]; we have read neither the paper nor the patent.

## Still unknown

| # | Question | How to close it |
|---|---|---|
| 1 | Real Sonicare and Oral-B shaft dimensions | Callipers; see the [list](03-head-interface.md#calliper-list) |
| 2 | Whether the $5 motor's shaft is 4 mm, as a similar one is. If so, Sonicare heads do not fit it | Ask the seller for the drawing |
| 3 | Whether other sonic brands share the Sonicare shaft | Gauge pins in one head of each |
| 4 | Sweep at the head on a 3.2 V supply | High-speed video or an accelerometer |
| 5 | Life of a home-made shaft boot | Cycling test, then immersion |
| 6 | Patent and trademark position | Not reviewed. Needed before anyone sells this |
