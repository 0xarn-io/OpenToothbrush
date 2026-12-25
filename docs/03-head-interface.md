# Head interface: shafts, sockets and motion

What we know about the shafts that brush heads push onto, and the motion each head needs. Desk research, 2026-12-25. **No figure here was measured by us on a real toothbrush.**

## Short answer

- **Oral-B classic, our main head:** the motion is well documented. We now have two rough, independent estimates of the shaft, 2.5 mm and 2.6 to 3.1 mm. That is enough to lay out the drive and print gauges, **not to cut metal**. The keyed neck around the shaft has no dimensions at all.
- **Sonicare click-on, next:** usable draft geometry, second-hand.
- **The sonic motor for cartridge B probably does not fit Sonicare heads** without a new shaft end (see [below](#does-the-sonic-motor-fit-sonicare)).

Confidence:

| Level | Meaning |
|---|---|
| **High** | Published measurement or regulatory filing, read by us |
| **Medium** | Patent, manufacturer text, or several sources that agree |
| **Low** | One indirect source, such as a hobby CAD model |
| **None** | Placeholder only |

## Oral-B classic: values for CAD

"Classic" means the round push-on heads that fit Oral-B handles other than iO and Pulsonic.

The handle offers two features, and a head needs both:

1. a slim steel **shaft** with a flat near its tip, which oscillates;
2. a fixed plastic **neck** around the base of the shaft, shaped so the head's sleeve cannot turn.

| Parameter | Draft value | Range seen | Confidence | Source |
|---|---:|---|---|---|
| `ob_shaft_d` diameter | 2.8 mm | 2.5 (F); 2.6 to 3.1 (G) | Low | F, G |
| `ob_flat_len` length of the flat at the tip | 12 mm | 11 (G) to 14 (F) | Low | F, G |
| `ob_flat_t` thickness left at the flat | 1.25 mm | half the shaft (F) | Low | F only |
| `ob_notch` small notch on the back, from the tip | 5 mm | visible in one photo | Low | G |
| `ob_shaft_len` length beyond the neck | 39 mm | one value | Low | F |
| `ob_neck_d` neck outside diameter | 9 mm | one value, idealised | Low | F |
| Neck key shape, length, taper | **unknown** | ribs and one flat side visible | None | Photos |
| Head fits one way round only | yes | | Medium | [Adapter author's note](https://makerworld.com/en/models/194613-adapter-for-curaprox-interdental-brush-on-oral-b-e) |
| Head heel, outside diameter | 14.4 mm | provisional | Low | [Headstand](https://github.com/echoz/Headstand) |

- **Source F:** the assembly STEP file in [ArsonBrush](https://github.com/Smartlinuxcoder/arsonbrush), which reuses a real Oral-B drive unit. We measured the file. It is an idealised stand-in, and the author does not say how its sizes were taken. It also puts the shaft 5 mm off the motor's axis.
- **Source G:** photos in a [teardown of a battery Oral-B](https://pallavaggarwal.in/2024/01/17/teardown-electric-toothbrush-oral-b/). We scaled the shaft from parts of known size in the same picture: the 180-size motor in one, a standard chip package in another. Perspective and blur make this good to about ±10% at best.
- **Why 2.8 mm:** it is a middle value for drawing and gauges. The real part may be a round 2.5 or 3.0 mm.
- **The neck matters as much as the shaft.** Without its key, the head's sleeve would swing with the shaft and the brush would barely move.
- Figures of 3.2 and 6.9 mm seen in search results came from an AI-generated model and a marketplace article, so they are left out. The 4 to 8 mm shaft in Braun patent US12036079B2 belongs to the iO type.

Printable parts that fit this shaft exist on Thingiverse, MakerWorld and Printables. Measuring one would raise confidence to about the Sonicare level, but the files need a sign-in or a browser download we could not complete.

**First gauges to print:** round pins of 2.4, 2.6, 2.8, 3.0 and 3.2 mm, each with a 12 mm flat leaving half the diameter. Print them lying down and record the measured size, not the nominal one.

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

## Other click-on families

| Family | Finding | Confidence |
|---|---|---|
| Fairywill | Its [FAQ](https://www.fairywill.com/pages/faq) says its heads do not fit Philips or Oral-B | Medium |
| Braun/Oral-B sonic (Pulsonic type) | A [Braun patent](https://patents.google.com/patent/US20050108838A1/en) for a sonic attachment gives 3 to 5 mm, "for example 4 mm", with a D-shaped tip and a detent groove | Medium for shape, low for size |
| Oclean, Xiaomi, Usmile | No dimensions found | None |

"Sonic" therefore does not imply one common shaft. The brief should not promise other sonic brands. The [compatibility page](09-head-compatibility.md) covers more brands and the order we would add them.

## Motion each head needs

| | Sonicare click-on | Oral-B round | Oral-B iO |
|---|---|---|---|
| Handle motion | Twist about the shaft axis | Twist about the shaft axis | Linear stroke |
| Frequency | **262.5 Hz** measured (High, C); 259 Hz in a [Philips patent](https://patents.google.com/patent/US7979938B2/en) | **75 Hz** on a Braun 3D and **62.5 Hz** on a D8, measured (High, C); 63 to 73 Hz in an FDA filing (High, D) | 145 Hz (Low, E) |
| Angle | About **11° total**, or ±5.5° ([US7067945B2](https://patents.google.com/patent/US7067945B2/en), Medium); 9 to 12° total in the mouth ([US10512529B2](https://patents.google.com/patent/US10512529B2/en), Medium) | **42 to 60°** at the round brush, by model (High, D) | 6 to 33° at the brush, by mode (Low, E) |
| Angle at the handle shaft | Same as above | **Unknown for current models.** About ±35° in an old Braun design with bevel gears in the head ([US5311633A](https://patents.google.com/patent/US5311633A/en), Medium). We start at ±25° | Not applicable |
| Bristle-tip movement, unloaded, half of peak to peak | 2.51 ± 0.32 mm (High, C) | 2.14 mm on both models (High, C) | not found |

- **C:** Lea, Landini and Walmsley, 2004, scanning laser vibrometry, [abstract](https://pubmed.ncbi.nlm.nih.gov/15575438/).
- **D:** Braun's [FDA 510(k) summary K061199](https://www.accessdata.fda.gov/cdrh_docs/pdf6/k061199.pdf), for the ProfessionalCare and AdvancePower series.
- **E:** [Electric Teeth](https://www.electricteeth.com/oral-b-cleaning-modes-explained/), a review site. The same page says standard Oral-B heads turn 45° each way, which disagrees with D. We use D.

Oral-B's often quoted 8,800 oscillations per minute matches D if each direction counts as one: 73 Hz x 60 x 2 = 8,760.

**What it means:** Sonicare-type heads need about 260 Hz at ±5.5°. Oral-B round heads need about a quarter of that frequency and a much larger sweep. This supports two cartridges. The Oral-B one is a [crank drive](02-design-brief.md#d2-drive-for-cartridge-a-motor-crank-and-rocker-no-gears).

**Pressure:** Oral-B's [technical manual](https://assets.ctfassets.net/nglyjmvvpp62/4uN4NG1p928lJx6f2dqjmh/f46d87fea741e7c94f202c06d59c1fcb/power_technical_manual_english.pdf) says its brushes warn above 2.4 N, or 250 g (Medium).

## Does the sonic motor fit Sonicare?

This section is about cartridge B only.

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
| 4. Keep the 4 mm shaft and use heads made for it | No machining | Gives up Sonicare heads, the point of cartridge B |

For option 1, keep the collar **inside** the sealed cartridge. The motor's listed starting torque is about 15 mN·m, which is small for a 3.0 x 2.2 mm steel section. The joint is the weak point, not the rod.

## Calliper list

In order of value. A phone photo beside a ruler helps for shape, but not for fit.

**Oral-B classic handle (most useful)**
1. Shaft diameter across the round part
2. Thickness left at the flat, and the length of the flat
3. Shaft length above the neck, and any notch: position, width and depth
4. Neck: diameter at top and bottom, height, and a photo from above showing the ribs and flat side
5. Which way the shaft's flat faces, relative to the neck and the bristles, when stopped
6. Total twist while running. Photograph a strip of tape on the shaft and measure the blur

**Oral-B classic head, if there is no handle:** socket size at the shaft, depth, and the inside shape of the heel. Do this for one genuine and one third-party head.

**Sonicare click-on handle**
1. Shaft diameter across the round part
2. Thickness across the flats, near the base and at the tip
3. Shaft length above the seat, and where the thin tip starts
4. Any groove, notch or bump: position, width and depth
5. Collar diameter and height
6. Which way the flats face relative to the bristles

**Sonicare-type head:** socket width and thickness, depth, and skirt inside diameter. Do this for one genuine and one third-party head.

**The bought motors:** body size, crank throw and pin diameter for cartridge A; shaft diameter, tip shape and grooves for cartridge B. Measure before cutting anything.

## Sonicare gauge pins

If no Sonicare handle is available, print pins and try them in a head. Suggested first set: widths of 2.9, 3.0 and 3.1 mm, each at 2.1, 2.2 and 2.3 mm across the flats. Print them lying flat, measure each pin after printing, and record the measured size rather than the nominal one.
