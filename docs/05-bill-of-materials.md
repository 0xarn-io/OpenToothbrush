# Bill of materials

The one priced parts list for OpenToothbrush. Other documents point here. It covers one handle with the **display, touch controls and Bluetooth**, **cartridge A (Oral-B classic)** and a bought charger. There is no simpler version any more: Arnau dropped it on 2026-12-25. **Our own dock is no longer needed.** Arnau dropped it on 2026-12-25, so the brush charges on a [bought Qi pad](#qi-pads-and-the-receiver-coil).

Checked 2026-12-25, for delivery to mainland Spain. **Nobody has bought or built from this list.** Prices are in euros with 21% VAT, before shipping and import charges. We used the European Central Bank rate of €1 = $1.0695.

- **Listed:** we read the price on the seller's page or in the JLCPCB parts catalogue.
- **Search:** the price came from a search summary, not the page.
- **Estimate:** our guess. Check before ordering.

**The case is being redrawn, with a housing printed in resin.** On 2026-12-25 Arnau dropped the bought tube. **Changed on 2026-12-26:** Arnau chose a common [130 toy motor](10-first-order.md#4-amazones-the-motor-and-its-gear), with one pair of gears, and a [1.3 inch screen](11-display-version-parts.md#display) instead of the pressure light. The [strain gauge](11-display-version-parts.md#strain-gauge) stays. Arnau also chose [touch controls only](11-display-version-parts.md#touch-controls): no buttons, no rubber pad and no hole. **Provisional: Arnau has not approved the new shape yet.** Both boards are drawn in [draft PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11), but [neither is ready to order](#before-ordering-the-boards). Sizes can still change, so do not buy O-rings, boards or resin yet.

## Parts for one brush

**Arnau prefers Amazon.** The parts marked "Amazon.es" below can come from there. Their prices were **seen in search results on 2026-12-26**, not on the product pages, and the totals count them only for the motor, its pinion, the screen and the larger ball bearings. [Links and what to check](10-first-order.md#parts-from-amazones).

"Share" is the value of what goes into one brush. "You pay" is the smallest order that gets you the part.

| # | Part | Qty | Share € | You pay € | Where | Basis |
|---:|---|---:|---:|---:|---|---|
| 1 | **130 toy motor**, metal can, 2 mm shaft, **about 15,000 rpm at 3 V** with no load | 1 | 0.66 | 6.59 | [JZK, pack of 10, Amazon.es](https://www.amazon.es/JZK-El%C3%A9ctrico-Juguete-Velocidad-Juguetes/dp/B09TRFBSFV). [How to choose and check one](10-first-order.md#4-amazones-the-motor-and-its-gear) | Search |
| 2 | 14500 LiFePO4 cell, 600 mAh, **button top**. **Never use a 3.7 V cell of the same size:** it is not safe with our charger settings | 1 | 3.60 | 3.60 | [Akkuteile, Germany](https://www.akkuteile.de/en/ifr-14500j-aa-600mah-3-2v-lifepo4-battery-button-top-unprotected_100111_1128) | Listed |
| 3 | Resin for the housing, [Tough 1500 V2, Form Studio 1 version](#resin-for-the-housing), about 85 ml with supports and waste. The drawn parts are 58 ml: body 37, neck 2, motor holder 12 and chassis 6. The last two can also be PETG. The ring gear for the motor adds very little. It needs the Resin Tank Pro, €95.59, a tool that is not in the total | 85 ml | 8.13 | 95.59 | [Formlabs, 1 L](https://formlabs.com/eu/products/materials/form-studio-1/) | Price listed, amount estimated |
| 4 | O-ring 23 x 1.5 mm, 70 Shore, for the front plug. **Wait until the new body is approved** | 2 | 2.06 | 2.06 | 123Rodamiento, [NBR](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-23x1.50-nbr70) or [EPDM](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-23x1.50-epdm70) | Listed |
| 5 | O-ring 3 x 1 mm for the shaft | 1 | 1.03 | 1.03 | [Same shop](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1-nbr70) | Listed |
| 6 | Stainless rod, 3 mm, 1 m | 0.1 | 0.15 | 1.50 | Local shop, or [Leroy Merlin](https://www.leroymerlin.es/productos/varilla-hierro-redondo-acero-inoxidable-3mm-longitud-1-metro-88312428.html). Not Comment Fer: about €37 delivery | Search |
| 7 | Ball bearing **MR63ZZ**, 3 x 6 x 2.5 mm: for the brush shaft, in two pairs | 4 | 3.48 | 8.69 | [Linel, pack of 10, Amazon.es](https://www.amazon.es/Linel-Rodamientos-Miniatura-3x6x2-5mm-fabricaci%C3%B3n/dp/B08V15YSF9), steel. Without Amazon: [123Rodamiento](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/mr63-zz), €2.88 each. Stainless [SMR63ZZ](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/smr63-zz-inox), €6.52 each, is better for a brush in use | Search |
| 8 | For the gear shaft and crank: **three MR52ZZ ball bearings**, 2 x 5 x 2.5 mm, one **hardened** steel pin 2 x 14 mm and one steel pin 2 x 6 mm | 1 set | 6.67 | 20.89 | Bearings: [sourcing map, pack of 10, Amazon.es](https://www.amazon.es/sourcing-map-Rodamiento-Rodamientos-Protecci%C3%B3n/dp/B07P2DLKWL), €18.89. Without Amazon: [123Rodamiento](https://www.123rodamiento.es/rodamiento-cojinete/rodamiento-bola/una-hilera/mr52-zz), €3.93 each. Pins: [a local bearing shop](10-first-order.md#3-a-hardware-or-metal-shop) | Bearings search, pins estimated at €0.50 each |
| 9 | Charging: [IKEA LIVBOJ charger](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/) 4.99, 22 mm receiver coil, [TDK WR222230-26M8-G](https://www.lcsc.com/product-detail/C3606555.html), 4.98. **Its place in the back is a proposal that Arnau has not confirmed.** Coil and pad have **not been tried together**, see the [review](08-design-review-3.md#charger-for-the-first-prototype) | 1 set | 9.97 | 9.97 | IKEA Spain and LCSC, 28 coils in stock | Listed |
| 10 | Handle board parts, with one 10k B3950 1% thermistor and the gauge amplifier: see [below](#board-parts). The touch chip is in row 21 | 1 set | 7.95 | 26.12 | LCSC. Small parts come in packs of 20 to 100 | Listed |
| 11 | Short wires for the display, motor, coil, cell and force sensor. All are soldered | 1 set | 0.50 | 5.00 | LCSC | Estimate |
| 12 | Bare main board, 17 x 105.5 mm, 1 mm thick, 2 layers. **Do not order yet,** see [below](#before-ordering-the-boards) | 1 | 1.00 | 5.00 | JLCPCB, five boards | Estimate |
| 13 | Platinum silicone, food grade, 20 Shore A, 2 kg kit | 10 g | 0.60 | 58.08 | [Feroca, Spain](https://feroca.com/es/92-siliconas-de-platino-adicion), Easyl 925-FDA | Listed |
| 14 | Adhesive ePTFE vent patch, **10 mm**, IP67 or better | 1 | 0.60 | 10.00 | **No small pack found.** The case work found a [pack of 100](https://www.aliexpress.us/item/3256808954606325.html) listed as IP67 | Estimate |
| 15 | Insulating film between board and cell | 1 | 0.10 | 2.00 | Any | Estimate |
| 16 | M2 screws and cell contacts | 1 set | 0.40 | 5.00 | Any hardware shop. Screws also on [Amazon.es](10-first-order.md#parts-from-amazones) | Estimate |
| 17 | PETG or ASA filament, about 72 g for the brush and 30 g for the stand on the Qi pad, by the slicer | 100 g | 2.00 | 20.00 | Any | Estimate |
| 18 | Silicone grease | 1 g | 0.10 | 5.00 | [Amazon.es](https://www.amazon.es/Kor4u-Glissa-lubricante-potable-silicona/dp/B07H3XG6XT), €5.95, or any other | Estimate |
| 19 | Slow epoxy and fine sandpaper, for the [printed crank](../hardware/first-print.md#make-the-crank) and glued joints. An M2 x 3 mm set screw is only a spare | 1 set | 0.30 | 8.00 | Any hardware shop. Epoxy also on [Amazon.es](10-first-order.md#parts-from-amazones) | Estimate |
| 20 | Display: complete [1.3 inch OLED module](11-display-version-parts.md#display), 64 x 128, white on black, SH1107 chip, I2C. **Its size is not stated: measure it before printing the body** | 1 | 5.50 | 5.50 | [Senzooe, Amazon.es](https://www.amazon.es/M%C3%B3dulo-pantalla-vertical-pulgadas-Display/dp/B0C745GDFD). A search showed about €6 delivery on top | Search |
| 21 | Touch board, 19 x 24.4 mm, 0.8 mm thick, 2 layers: Microchip [MTCH2120-V/REB](11-display-version-parts.md#touch-controls), €3.58, six resistors, two capacitors and the bare board. **Do not order yet,** see [below](#before-ordering-the-boards). It has to be bought assembled, for a fee of about €14 that is not in this total | 1 set | 4.61 | 8.58 | [LCSC](https://www.lcsc.com/product-detail/C45606479.html), 128 in stock. The small parts come from the packs in row 10. DigiKey may have the chip for about $1 | Parts listed, bare board estimated |
| 22 | TPU filament, for the [grip sleeve](11-display-version-parts.md#soft-grip), 12.1 ml, and the thermistor's plug. **Choose a brand whose maker shows skin-contact tests,** such as Siraya Tech Flex TPU 85A | 17 g | 0.76 | 44.99 | [3DPrima, 1 kg](https://www.3dprima.com/filament-resin/filaments/flex/others/siraya-tech-flex-tpu-85a_32556_17081). It was out of stock when we looked. Amazon.es: [clear €31.34](https://www.amazon.es/Siraya-Tech-Flex-TPU-Filamento/dp/B0CVXF33Z1), [black €42.99](https://www.amazon.es/Siraya-Tech-Flexibilidad-Resistencia-Resistente/dp/B0CP213ZMG) | Price listed, amount estimated |
| 23 | Pinion for the motor: **9 teeth, module 0.5, 2 mm tight hole**, 5.5 mm across, 5 mm long, plastic. Cut it to 3 mm. It drives a printed ring with 22 teeth | 1 | 0.68 | 6.79 | [QUARKZMAN 092AA, pack of 10, Amazon.es](https://www.amazon.es/QUARKZMAN-Engranajes-Pl%C3%A1stico-Engranaje-Reducci%C3%B3n/dp/B0CYLKK7M7) | Listed, from a screenshot |
| 24 | Strain gauge, full bridge, 350 ohm, [BF350-3EB](11-display-version-parts.md#strain-gauge). **The name must say 3EB.** The BF350-3AA is a single gauge and does not fit this design | 1 | 1.61 | 8.06 | [AliExpress](https://es.aliexpress.com/item/1005010445048863.html), pack of 5 | Listed |
| 25 | Aluminium flat bar, 10 x 2 mm, 1 m. A 21 mm piece carries the gauge. The shop does not state the alloy, so [check it](11-display-version-parts.md#gauge-and-strip) | 1 | 0.10 | 2.19 | [Leroy Merlin](https://www.leroymerlin.es/productos/plano-de-aluminio-gris-alt-0-2-x-an-1-x-l-100-cm-80109372.html) | Listed |
| 26 | Thin superglue for the strain gauge | 1 drop | 0.05 | 3.00 | Any hardware shop | Estimate |
| 27 | Clear resin, Alpha Clear, about 10 ml, for the window, 21.6 x 61.2 x 2 mm, drawn as 2.5 ml. **Not agreed yet.** The backup for the window is a [glued clear sheet](#resin-for-the-housing) | 10 ml | 0.44 | 43.56 | [Formlabs, 1 L](https://formlabs.com/eu/products/materials/form-studio-1/) | Price listed, amount estimated |
| | **Total** | | **63.05** | **416.79** | | |

## What this means for the $25 goal

**We miss it.** One brush costs **€63.05 with VAT**. That is €52.11, or about $56, without VAT, so more than twice the goal. The strain gauge and its amplifier add about €4 of it. The touch sensor costs about €0.80 more than the joystick sensor it replaces. The motor, pinion and bearings are counted from Amazon packs of ten, so one brush pays for a tenth of a pack. The total counts the slotted drive that is [being tested on the bench rig](../hardware/home-build.md), not the metal crank still drawn in the handle. Four stainless MR63ZZ would cost €26.08, so about €17 more than the pack of steel ones. You print the crank and rocker yourself. The dropped version without a display came to €48.76. Dropping our own dock does not change the total, because the list already counted a bought charger.

[Ways to lower the cost](#ways-to-lower-the-cost) could bring it to about €61, or $54 without VAT.

**A first build costs far more than the share.** You pay about €417, and €139 of that is two full litres of resin. Arnau already has the Tough 1500, €95.59. The rest is high because silicone, filament, boards and small electronic parts come in packs. Shipping from six or more shops comes on top.

## Ways to lower the cost

**Our recommendation is in [First order and sourcing check](10-first-order.md#our-cost-recommendation).** This section keeps the details. These are options, not decisions. The design has not changed, and none has been tried. Options that would weaken sealing or safety are listed separately as rejected.

### Cost per brush

Value of the parts in one brush, with VAT, before shipping, import charges and assembly.

| Version | 1 brush | Without VAT |
|---|---:|---:|
| First prototype, as listed | €63.05 | $55.73 |
| With the cheaper cell in the [cost recommendation](10-first-order.md#our-cost-recommendation) | about €61 | about $54 |

Making ten saves little on parts, because we found few volume discounts at this size. It mainly spreads the packs, parcels and assembly fees:

| Extra cost per brush | 1 brush | 10 brushes |
|---|---:|---:|
| Left-over packs, as listed | about €350 | small |
| Shipping, our estimate of €40 in total | €40 | €4 |
| Factory assembly of the main board, current parts | about €84 | about €8 |
| Factory assembly of the touch board | about €14 | about €1 |

Assembly uses [JLCPCB's fees](https://jlcpcb.com/help/article/pcb-assembly-price): $8.18 setup, $1.53 stencil and $3.07 per special part type. **21 part types on the main board and one on the touch board count as special.** We checked them on 2026-12-25, and took off the two that went with the lights. Our earlier figure of €46 assumed ten. Hand assembly avoids it, but the board has chips with hidden pads, so it needs a hot plate or hot air. **A realistic figure for ten brushes with the cheaper cell and both boards assembled is about €75 with VAT, plus import charges.** Factory assembly also avoids most left-over electronic parts. **The plan is to buy boards assembled** once five hand-built ones have passed their tests, because the hidden pads are hard to solder at home. For a single brush the main board adds about €84. The display is soldered on by hand afterwards.

### Step 1: small changes

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| [Enerprof cell](https://enerprof.de/en/products/enerpower-14500-aa-3-2v-600-mah-2c-iec-button-top-nuppel), €1.99, instead of €3.60 | €1.61 | Delivery to Spain is not checked | Nothing, if its datasheet and size match |

### Step 2: a saving that needs a test first

**Planned, not proven.** The [home-build review](../hardware/home-build.md) wants this boot, because casting is hard at home. The case is still drawn with the cast one. The tube needs a new neck with a printed nipple, and a test in water.

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| Boot cut from [3 x 5 mm food-grade silicone tube](https://serveiestacio.com/es/tubo-de-silicona-alimentaria.html), sold by the metre in Barcelona, from €0.56 | €0.50, and **€57 on the first build** | No mould or casting. The wall is 1.0 mm, not 0.8. Hardness is not stated. The case work now calculates 0.4 to 2.0 N mm to twist it, close to the 1.1 of the cast boot. That replaces our earlier estimate of 5 to 7 times more. The sealing flange is lost, so the lower end needs a nipple and clamp | Case: new boot joint, and a longer free sleeve if it fits. Repeat the boot life and leak tests |

There is also a [Qi transmitter and receiver kit sold for toothbrushes](https://es.aliexpress.com/item/1005013585144901.html), 3 W at 5 V, for €9.71. It would replace the pad, the receiver coil and the receiver chip. Its sizes and safety functions are not stated, so ask the seller before planning around it.

### The dark strip

**Only for the older handle.** The new one has a clear window instead. The older [grip](../hardware/plus.md#printing) needs a 1 mm dark strip over the display. Our two searches on 2026-12-25 found clear sheet in Spanish shops, but no smoked sheet of 1 mm in a small size.

*Suggested, not tried:* cut the strip from clear 1 mm acrylic or polycarbonate, and stick dark car window film on its inner side. Test how bright the display looks through it before cutting more.

### Qi pads and the receiver coil

**No pad has been tried with our coil.** "Any Qi pad" is the aim, not a promise.

| Charger | Price | Size | What we know |
|---|---:|---|---|
| **First test, at home:** [IKEA LIVBOJ](https://www.ikea.com/es/es/p/livboj-cargador-inalambrico-blanco-50457488/) | €4.99 | 91 x 10 mm | [Manual](https://www.ikea.com/es/es/manuals/livboj-cargador-inalambrico-blanco__AA-2342324-3-2.pdf): certified to Qi 1.3.3 BPP. Its light goes off when charging is complete and flashes on an error. Some buyers say it does not find their phone |
| **Second test, for travel:** [IKEA VÄSTMÄRKE](https://www.ikea.com/us/en/p/vaestmaerke-wireless-charger-30618425), the round one | About €10, [seen in the Canary Islands shop](https://www.islas.ikea.es/lapalma/es/pd/vastmarke-cargador-inalambrico-art-10598211) | About 6 x 3 cm | Certified to Qi 2.0, both BPP and the magnetic profile. It has its own 1.2 m cable. Mainland price and stock not checked |
| Samsung watch puck | Not checked | Small | **Do not plan on it.** Samsung sells it for its watches only. Recent watches [do not take ordinary Qi pads](https://www.androidcentral.com/does-samsung-galaxy-watch-4-support-qi-wireless-charging). We found no test of the puck with other devices |
| Apple Watch puck | | Small | **Will not work.** Apple Watch uses [its own method, not Qi](https://www.belkin.com/products/wireless-chargers/apple-watch-chargers/) |

**The coil matters more than the pad.** We calculated how much voltage each receiver coil picks up from a typical 50 mm pad coil, 5 mm away and centred, compared with a phone's coil. The calculation is in air, with estimated windings and no ferrite, so use it only to compare.

| Receiver coil | Size | Voltage, phone = 100% | Price and stock |
|---|---|---:|---|
| Würth 760308101219, in the list before | 15 mm round, 0.6 mm thick | about 30% | €7.99 |
| [TDK WR222230-26M8-G](https://www.lcsc.com/product-detail/C3606555.html), **in the list now** | 22 mm round, 0.87 mm thick, up to 2 W | about 80% | $4.40, 28 at LCSC |
| [Vishay IWAS3222CZEB190JF1](https://www.lcsc.com/product-detail/C3606533.html), 32 mm long | 32 x 22 mm, up to 3.0 mm thick with its shield and wires | about 75% | $5.18, 24 at LCSC |

- **A larger coil makes "any pad" far more likely.** The 22 mm and 32 mm coils come out about equal, because the winding on the long one is only about 30 x 17 mm. By the same calculation, either gets about 1.8 times as much voltage at 7 mm as the 15 mm coil gets at 3 mm.
- **Try the 22 mm coil first.** It is 2 mm thinner and cheaper. It fits the back, so the brush can charge lying down. In the base it needs a wider pocket than the 16 mm drawn now. Its thin ferrite may screen the steel cell less well than the thick shield of the long coil, so test it with the cell can in place.
- **The main board's order files now have tuning capacitors calculated for the 22 mm coil,** so do not combine that board with another coil. Keep the coil's ferrite between it and the cell, and keep both away from the antenna.
- **Leave a magnet out of the brush.** A magnet is metal, so it can warm up in the field, look like a foreign object to the pad, or weaken the ferrite. This is our reasoning, not a test. A printed stand does the same job.
- **When the cell is full,** the pad may switch off and not start again until the brush is lifted. Our firmware also waits for that.

**Only a test can show:** whether a pad starts at all, how far off centre it still works, whether the pad takes our metal parts for a coin, whether the voltage stays below 6.5 V, how warm the cell gets, and what the pad does when the cell is full. Test with a bench load first, not a cell.

### Receiver chip: now the IP6831

The NU1680 had no stock at JLCPCB. The handle board now uses the **IP6831**. The notes below explain why, and the enable-pin options were not used: the board has a separate charger switch.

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
- If that is used, the signal that detects the charger must come from the chip's rectifier pin. The output disappears when charging is cut. The rectifier can reach 18 V, so the divider must be recalculated.
- A cut-off inside the receiver chip is less independent than a separate switch. We would keep the separate switch if there is room.

The charger is already cheap. The [CN3158](https://jlcpcb.com/partdetail/C559032) costs about the same as the CN3058E. It has the same pins, on paper, and charges 2.5% slower, so it is a second source.

### Vent patch: three ways to buy one

| Source | Cost | Fit |
|---|---:|---|
| [ePTFE sheet sold for car headlamps](https://es.aliexpress.com/w/wholesale-eptfe-vent-sticker-waterproof-breathable-8mm.html), cut to size | €6.99 a sheet | Fits any size, but has no waterproof rating. Pass the leak test before trusting it |
| Ready-cut adhesive ePTFE vents on the same page, some listed as IP67 | €17 to €20 a pack | Check the size and count first |
| [Gore VE80814](https://ie.rs-online.com/web/p/enclosure-ventilation/0425413), pack of 50 | about €250 | Known quality, but listed as 8 x 14 mm, so it does not fit the 10.2 mm recess |

For prototypes we suggest the sheet. For anything used in water every day, use a rated patch.

### Motor: from the FF-180SH to a 130

**Adopted.** On 2026-12-26 Arnau chose a common 130 toy motor, because it is easy to replace. It needs one pair of gears, which the FF-180SH-2290 did not. [How the two compare](02-design-brief.md#motor-and-gears). You still [make the crank](../hardware/first-print.md#make-the-crank) yourself. The case is now drawn for it, as a draft in [PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11). **The bench rig is still drawn for the FF-180SH.**

### Rejected, because they weaken safety or sealing

- Charging contacts through the wall: cheapest, but they add leak paths and corrode.
- Bare Qi modules, [from €2.79](https://es.aliexpress.com/w/wholesale-modulo-transmisor-qi-5w-pcba-bobina-5v.html): €2.20 cheaper than the certified charger, but with no proof that they detect metal objects.
- Simple coil sets without Qi, €4 to €8: we found no sign that they detect metal objects.
- One O-ring per end, no vent, no fuse, no thermistor on the cell, or a flat-top or unbranded cell.

## Board parts

Counted from the parts lists of the two boards in [draft PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11): 94 parts of 45 types on the main board, and 9 parts of 5 types on the touch board. **Both are drafts, and nobody has built them.** Prices are for the smallest pack at LCSC on 2026-12-25, in dollars without VAT.

| Group | Per brush | If bought in the listed packs |
|---|---:|---:|
| Main board, with the gauge amplifier | $6.98 | $22.57 |
| Touch board. Its small parts are the same as on the main board, so only the chip adds to the packs | $3.19 | $3.17 |
| One thermistor for the cell, [C13879](https://www.lcsc.com/product-detail/C13879.html) | $0.05 | $0.52 |

Three parts were short that day. LCSC had 56 of the main chip, and JLCPCB had 215. LCSC also had 40 of the 10 µF capacitor C19702 and none of the 22 µF capacitor C45783. JLCPCB had millions of both.

**Do not swap the thermistor for another type.** The [charging limits](04-safety-and-waterproofing.md#one-thermistor-on-the-cell) depend on it.

### Before ordering the boards

**Do not order either board yet.** On 2026-12-25 Claude checked both designs in [draft PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11) on a computer, against the firmware, the datasheets and Microchip's design guide. No person has reviewed them, and nobody has built them.

- **Both boards:** the wiring is right. KiCad finds no errors, and the copper in the order files matches the drawings.
- **The touch board was changed the same day.** Ground was too close to the lower touch pad. The new layout has shield copper there, and ground, supply and data lines are now more than 1 mm from every pad, as Microchip asks. Four pad lines still pass behind other pads, so touching one pad may show a little on another. Test that on a real board.
- **Main board:** we found nothing to change. **After that check,** the two lights were removed and the motor changed, so it needs another look. The antenna and the charging coil still have to be tuned on a real board.
- **Before assembly,** compare the direction of every part in the factory's preview. Nobody has done that yet.

**The dock board is no longer needed. Do not order or build it.** The older [bom.csv](../hardware/electronics/bom.csv) still lists its parts, so skip those.

The parts that matter most:

| Part | Code | $ |
|---|---|---:|
| MTCH2120-V/REB touch chip, on its own small board | C45606479 | 3.168 |
| ESP8684H4X controller with Bluetooth. **Only 56 in stock at LCSC** | C48929155 | 1.408 |
| TPS63900 3.3 V supply | C1518762 | 1.003 |
| IP6831 receiver | C42411074 | 0.591 |
| HR8833MTE motor driver | C128666 | 0.363 |
| CN3058E charger | C112011 | 0.239 |
| R4 motor current resistor, **0.080 ohm**, 1 W, 1206. Do not substitute another value | C2924519 | 0.070 |
| HY2112-**BB** protection. Prototypes only, see the [review](07-design-review-2.md#the-open-questions) | C161942 | 0.133 |
| FS8205A switch pair | C2830320 | 0.050 |
| NAU7802SGI strain gauge amplifier | C2614351 | 1.949 |
| Antenna | C2916136 | 0.141 |

Backups for the new parts are in [parts for the display version](11-display-version-parts.md).

## Resin for the housing

Checked 2026-12-25. Prices include 21% VAT, without delivery. We assume a Formlabs Form Studio 1, whose [build volume](https://formlabs.com/products/form-studio-1-complete-package/) of 200 x 125 x 235 mm fits the handle upright. **No housing has been printed or tested.**

| | Alpha Clear | Tough 1500 V2, Form Studio 1 version |
|---|---|---|
| [Price, 1 L](https://formlabs.com/eu/products/materials/form-studio-1/) | €43.56 | €95.59, and it needs the [Resin Tank Pro](https://formlabs.com/eu/products/form-studio-resin-tank-pro/), €95.59 |
| Look | Clear, 83% of light through 2 mm | Grey, so it needs a separate clear window |
| Impact strength, unnotched Izod | 119 J/m | 910 J/m |
| Impact strength, notched Izod | 39 J/m | 42 J/m |
| Stretch before it breaks | 32% | 155% |
| Softens at, 0.45 MPa | 57 °C | 66 °C |
| Water taken up in 24 h | Not stated | 0.21%, for a 1 cm cube |
| Maker on skin contact | Long-term, once washed and cured | Passed ISO 10993-5 and 10993-10 |
| Data sheet | [Formlabs](https://formlabs.com/materials/tds/alpha-clear-resin/) | [Formlabs](https://formlabs-media.formlabs.com/datasheets/25011041-TDS-ENUS-0.pdf), tested on a Form 4 |

- **The plan:** a grey body in Tough 1500, because it survives knocks far better. Arnau has this resin. The screen window is the one clear part, printed in Alpha Clear.
- **Joining the window,** Arnau's idea: wash and dry the window and the body, brush a little liquid clear resin on the ledge, press the window in, and cure them together. Light reaches the joint through the window. **We found no test of this joint,** so print a small test cup and leave it under water first.
- **The two resins cure differently.** [Formlabs lists](https://formlabs.com/support/form-studio-wash-cure-time-settings/) 5 minutes for Alpha Clear and 25 for Tough 1500. Our suggestion, not tried: cure both for 5 to 10 minutes, cover the window with foil, then finish.
- **Backup without clear resin:** a window cut from 2 mm clear acrylic, glued with slow epoxy. [Planchas de Plástico](https://planchasdeplastico.es/producto/metacrilato-XT-transparente-2-mm/) lists it from €9.06, from search. The size is the same as the printed window. This way needs no clear resin at all.
- **Round every inside corner.** A notch takes away most of the tough resin's advantage.
- **Neither resin is rated by its maker for contact with the mouth,** as far as we found. See the [safety plan](04-safety-and-waterproofing.md#mouth-skin-and-moving-parts).
- **The window.** [Formlabs](https://formlabs.com/blog/3d-printing-transparent-parts-techniques-for-finishing-clear-resin/) wet-sands from 400 grit up to 3000 for gloss, or 12000 for a mirror. Flat windows can also get a thin, cured coat of the same resin. Full clarity by hand is very hard. A clear coat slows yellowing.
- **No resin printer?** [Imprimakers](https://imprimakers.com/en/3d-printing-prices/) in Valencia lists about €12 for a 25 cm³ part in white resin, so we guess €20 to €25 for a body, plus delivery. It lists no clear resin.

## Buying from Spain

- **Parcels from outside the EU cost extra.** [Correos says](https://www.correos.es/es/en/customer-service/customs-information/arancel-para-envios-de-bajo-valor-en-la-ue) each type of item in a parcel up to €150 now pays €3 duty, plus €2 since 1 November 2026. This affects the chips, boards and gauge most, so put them in few, larger orders.
- **Lithium cells** ship by ground from EU shops. Akkuteile lists mainland Spain, but not the Canary Islands, Ceuta or Melilla.
- **Cell:** the Akkuteile cell guarantees only 480 mAh, so expect about a fifth less run time than the brief's 600 mAh figure.

## Order in this sequence

1. **Now:** the motors and pinions from the [first order](10-first-order.md#4-amazones-the-motor-and-its-gear), because they are cheap and need checking. **After the rig is redrawn for the new motor:** the rest of the first order, about €47 in all, plus delivery. With the drive parts of the [first print](../hardware/first-print.md), these also allow the head-size test. The leak test waits for the new housing.
2. **For the bench rig,** from a local shop: steel pins, grease and a cable tie. You also need a bench supply with an adjustable current limit. Printed links are fine here.
3. **After the shaft and neck are measured, and the rig has run:** silicone, and metal for the link and rocker.
4. **After the leak test:** handle board, its parts, the display, receiver coil and charger, once the [board is ready](#before-ordering-the-boards). Test charging before anything else.
5. **Last:** the cell. It is not needed until [stage 4](04-safety-and-waterproofing.md#stage-4-real-cell) of the test plan.

Not included: the brush head, a certified USB supply, tools, and test equipment. To program the board you also need a [3.3 V serial adapter](10-first-order.md#programming-the-handle-board).

## Cartridge B, Sonicare-type

Use the main list, but leave out items 1, 5, 7, 8, 19 and 23. Keep the rod, item 6. Add:

| Part | Qty | € with VAT | Where | Basis |
|---|---:|---:|---|---|
| 16 mm sonic motor | 1 | 5.66 | [NFP](https://nfpshop.com/product/16mm-3-7v-dc-sonic-motor-low-nosie-model-nfp-161242-020-02-used-as-electric-toothbrush-motor), $5 | Listed |
| Metal collar, 8 mm, to join the shaft end to the motor | 1 | 1.00 | Any hardware shop | Estimate |
| O-ring 10 x 1.5 mm, between the motor bay and the front | 1 | 1.03 | [123Rodamiento](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-10x1.50-nbr70) | Listed |
| O-ring 3 x 1.5 mm for the shaft. Cartridge A uses 3 x 1 mm | 1 | 1.03 | [Same shop](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1.50-nbr70) | Listed |
| M2 x 8 screws, which hold the front | 3 | 0.10 | Any hardware shop | Estimate |
| ID resistor on the main board, 3.3 kohm 1%, instead of 10 kohm | 1 | under 0.01 | LCSC | Estimate |

A brush with only cartridge B comes to about **€59**, against about €63 with cartridge A. That assumes the same strain gauge, but its place in cartridge B has not been drawn.

The front of cartridge B now comes off its [motor bay](../hardware/interface.md#cartridge-space). Another sonic brand would need only a new front, shaft end and boot. The extra joint is one more place to leak, so include it in the leak test.
