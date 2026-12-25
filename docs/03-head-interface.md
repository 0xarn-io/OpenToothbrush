# Head interface: shafts, sockets and motion

What we know about the shafts that brush heads push onto, and the motion each head needs. Desk research, 2026-12-25. **No figure here was measured by us on a real toothbrush.**

## Short answer

- **Sonicare click-on:** usable draft geometry found. It is second-hand, so it is good enough for CAD and gauge pins, not for ordering metal parts.
- **Oral-B round heads:** motion is well documented. **No trustworthy shaft or socket dimensions found.**
- **The chosen motor probably does not fit Sonicare heads.** The only sonic motor model we could measure has a 4.0 mm shaft; the Sonicare draft is 3.0 mm. A different shaft end is needed (see [below](#does-the-chosen-motor-fit)).

Confidence:

| Level | Meaning |
|---|---|
| **High** | Published measurement or regulatory filing, read by us |
| **Medium** | Patent, manufacturer text, or several sources that agree |
| **Low** | One indirect source, such as a hobby CAD model |
| **None** | Placeholder only |

## Sonicare click-on: values for CAD

Origin is the shaft axis, with `h = 0` at the face where the head seats, and `h` growing towards the bristles. This is not the handle's Z axis in `hardware/interface.md`.

| Parameter | Value | Confidence | Source |
|---|---:|---|---|
| `son_shaft_d` diameter | 3.0 mm | Low | A |
| `son_shaft_af` thickness across the two parallel flats | 2.2 mm | Low | A |
| `son_shaft_len` length above the seat | 22 mm | Low | A |
| `son_tip_len` length of the thinner tip | 8 mm | Low | A |
| `son_tip_t` thickness at the tip | 1.7 mm | Low | A |
| `son_collar_d` handle collar around the shaft | 8.4 mm | Low | A |
| `son_collar_h` collar height | 7 mm | Low | A |
| Two-flat shape, rather than one flat | yes | Medium | A, B |
| Click or detent feature | **unknown** | None | |
| Gap between head skirt and handle | **unknown** | None | |

Cross-sections, with the flats facing ±Y:

| `h` | Section |
|---|---|
| 0 to 14 mm | 3.0 mm circle cut flat at Y = +1.1 and Y = -1.1 |
| 14 to 22 mm | Same circle, cut at Y = +0.6 and Y = -1.1 |

**Source A** is the [LPSlv toothbrush-sander](https://github.com/LPSlv/toothbrush-sander) repository. Its author measured these from [mirabatek's printable Sonicare handle](https://makerworld.com/en/models/507884-philips-sonicare-handle), not from a metal shaft, and has not tested the result on a toothbrush. We read the numbers in the author's code. We could not check them in the original model.

- In favour: people print that handle to hold real Sonicare heads, and one reviewer says the peg fits the head very well.
- Against: it is a press fit in plastic, and its designer says users may need to adjust scale. The metal shaft may differ by a few tenths, and would show any detent that the copy lacks.

**Source B** is the replacement-head patent [US20210100346A1](https://patents.google.com/patent/US20210100346A1/en). It describes a shaft with flat upper and lower surfaces, held by a spring clip in the head. It gives no dimensions and does not name Sonicare.

**Fit matters more than usual.** Source A calculates that a hole 0.3 mm too thick would let the head rock through the shaft's whole swing. Treat a few tenths of a millimetre as the difference between working and not working.

### Not the same system

[One retailer's guide](https://www.shaver-spares.co.uk/Article/Philips-Sonicare-Heads-Compatibility-Guide) lists three separate Sonicare connections: click-on, the older screw-on e-Series, and Philips One. We target click-on only.

## Oral-B round heads: values for CAD

| Parameter | Value | Confidence | Source |
|---|---|---|---|
| Shaft diameter, flat, length, detent | **unknown** | None | |
| Shaft is asymmetric, so the head fits one way round | yes | Medium | [Adapter author's note](https://makerworld.com/en/models/194613-adapter-for-curaprox-interdental-brush-on-oral-b-e) |
| Head heel, outside diameter | about 14.4 mm | Low | [Headstand](https://github.com/echoz/Headstand), called provisional by its author |
| Peg that should drop loosely into the heel | 5.6 mm, 7 mm deep | Low | Headstand, untested |

The 5.6 mm peg is a drying stand, not a shaft. Do not use it as one. Other figures seen in search results, such as 3.2 mm and 6.9 mm, came from an AI-generated model and a marketplace article, so they are left out.

**Do not design cartridge B's shaft until one has been measured.** Printable adapters that fit the Oral-B shaft exist on MakerWorld and Printables. Measuring one would give Sonicare-level confidence, but the files need a signed-in download or sit behind a bot check, so we did not get them.

## Other click-on families

| Family | Finding | Confidence |
|---|---|---|
| Fairywill | Its [FAQ](https://www.fairywill.com/pages/faq) says its heads do not fit Philips or Oral-B | Medium |
| Braun/Oral-B sonic (Pulsonic type) | A [Braun patent](https://patents.google.com/patent/US20050108838A1/en) for a sonic attachment gives 3 to 5 mm, "for example 4 mm", with a D-shaped tip and a detent groove | Medium for shape, low for size |
| Oclean, Xiaomi, Usmile | No dimensions found | None |

"Sonic" therefore does not imply one common shaft. The brief should not promise other sonic brands.

## Motion each head needs

| | Sonicare click-on | Oral-B round | Oral-B iO |
|---|---|---|---|
| Handle motion | Twist about the shaft axis | Twist about the shaft axis | Linear stroke |
| Frequency | **262.5 Hz** measured (High, C); 259 Hz in a [Philips patent](https://patents.google.com/patent/US7979938B2/en) | **75 Hz** on a Braun 3D and **62.5 Hz** on a D8, measured (High, C); 63 to 73 Hz in an FDA filing (High, D) | 145 Hz (Low, E) |
| Angle | About **11° total**, or ±5.5° ([US7067945B2](https://patents.google.com/patent/US7067945B2/en), Medium); 9 to 12° total in the mouth ([US10512529B2](https://patents.google.com/patent/US10512529B2/en), Medium) | **42 to 60°** at the round brush, by model (High, D) | 6 to 33° at the brush, by mode (Low, E) |
| Angle at the handle shaft | Same as above | **Unknown**; it depends on the linkage in the head | Not applicable |
| Bristle-tip movement, unloaded, half of peak to peak | 2.51 ± 0.32 mm (High, C) | 2.14 mm on both models (High, C) | not found |

- **C:** Lea, Landini and Walmsley, 2004, scanning laser vibrometry, [abstract](https://pubmed.ncbi.nlm.nih.gov/15575438/).
- **D:** Braun's [FDA 510(k) summary K061199](https://www.accessdata.fda.gov/cdrh_docs/pdf6/k061199.pdf), for the ProfessionalCare and AdvancePower series.
- **E:** [Electric Teeth](https://www.electricteeth.com/oral-b-cleaning-modes-explained/), a review site. The same page says standard Oral-B heads turn 45° each way, which disagrees with D. We use D.

Oral-B's often quoted 8,800 oscillations per minute matches D if each direction counts as one: 73 Hz x 60 x 2 = 8,760.

**What it means:** Sonicare-type heads need about 260 Hz at ±5.5°. Oral-B round heads need about a quarter of that frequency and a much larger sweep. This supports two cartridges.

**Pressure:** Oral-B's [technical manual](https://assets.ctfassets.net/nglyjmvvpp62/4uN4NG1p928lJx6f2dqjmh/f46d87fea741e7c94f202c06d59c1fcb/power_technical_manual_english.pdf) says its brushes warn above 2.4 N, or 250 g (Medium).

## Does the chosen motor fit?

**Probably not, as sold.**

| | Generic sonic motor | Sonicare draft |
|---|---|---|
| Diameter | 4.0 mm | 3.0 mm |
| Key | One flat; tip 2.0 mm thick | Two flats, 2.2 mm apart |
| Source | [deng-weihong CAD](https://github.com/deng-weihong/ElectricToothbrush), measured by us | A |

- A 4.0 mm shaft cannot enter a socket made for 3.0 mm, and an adapter cannot shrink a shaft.
- The two are different in shape as well as size, so tolerance does not explain the gap.
- The caveat: the NFP motor's page gives shaft length (36.3 mm) but **not diameter**. The 4.0 mm comes from a similar motor of unknown make. The seller's drawing would settle it.
- The generic shaft looks closer to the Braun sonic form than to Sonicare.
- The motor itself still suits the motion: its sister part is rated for 220 to 360 Hz.

### Ways to get a Sonicare shaft end

| Option | For | Against |
|---|---|---|
| **1. Shortened motor shaft, metal collar, 3 mm stainless rod with two filed flats (recommended for the prototype)** | Cheap; any motor works; easy to refile after measuring; the boot seals on a smaller shaft | Adds mass and a joint that must not slip; needs careful filing |
| 2. Aftermarket Sonicare metal shaft, sold as a "link rod" spare | Shaped for real heads | Its handle end is unknown; no dimensions found; adds cost |
| 3. Motor ordered with a Sonicare-type shaft | Best for a kit | We found no listing. Constar offers custom shaft length only |
| 4. Keep the 4 mm shaft and use heads made for it | No machining | Gives up Sonicare heads, the point of cartridge A |

For option 1, keep the collar **inside** the sealed cartridge. The motor's listed starting torque is about 15 mN·m, which is small for a 3.0 x 2.2 mm steel section. The joint is the weak point, not the rod.

## Calliper list

In order of value. A phone photo beside a ruler helps for shape, but not for fit.

**Sonicare click-on handle**
1. Shaft diameter across the round part
2. Thickness across the flats, near the base and at the tip
3. Shaft length above the seat, and where the thin tip starts
4. Any groove, notch or bump: position, width and depth
5. Collar diameter and height
6. Which way the flats face relative to the bristles

**Sonicare-type head:** socket width and thickness, depth, and skirt inside diameter. Do this for one genuine and one third-party head.

**Oral-B round handle:** all of 1 to 6, plus the shaft's total twist while running. Photograph a strip of tape on the shaft and measure the blur.

**The bought motor:** shaft diameter, tip shape and grooves, before cutting anything.

## If no toothbrush is available

Print gauge pins and try them in a head. Suggested first set: widths of 2.9, 3.0 and 3.1 mm, each at 2.1, 2.2 and 2.3 mm across the flats. Print them lying flat, measure each pin after printing, and record the measured size rather than the nominal one.
