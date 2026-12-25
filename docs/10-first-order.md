# First order and sourcing check

What to buy first, where, and which parts are hard to find. Checked 2026-12-25 for mainland Spain. **Nothing has been bought.** Prices include 21% VAT unless noted. The full list is in the [bill of materials](05-bill-of-materials.md).

## Short answer

- **First order: about €26 of parts, plus delivery from up to four shops.** It covers the seal test and the Oral-B drive on the bench. No electronics yet.
- **Ready to order.** The case and first print now use a common 3 x 6 x 5 mm bush. Print the current [first print plate](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/first-print.md), not an older copy.
- **Do not order the steel rod from Comment Fer or the O-rings from HUG Technik.** We suggested both before checking delivery. They charge about €37 and €30 to send a few cheap parts to Spain.
- **Biggest saving still open:** the casting silicone for the boot costs €58. A boot cut from silicone tube could avoid it, but it needs a new seal design and tests.

## First order, by shop

### 1. 123Rodamiento, one parcel

| Part | Qty | Each | Total |
|---|---:|---:|---:|
| [O-ring 18 x 1.5 mm, NBR](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-18x1.50-nbr70) | 4 | €1.03 | €4.12 |
| [O-ring 3 x 1 mm, NBR](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1-nbr70), one spare | 2 | €1.03 | €2.06 |
| [Bronze bush 3 x 6 x 5 mm](https://www.123rodamiento.es/accessorios/casquillos/bronce/bnz3-6-5) | 2 | €4.68 | €9.36 |
| [E-clip, 2.3 mm](https://www.123rodamiento.es/accessorios/anillos-seguridad/e-clip/e-clip-2.3) | 1 | €1.03 | €1.03 |
| Parts | | | **€16.57** |
| Delivery, as given in the shop's page data | | | €8.94 |

All were in stock. The bush costs [€1.10 at Adajusa](https://adajusa.es/es/casquillos-de-friccion-en-bronce-sinterizado/24388-casquillo-de-bronce-sinterizado-autolubricado-3x6x5mm-selfoil-a-3-6-5-8445340243885.html), but a second parcel would probably cost more than the €7 saved.

### 2. Evolution Shop, Catalonia

| Part | Qty | Total |
|---|---:|---:|
| [Clear acrylic tube, 25 x 21 mm](https://evolutionshop.cat/es/72-tubo-metacrilato-25x21-mm.html), 20 cm | 1 | €2.18 |

In stock. Tubes never ship free, and the cost only shows in the basket. **Near Barcelona?** [Servei Estació](https://serveiestacio.com/es/tubo-de-metacrilato-transparente.html) lists 1 m of the same size for €6.07. It also sells the [E-clips](https://serveiestacio.com/es/arandela-de-seguridad-inoxidable-eje-2-3mm-din-6799-10u.html) and silicone tube. Its online delivery starts at €6.90.

### 3. A hardware or metal shop

| Part | Qty | Total |
|---|---:|---:|
| Stainless rod, 3 mm, at least 10 cm. [Leroy Merlin](https://www.leroymerlin.es/productos/varilla-hierro-redondo-acero-inoxidable-3mm-longitud-1-metro-88312428.html) lists 1 m, online only | 1 | about €1.50, from search |
| Steel pins, 2 mm and 1 mm. Straight pieces of steel wire will do for the bench | 1 each | not priced |
| M2 screws, cable tie, silicone grease | a few | not priced |

Ask for **stainless**. Piano wire looks the same but rusts.

### 4. AliExpress

| Part | Qty | Total |
|---|---:|---:|
| [FF-180SH-2282 motor with brass crank](https://es.aliexpress.com/item/1005006113128843.html) | 1 | €6.09 |

Import charges may add about €5. The page did not let us recheck the price today. Check that the photo shows the **crank with an off-centre pin**. If you expect to build a second brush, buy two, because the crank is not a standard part. Any FF-180 motor with a 2 mm shaft and about 6,300 rpm at 3 V also fits, but then you must have a [crank](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/mechanical/step/crank.step) made.

### What you also need

About 50 g of PETG, an Oral-B classic head, a caliper, and a bench supply with an adjustable current limit.

### Leave for later

| Part | When |
|---|---|
| Silicone, metal for the link and rocker | After the shaft and neck are measured and the rig has run |
| Handle board, chips, receiver coil, charger and [debug probe](#debug-probe-for-the-handle-board) | After the leak test. See the board's [order guide](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/electronics/handle/ORDER.md) |
| Cell | Last |
| Our own dock | Not now. Its main chip has no confirmed seller |

### Debug probe for the handle board

This is a tool to load and test the firmware, so it is not in the price of a brush. It must speak **CMSIS-DAP** and have a **reset wire**, because the chip cannot be reached while it sleeps. ST-Link reportedly gives mixed results with this chip. See the [bench procedure](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-5iunv0/firmware/bring-up.md).

| Option | Price | Reset wire |
|---|---:|---|
| **Raspberry Pi Pico** loaded with the free [debugprobe](https://github.com/raspberrypi/debugprobe) firmware. Our suggestion, and sold widely | about €5, our estimate | Yes, on pin GP1 |
| [Artekit AK-CMSIS-DAP](https://www.artekit.eu/products/debug/ak-cmsis-dap/), Italy, in stock | €18.90, from search | Expected on its standard 20-pin connector. Check first |
| Raspberry Pi Debug Probe, the ready-made one | not checked | **No. Do not buy it for this** |

Nobody has tried any of these on our board. Do not let the probe power it.

## Our cost recommendation

**Already done:** common bronze bushes instead of igus ones. That saves €12.90 on the first build.

**Do this now:**

| Change | Saves per brush | Risk |
|---|---:|---|
| Buy the cell from [Enerprof](https://enerprof.de/en/products/enerpower-14500-aa-3-2v-600-mah-2c-iec-button-top-nuppel), €1.99 instead of €3.60 | €1.61 | Low, if its datasheet and size match. Delivery to Spain is not checked |

The first build then costs **about €199** before delivery. A brush holds about €43 of parts.

**Do these when making about ten:**

| Change | Saves per brush | Risk |
|---|---:|---|
| O-rings from [SEIN](https://www.sein.es/neum%C3%A1tica-hidr%C3%A1ulica-y-conducci%C3%B3n-de-fluidos/estanqueidad/juntas-t%C3%B3ricas/junta-t%C3%B3rica-18x1-5-28or15001800), €0.19 before VAT | €3.20 | Low. Same size and hardness. Delivery not checked |
| TDK receiver coil instead of Würth | €3.85 | Medium. It is thicker and needs different tuning parts. First prove charging with the Würth coil |

**With these three, a brush comes to about €35 with VAT, or $31 without.** That still misses the $25 goal. Leaving the €4.99 charger out of the price, for people who already own a suitable Qi pad, would bring it to about $27. We have not proved that any bought pad works with our small coil.

**Not settled: a boot cut from [silicone tube](https://serveiestacio.com/es/tubo-de-silicona-alimentaria.html).** It would save €57 on the first build and €0.53 per brush. It needs a new shaft seal and a clamp, and may be 5 to 7 times stiffer by our calculation. Try it on the bench rig before counting on it. If it works, the first build drops to about €141.

**Do not save on** the number of O-rings, the fuse, the vent, the thermistors or a branded cell. Those protect the user.

## Is each part easy to source?

**Easy** means in stock, a standard size and more than one seller. **Hard** means it could stop a builder.

### Mechanical parts

| Part | Rating | What we found | Suggested change |
|---|---|---|---|
| O-rings 18 x 1.5, 3 x 1, 3 x 1.5 and 10 x 1.5 mm | Easy | Metric sizes. The 18 x 1.5 is at several Spanish shops. The small ones were only checked at one | None |
| Acrylic tube 25 x 21 mm | Easy | Three or more Spanish shops | None. Polycarbonate in this size was only found in 2 m lengths |
| Stainless rod 3 mm | Easy | Common, but delivery can cost far more than the rod | Buy it locally |
| E-clip 2.3 mm, DIN 6799 | Easy | Two Spanish shops | None |
| M2 screws, 4 x 2 mm magnet | Easy | Standard | None |
| Bush 3 x 6 x 5 mm, sintered bronze | Easy | Listed at 123Rodamiento, Adajusa and Ibinsa | **Done.** It replaces an igus size sold only in packs of 10 or 30 |
| **Motor with crank** | **Hard** | Seen in two AliExpress listings and one on Amazon. No seller found for a crank alone | **Partly solved.** The case takes any FF-180 motor with a 2 mm shaft cut to 4.4 mm, if it runs at about 6,300 rpm at 3 V |
| **Metal crank, link and rocker** | **Hard** | Must be made. The bought motor includes a crank, so only the link and rocker are needed with it | [STEP files](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/mechanical/README.md#made-easy-to-source) are ready for a machine shop. No price yet |
| **Vent patch, 10 mm** | **Hard** | The case now takes this more common size. The only pack found has 100 pieces | Use cut ePTFE sheet for prototypes. It has no waterproof rating |
| **Casting silicone** | **Hard** | Easy to find, but the food-grade kit is 2 kg for one 10 g boot | None yet. The silicone tube boot is not proven |
| 14500 LiFePO4 cell, button top | Medium | Two German shops. No Spanish shop with confirmed stock | Keep it. A flat 14500 or an ordinary 3.7 V cell is **not** a substitute |
| 16 mm sonic motor, cartridge B | Medium | One shop checked | Look for a second seller before finishing cartridge B |

### Electronic parts

Stock is from the board thread's [parts file](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/electronics/bom.csv), read from LCSC on 2026-12-25.

| Part | Rating | What we found | Suggested change |
|---|---|---|---|
| Ordinary resistors, capacitors, LEDs, small transistors | Easy | Standard sizes, mostly in large stock | None |
| JST-SH connectors and 4-pin cables | Easy | Common, and sold ready-made as STEMMA QT or Qwiic cables | None |
| DRV5053RA button sensor | Easy | Listed at LCSC, Mouser and DigiKey | None |
| Würth receiver coil | Easy | DigiKey and RS | None |
| HR8833 motor driver | Easy | 8,100 at LCSC | **Second source:** TI's DRV8833PWPR (C50506), about $1.59, sold by many shops |
| PY32F002A controller | Medium | 49,650 at LCSC. One maker | Keep. Changing it means changing the firmware |
| CN3058E charger | Medium | 4,185 at LCSC | **Second source:** CN3158 (C559032). Same maker, and charges 2.5% slower |
| R4, 0.080 ohm, 1 W, 1206 | Easy | 2,890 of the first choice | **Second sources:** C48579210 and C50314688. Keep the value at 0.080 ohm |
| **IP6831 receiver** | **Hard** | Only at LCSC and its sister JLCPCB: 1,674 and 599 | No part has the same pins. Buy spares with the first board. TI's BQ51013B would need a new board layout |
| **HY2112-BB cell protection** | **Hard** | 2,250 at LCSC. No second maker found | Buy spares. HY2112-CB is a [fallback with limits](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/electronics/README.md#second-sources). **Never fit HY2112-HB:** it trips at the charge voltage. For a brush others will use, pick a different chip with two sellers |
| **IP6808 dock chip** | **Not available** | No confirmed seller of the right version | Use a bought charger |

The second sources were compared by the board work on paper, from datasheets. Nobody has tried them. A rating is about buying, not quality. Shops change stock daily, so check again before ordering.
