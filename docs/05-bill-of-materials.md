# Bill of materials

The one priced parts list for OpenToothbrush. Other documents point here. It covers one handle with **cartridge A (Oral-B classic)** and a bought charger, because our own dock [cannot be ordered yet](08-design-review-3.md).

Checked 2026-12-25, for delivery to mainland Spain. **Nobody has bought or built from this list.** Prices are in euros with 21% VAT, before shipping and import charges. We used the European Central Bank rate of €1 = $1.0695.

- **Listed:** we read the price on the seller's page or in the JLCPCB parts catalogue.
- **Search:** the price came from a search summary, not the page.
- **Estimate:** our guess. Check before ordering.

## Parts for one brush

"Share" is the value of what goes into one brush. "You pay" is the smallest order that gets you the part.

| # | Part | Qty | Share € | You pay € | Where | Basis |
|---:|---|---:|---:|---:|---|---|
| 1 | Plain motor FF-180SH-**2290**, 2 mm shaft, no crank | 1 | 4.19 | 4.19 | [AliExpress](https://es.aliexpress.com/item/1005005239476385.html). [How to choose](10-first-order.md#4-aliexpress-the-motor). You print the crank | Listed |
| 2 | 14500 LiFePO4 cell, 600 mAh, **button top** | 1 | 3.60 | 3.60 | [Akkuteile, Germany](https://www.akkuteile.de/en/ifr-14500j-aa-600mah-3-2v-lifepo4-battery-button-top-unprotected_100111_1128) | Listed |
| 3 | Clear acrylic tube, 25 x 21 mm, 20 cm. Cut 149.3 mm for the handle and 40 mm for the first leak test. The second is a spare, because the handle may grow 8 mm | 1, buy 2 | 2.18 | 4.36 | [Evolution Shop, Catalonia](https://evolutionshop.cat/es/72-tubo-metacrilato-25x21-mm.html) | Listed |
| 4 | O-ring 18 x 1.5 mm, 70 Shore | 4 | 4.12 | 4.12 | [123Rodamiento, NBR](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-18x1.50-nbr70) or [EPDM](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-18x1.50-epdm70) | Listed |
| 5 | O-ring 3 x 1 mm for the shaft | 1 | 1.03 | 1.03 | [Same shop](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1-nbr70) | Listed |
| 6 | Stainless rod, 3 mm, 1 m | 0.1 | 0.15 | 1.50 | Local shop, or [Leroy Merlin](https://www.leroymerlin.es/productos/varilla-hierro-redondo-acero-inoxidable-3mm-longitud-1-metro-88312428.html). Not Comment Fer: about €37 delivery | Search |
| 7 | Ball bearing **MR63ZZ**, 3 x 6 x 2.5 mm | 4 | 7.80 | 11.52 | Share: [Tormodel, Spain](https://www.tormodel.com/rodamientos/2945-rodamiento-3x6x25-mr63zz.html), €1.95. You pay: [123Rodamiento](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/mr63-zz), €2.88, in the same parcel as the O-rings. Stainless [SMR63ZZ](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/smr63-zz-inox), €6.52, is better for a brush in use | Listed |
| 8 | For the crank: one MR52ZZ ball bearing, 2 x 5 x 2.5 mm, and one steel dowel pin, 2 x 8 mm | 1 set | 2.34 | 5.93 | Bearing: [NoSoloRodamientos](https://nosolorodamientos.com/1-hilera-de-bolas/570-rodamiento-dep-mr52-zz-2x5x25-.html), €1.99, or [123Rodamiento](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/mr52-zz), €3.93. Pin: [about €0.35](10-first-order.md#3-a-hardware-or-metal-shop), smallest order not checked | Bearing listed, pin estimate |
| 9 | Charging: [IKEA LIVBOJ charger](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/) 4.99, [15 mm receiver coil](https://www.digikey.fi/en/products/detail/wurth-electronics-inc/760308101219/732-9675-ND/5870482) 7.99. **Not yet tried together**, see the [review](08-design-review-3.md#charger-for-the-first-prototype) | 1 set | 12.98 | 12.98 | IKEA Spain and DigiKey | Listed; receiver coil from search |
| 10 | Handle board parts, with two thermistors: see [below](#board-parts) | 1 set | 4.17 | 25.39 | LCSC. Small parts come in packs of 20 to 100 | Listed |
| 11 | Cable plugs and wire for the cartridge, coil and cell | 1 set | 0.50 | 5.00 | LCSC | Estimate |
| 12 | Bare handle board, 4 layers | 1 | 1.50 | 15.00 | JLCPCB, five boards, for [bench tests only](08-design-review-3.md#verdict) | Estimate |
| 13 | Platinum silicone, food grade, 20 Shore A, 2 kg kit | 10 g | 0.60 | 58.08 | [Feroca, Spain](https://feroca.com/es/92-siliconas-de-platino-adicion), Easyl 925-FDA | Listed |
| 14 | Adhesive ePTFE vent patch, **10 mm**, IP67 or better | 1 | 0.60 | 10.00 | **No small pack found.** The case work found a [pack of 100](https://www.aliexpress.us/item/3256808954606325.html) listed as IP67 | Estimate |
| 15 | Insulating film between board and cell | 1 | 0.10 | 2.00 | Any | Estimate |
| 16 | M2 screws, 4 x 2 mm magnet, cell contacts | 1 set | 0.50 | 8.00 | [Supermagnete](https://www.supermagnete.es/) and any hardware shop | Estimate |
| 17 | PETG or ASA filament, about 87 g of parts by the slicer | 100 g | 2.00 | 20.00 | Any | Estimate |
| 18 | Silicone grease | 1 g | 0.10 | 5.00 | Any | Estimate |
| 19 | Slow epoxy and fine sandpaper, for the [printed crank](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/first-print.md#make-the-crank) and glued joints. An M2 x 3 mm set screw is only a spare | 1 set | 0.30 | 8.00 | Any hardware shop | Estimate |
| | **Total** | | **48.76** | **205.70** | | |

## What this means for the $25 goal

**We miss it.** €48.76 with VAT is €40.30, or $43.10, without VAT. It counts the slotted drive that is [being tested on the bench rig](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/home-build.md), not the older linkage with metal parts still drawn in the handle. The ball bearings added €5.60. Four stainless ones from the same shop as the O-rings would cost €26.08, so €14.56 more than steel ones from there. This assumes you make the metal crank, link and rocker yourself. We have no machine shop price. The previous version said €48.51, with our own dock. A brush with that dock would now cost about €54, if its chip can be bought at the price of the unconfirmed one.

[Ways to lower the cost](#ways-to-lower-the-cost) could bring it to about €40, or $35 without VAT.

**A first build costs far more than the share.** You pay about €206 because silicone, filament, boards and small electronic parts come in packs. Shipping from six or more shops comes on top.

## Ways to lower the cost

**Our recommendation is in [First order and sourcing check](10-first-order.md#our-cost-recommendation).** This section keeps the details. These are options, not decisions. The design has not changed, and none has been tried. Options that would weaken sealing or safety are listed separately as rejected.

### Cost per brush

Value of the parts in one brush, with VAT, before shipping, import charges and assembly.

| Version | 1 brush | Without VAT |
|---|---:|---:|
| First prototype, as listed | €48.76 | $43.10 |
| With the cheaper cell, O-rings and coil in the [cost recommendation](10-first-order.md#our-cost-recommendation) | about €40 | about $35 |

Making ten saves little on parts, because we found few volume discounts at this size. It mainly spreads the packs, parcels and assembly fees:

| Extra cost per brush | 1 brush | 10 brushes |
|---|---:|---:|
| Left-over packs, as listed | about €157 | small |
| Shipping, our estimate of €40 in total | €40 | €4 |
| Factory assembly of the handle board | €46 | €5 |

Assembly uses [JLCPCB's fees](https://jlcpcb.com/help/article/pcb-assembly-price): $8.18 setup, $1.53 stencil and $3.07 per special part type. We assumed ten special types. Hand assembly avoids it, but the board has chips with hidden pads, so it needs a hot plate or hot air. **A realistic figure for ten brushes with those three changes and one assembled board each is about €48 with VAT, plus import charges.** Factory assembly also avoids most left-over electronic parts. **The plan is to buy boards assembled** once five hand-built ones have passed their tests, because the hidden pads are hard to solder at home. For a single brush that adds about €46.

### Step 1: small changes

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| O-rings from [SEIN](https://www.sein.es/neum%C3%A1tica-hidr%C3%A1ulica-y-conducci%C3%B3n-de-fluidos/estanqueidad/juntas-t%C3%B3ricas/junta-t%C3%B3rica-18x1-5-28or15001800), €0.23 each with VAT | €3.20 | Same size and hardness. Delivery not checked, so only worth it for several brushes. **We first suggested HUG Technik here. That was a mistake:** it charges €24.99 plus VAT to deliver to Spain, and its page now says out of stock | Nothing |
| [TDK WR151580-48F2-G](https://www.digikey.com/en/products/detail/tdk-corporation/WR151580-48F2-G/8019506) receiver coil, $3.66, instead of [Würth 760308101219](https://www.digikey.fi/en/products/detail/wurth-electronics-inc/760308101219/732-9675-ND/5870482), €6.60 without VAT | €3.85 | 15 mm wide but listed 2.6 to 2.8 mm thick. The Würth coil is 0.6 mm thick and fits today | Case: `coil_rx_t` from 2.0 to 2.8 mm. Board: tuning capacitors for 27 µH, not 12 µH |

### Step 2: a saving that needs a test first

**Planned, not proven.** The [home-build review](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/home-build.md) wants this boot, because casting is hard at home. The case is still drawn with the cast one. The tube needs a new neck with a printed nipple, and a test in water.

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| Boot cut from [3 x 5 mm food-grade silicone tube](https://serveiestacio.com/es/tubo-de-silicona-alimentaria.html), sold by the metre in Barcelona, from €0.56 | €0.50, and **€57 on the first build** | No mould or casting. The wall is 1.0 mm, not 0.8. Hardness is not stated. The case work now calculates 0.4 to 2.0 N mm to twist it, close to the 1.1 of the cast boot. That replaces our earlier estimate of 5 to 7 times more. The sealing flange is lost, so the lower end needs a nipple and clamp | Case: new boot joint, and a longer free sleeve if it fits. Repeat the boot life and leak tests |

There is also a [Qi transmitter and receiver kit sold for toothbrushes](https://es.aliexpress.com/item/1005013585144901.html), 3 W at 5 V, for €9.71. It would replace both coils, the dock board and the receiver chip. Its sizes and safety functions are not stated, so ask the seller before planning around it.

### Receiver chip: now the IP6831

The NU1680 had no stock at JLCPCB. The handle board now uses the **IP6831**, from the same maker as the dock's IP6808. The notes below explain why, and the enable-pin options were not used: the board has a separate charger switch.

| Chip | Code | Price for one | Stock on 2026-12-25 | Notes |
|---|---|---:|---:|---|
| **IP6831** | C42411074 | $0.59 at LCSC, $0.42 at JLCPCB | 1,674 at LCSC, 599 at JLCPCB | Qi, 2 W, about 5 V, 400 mA, 3 x 3 mm QFN-16. Made for small coils |
| BQ51003 | C134093 | $1.66 | 346 | Qi, 2.5 W. Ball grid, hard to solder by hand |
| BQ51013B | C55663 | $4.07 | 2,993 | Qi, 5 W. Easy to buy, but seven times the price |
| NU1680 | | €14.49 for ten on [AliExpress](https://es.aliexpress.com/w/wholesale-NU1680.html) | Not checked | Used in the first drawing |

From the [IP6831 datasheet](https://datasheet.lcsc.com/datasheet/pdf/b20e0b0088de39783e989ce1991f6134.pdf?productCode=C42411074), version 1.13:

- It is **not** pin compatible with the NU1680.
- A 100k resistor sets the output to about 5 V, and the output pin's limit is 7 V. The charger's limit is 6.5 V, so **measure the output before fitting a cell**.
- Its enable pin is active low and accepts anything above 1.5 V as "off". The controller's cut-off pin could drive it directly, with no level shifter.
- If that is used, the dock-detect signal must come from the chip's rectifier pin. The output disappears when charging is cut. The rectifier can reach 18 V, so the divider must be recalculated.
- A cut-off inside the receiver chip is less independent than a separate switch. We would keep the separate switch if there is room.

The charger is already cheap. The [CN3158](https://jlcpcb.com/partdetail/C559032) costs about the same as the CN3058E. It has the same pins, on paper, and charges 2.5% slower, so it is a second source.

### Vent patch: three ways to buy one

| Source | Cost | Fit |
|---|---:|---|
| [ePTFE sheet sold for car headlamps](https://es.aliexpress.com/w/wholesale-eptfe-vent-sticker-waterproof-breathable-8mm.html), cut to size | €6.99 a sheet | Fits any size, but has no waterproof rating. Pass the leak test before trusting it |
| Ready-cut adhesive ePTFE vents on the same page, some listed as IP67 | €17 to €20 a pack | Check the size and count first |
| [Gore VE80814](https://ie.rs-online.com/web/p/enclosure-ventilation/0425413), pack of 50 | about €250 | Known quality, but listed as 8 x 14 mm, so it does not fit the 10.2 mm recess |

For prototypes we suggest the sheet. For anything used in water every day, use a rated patch.

### Motor without the crank

**Adopted.** Arnau chose a plain motor on 2026-12-25. It saves €1.90 against the €6.09 motor with a crank. In return, you [make the crank](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/first-print.md#make-the-crank). It is printed and glued to the 2 mm shaft. The bench rig will show if that is strong enough for daily use.

### Rejected, because they weaken safety or sealing

- Charging contacts through the wall: cheapest, but they add leak paths and corrode.
- Bare Qi modules, [from €2.79](https://es.aliexpress.com/w/wholesale-modulo-transmisor-qi-5w-pcba-bobina-5v.html): €2.20 cheaper than the certified charger, but with no proof that they detect metal objects.
- Simple coil sets without Qi, €4 to €8: we found no sign that they detect metal objects.
- One O-ring per end, no vent, no fuse, one thermistor, or a flat-top or unbranded cell.

## Board parts

The full list, with codes, prices and stock, is the board thread's [bom.csv](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/electronics/bom.csv). Prices were read from LCSC on 2026-12-25, in dollars without VAT.

| Group | Per brush | If bought in the listed packs |
|---|---:|---:|
| Handle board | $3.58 | $21.92 |
| Dock board, **without its main chip** | $2.10 | Not recalculated |
| Dock thermistor and thermal switch | $1.09 | $1.09 |
| Two thermistors | $0.10 | $0.52 |
| Dock coil | $4.68 | $4.68 |

The parts that matter most:

| Part | Code | $ |
|---|---|---:|
| DRV5053RA button sensor | C2654960 | 0.872 |
| IP6831 receiver | C42411074 | 0.591 |
| HR8833MTE motor driver | C128666 | 0.363 |
| CN3058E charger | C112011 | 0.239 |
| R4 motor current resistor, **0.080 ohm**, 1 W, 1206. Do not substitute another value | C2924519 | 0.070 |
| PY32F002AW15U6 controller | C5291740 | 0.221 |
| HY2112-**BB** protection. Prototypes only, see the [review](07-design-review-2.md#the-open-questions) | C161942 | 0.133 |
| FS8205A switch pair | C2830320 | 0.050 |
| IP6808 dock transmitter. **Do not buy:** only an unconfirmed version is sold | C515682 | 1.121 |

The dock coil had only 6 in stock.

## Buying from Spain

- **Parcels from outside the EU cost extra.** [Correos says](https://www.correos.es/es/en/customer-service/customs-information/arancel-para-envios-de-bajo-valor-en-la-ue) each type of item in a parcel up to €150 now pays €3 duty, plus €2 since 1 November 2026. So the €6 motor may cost about €11. This affects the motor, chips and boards most, so put them in few, larger orders.
- **Lithium cells** ship by ground from EU shops. Akkuteile lists mainland Spain, but not the Canary Islands, Ceuta or Melilla.
- **Tube:** acrylic is easy to buy and fine for leak tests, but it cracks more easily than polycarbonate. [Demetacrilato](https://www.demetacrilato.com/tubos-de-policarbonato/) lists polycarbonate in 25 x 21 mm, in lengths of 2 m or more, without a price.
- **Cell:** the Akkuteile cell guarantees only 480 mAh, so expect about a fifth less run time than the brief's 600 mAh figure.

## Order in this sequence

1. **Now, about €32 plus delivery:** the [first order](10-first-order.md#first-order-by-shop), grouped by shop. It covers the seal test and the bench rig: tube, O-rings, ball bearings, rod, dowel pin and one motor. With the [first print](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/first-print.md), these also allow the head-size test.
2. **For the bench rig,** from a local shop: steel pins, grease and a cable tie. You also need a bench supply with an adjustable current limit. Printed links are fine here.
3. **After the shaft and neck are measured, and the rig has run:** silicone, and metal for the link and rocker.
4. **After the leak test:** handle board, its parts, receiver coil and charger. Test charging before anything else. Do not order the dock board.
5. **Last:** the cell. It is not needed until [stage 4](04-safety-and-waterproofing.md#stage-4-real-cell) of the test plan.

Not included: the brush head, a certified USB supply, tools, and test equipment. To program the board you also need a [debug probe with a reset wire](10-first-order.md#debug-probe-for-the-handle-board).

## Cartridge B, Sonicare-type

Use the main list, but leave out items 1, 5, 7, 8 and 19. Keep the rod, item 6. Add:

| Part | Qty | € with VAT | Where | Basis |
|---|---:|---:|---|---|
| 16 mm sonic motor | 1 | 5.66 | [NFP](https://nfpshop.com/product/16mm-3-7v-dc-sonic-motor-low-nosie-model-nfp-161242-020-02-used-as-electric-toothbrush-motor), $5 | Listed |
| Metal collar, 8 mm, to join the shaft end to the motor | 1 | 1.00 | Any hardware shop | Estimate |
| O-ring 10 x 1.5 mm, between the motor bay and the front | 1 | 1.03 | [123Rodamiento](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-10x1.50-nbr70) | Listed |
| O-ring 3 x 1.5 mm for the shaft. Cartridge A uses 3 x 1 mm | 1 | 1.03 | [Same shop](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1.50-nbr70) | Listed |
| M2 x 8 screws, which hold the front | 3 | 0.10 | Any hardware shop | Estimate |
| ID resistor, 3.3 kohm 1%, instead of 10 kohm | 1 | under 0.01 | LCSC | Estimate |

A brush with only cartridge B comes to about **€42**, against €49 with cartridge A.

The front of cartridge B now comes off its [motor bay](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/interface.md#cartridge-space). Another sonic brand would need only a new front, shaft end and boot. The extra joint is one more place to leak, so include it in the leak test.
