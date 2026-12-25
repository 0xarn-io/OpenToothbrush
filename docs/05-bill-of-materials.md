# Bill of materials

The one priced parts list for OpenToothbrush. Other documents point here. It covers one handle with **cartridge A (Oral-B classic)** and its dock.

Checked 2026-12-25, for delivery to mainland Spain. **Nobody has bought or built from this list.** Prices are in euros with 21% VAT, before shipping and import charges. We used the European Central Bank rate of €1 = $1.0695.

- **Listed:** we read the price on the seller's page or in the JLCPCB parts catalogue.
- **Search:** the price came from a search summary, not the page.
- **Estimate:** our guess. Check before ordering.

## Parts for one brush

"Share" is the value of what goes into one brush. "You pay" is the smallest order that gets you the part.

| # | Part | Qty | Share € | You pay € | Where | Basis |
|---:|---|---:|---:|---:|---|---|
| 1 | Motor FF-180SH-2282 with brass crank | 1 | 6.09 | 6.09 | [AliExpress](https://es.aliexpress.com/item/1005006113128843.html) | Listed |
| 2 | 14500 LiFePO4 cell, 600 mAh, **button top** | 1 | 3.60 | 3.60 | [Akkuteile, Germany](https://www.akkuteile.de/en/ifr-14500j-aa-600mah-3-2v-lifepo4-battery-button-top-unprotected_100111_1128) | Listed |
| 3 | Clear acrylic tube, 25 x 21 mm, 20 cm | 1 | 2.18 | 2.18 | [Evolution Shop, Catalonia](https://evolutionshop.cat/es/72-tubo-metacrilato-25x21-mm.html) | Listed |
| 4 | O-ring 18 x 1.5 mm, 70 Shore | 4 | 4.12 | 4.12 | [123Rodamiento, NBR](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-18x1.50-nbr70) or [EPDM](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-18x1.50-epdm70) | Listed |
| 5 | O-ring 3 x 1 mm for the shaft | 1 | 1.03 | 1.03 | [Same shop](https://www.123rodamiento.es/junta-estanqueidad/junta/junta-torica/or-3x1-nbr70) | Listed |
| 6 | Stainless rod, 3 mm, 1 m | 0.1 | 0.14 | 1.39 | [Comment Fer, ships to Spain](https://www.commentfer.es/hierro-redondo-inox/605-varilla-redonda-acero-inoxidable-diametro-3-mm-3701102705851.html) | Listed |
| 7 | Plain bush, 3 x 4.5 x 3 mm, igus GSM-0304-03 | 2 | 2.88 | 22.26 | [ERIKS](https://shop.eriks.be/en/bearings-plain-bushes/straight-bushing-maintenance-free-iglidur-g-iglidur-g-series-gsm-pr2412787353808458/), pack of 10. [RS Spain](https://es.rs-online.com/web/p/rodamientos-lineales/6671419) sells 30 for about €43 | Search |
| 8 | Steel pins, 2 mm and 1 mm, and a 2.3 mm E-clip | 1 set | 0.70 | 3.00 | Any hardware shop | Estimate |
| 9 | Charging: dock parts 3.86, [30 mm dock coil](https://www.digikey.com/en/products/detail/tdk-corporation/WT303012-12F2-ID/6124580) 3.95, receiver chip 0.67, [15 mm receiver coil](https://www.digikey.fi/en/products/detail/wurth-electronics-inc/760308101219/732-9675-ND/5870482) 7.99 | 1 set | 16.47 | 19.00 | LCSC and DigiKey. Based on the uncommitted dock circuit; nobody has confirmed the coils | Chips listed; coils from search |
| 10 | Chips: see [below](#chips) | 1 set | 1.07 | 1.07 | JLCPCB or LCSC | Listed |
| 11 | Passives, LED, connectors | 1 set | 0.50 | 5.00 | LCSC | Estimate |
| 12 | Handle and dock boards | 1 set | 1.50 | 15.00 | JLCPCB, five of each | Estimate |
| 13 | Platinum silicone, food grade, 20 Shore A, 2 kg kit | 10 g | 0.60 | 58.08 | [Feroca, Spain](https://feroca.com/es/92-siliconas-de-platino-adicion), Easyl 925-FDA | Listed |
| 14 | Adhesive ePTFE vent patch, 8 mm, IP67 or better | 1 | 0.60 | 10.00 | **No small-quantity seller found** | Estimate |
| 15 | Resettable fuse, second thermistor, charger input switch, insulating film, dock thermal cut-out | 1 set | 0.50 | 3.00 | LCSC | Estimate |
| 16 | M2 screws, 4 x 2 mm magnet, cell contacts | 1 set | 0.50 | 8.00 | [Supermagnete](https://www.supermagnete.es/) and any hardware shop | Estimate |
| 17 | PETG or ASA filament, about 87 g of parts by the slicer | 100 g | 2.00 | 20.00 | Any | Estimate |
| 18 | Silicone grease | 1 g | 0.10 | 5.00 | Any | Estimate |
| | **Total** | | **44.58** | **187.82** | | |

## What this means for the $25 goal

**We miss it by more than we first said.** €44.58 with VAT is €36.84, or $39.40, without VAT. An earlier version of this list said €31.83, because it guessed €3.75 for charging. The dock now has a real circuit and the coils have real prices, and that part comes to €16.47.

[Ways to lower the cost](#ways-to-lower-the-cost) could bring it to about €30, or $27 without VAT.

**A first build costs far more than the share.** You pay about €188 because silicone, bushes, filament and boards come in packs. Shipping from six or more shops comes on top.

## Ways to lower the cost

These are options, not decisions. The design has not changed, and none has been tried. Options that would weaken sealing or safety are listed separately as rejected.

### Cost per brush

Value of the parts in one brush, with VAT, before shipping, import charges and assembly.

| Version | 1 brush | 10 brushes | Without VAT, for 1 |
|---|---:|---:|---:|
| As designed now | €44.58 | €42.79 | $39.40 |
| **Step 1:** cheaper O-rings, bushes and receiver coil | €36.42 | €35.07 | $32.19 |
| **Step 2:** also a bought Qi transmitter and a tube boot | €30.15 | €29.41 | $26.65 |

Making ten saves little on parts, because we found few volume discounts at this size. It mainly spreads the packs, parcels and assembly fees:

| Extra cost per brush | 1 brush | 10 brushes |
|---|---:|---:|
| Left-over packs, as designed | about €143 | small |
| Left-over packs, after step 2 | about €58 | small |
| Shipping, our estimate of €40 in total | €40 | €4 |
| Factory assembly of both boards | €91 | €9 |

Assembly uses [JLCPCB's fees](https://jlcpcb.com/help/article/pcb-assembly-price): $8.18 setup, $1.53 stencil and $3.07 per special part type. We assumed ten special types per board. Hand assembly avoids it, but both boards have chips with hidden pads, so it needs a hot plate or hot air. **A realistic figure for ten brushes after step 2, with one assembled board each, is about €38 with VAT, plus import charges.**

### Step 1: small changes

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| O-rings from [HUG Technik](https://www.hug-technik.com/shop/Praezisions-O-Ring--18-00-x-1-50-mm--NBR70.html), €0.55 each, €0.49 from 25 | €1.92 | Same size and material. Shipping to Spain not checked, and small orders may carry a surcharge | Nothing |
| [SF-1 lined metal bushes](https://es.aliexpress.com/w/wholesale-bronze-bushing-3x5x4.html), ten from €2.44 | €2.39 | The price is the lowest of several sizes. SF-1 often has a steel back that can rust, but it sits behind the boot | Case: `bush_od` 5 mm and the length bought |
| [TDK WR151580-48F2-G](https://www.digikey.com/en/products/detail/tdk-corporation/WR151580-48F2-G/8019506) receiver coil, $3.66, instead of [Würth 760308101219](https://www.digikey.fi/en/products/detail/wurth-electronics-inc/760308101219/732-9675-ND/5870482), €6.60 without VAT | €3.85 | 15 mm wide but listed 2.6 to 2.8 mm thick. The Würth coil is 0.6 mm thick and fits today | Case: `coil_rx_t` from 2.0 to 2.8 mm. Board: tuning capacitors for 27 µH, not 12 µH |

### Step 2: bigger savings that need a test first

| Option | Saves per brush | Trade-off | What must change |
|---|---:|---|---|
| Bought Qi transmitter board with coil, [from €2.79](https://es.aliexpress.com/w/wholesale-modulo-transmisor-qi-5w-pcba-bobina-5v.html), instead of our dock board | €5.77 | These coils are usually about 50 mm wide, and we have not seen one work with a 15 mm receiver. **Use one only if it detects metal objects**, and keep our own thermal cut-out | Case: wider coil and board pockets in the dock. Dock board: not needed |
| Boot cut from [3 x 5 mm food-grade silicone tube](https://serveiestacio.com/es/tubo-de-silicona-alimentaria.html), sold by the metre in Barcelona, from €0.56 | €0.50, and **€57 on the first build** | No mould or casting. The wall is 1.0 mm, not 0.8. Hardness is not stated; if it is 50 to 60 Shore A, we calculate 5 to 7 times more twisting force. The sealing flange is lost, so the lower end needs a nipple and clamp | Case: new boot joint, and a longer free sleeve if it fits. Repeat the boot life and leak tests |

There is also a [Qi transmitter and receiver kit sold for toothbrushes](https://es.aliexpress.com/item/1005013585144901.html), 3 W at 5 V, for €9.71. It would replace both coils, the dock board and the receiver chip. Its sizes and safety functions are not stated, so ask the seller before planning around it.

### Receiver chip: a replacement that is in stock

The NU1680 had no stock at JLCPCB. **We suggest the IP6831**, from the same maker as the dock's IP6808.

| Chip | Code | Price for one | Stock on 2026-12-25 | Notes |
|---|---|---:|---:|---|
| **IP6831** | C42411074 | $0.59 at LCSC, $0.42 at JLCPCB | 1,674 at LCSC, 599 at JLCPCB | Qi, 2 W, about 5 V, 400 mA, 3 x 3 mm QFN-16. Made for small coils |
| BQ51003 | C134093 | $1.66 | 346 | Qi, 2.5 W. Ball grid, hard to solder by hand |
| BQ51013B | C55663 | $4.07 | 2,993 | Qi, 5 W. Easy to buy, but seven times the price |
| NU1680 | | €14.49 for ten on [AliExpress](https://es.aliexpress.com/w/wholesale-NU1680.html) | Not checked | Fits the current drawing |

From the [IP6831 datasheet](https://datasheet.lcsc.com/datasheet/pdf/b20e0b0088de39783e989ce1991f6134.pdf?productCode=C42411074), version 1.13:

- It is **not** pin compatible with the NU1680, so the schematic must change.
- A 100k resistor sets the output to about 5 V, and the output pin's limit is 7 V. The charger's limit is 6.5 V, so **measure the output before fitting a cell**.
- Its enable pin is active low and accepts anything above 1.5 V as "off". The controller's cut-off pin could drive it directly, with no level shifter.
- If that is used, the dock-detect signal must come from the chip's rectifier pin. The output disappears when charging is cut. The rectifier can reach 18 V, so the divider must be recalculated.
- A cut-off inside the receiver chip is less independent than a separate switch. We would keep the separate switch if there is room.

The charger is already cheap. The [CN3158](https://jlcpcb.com/partdetail/C559032) costs about the same as the CN3058E and only helps as a second source.

### Vent patch: three ways to buy one

| Source | Cost | Fit |
|---|---:|---|
| [ePTFE sheet sold for car headlamps](https://es.aliexpress.com/w/wholesale-eptfe-vent-sticker-waterproof-breathable-8mm.html), cut to size | €6.99 a sheet | Fits any size, but has no waterproof rating. Pass the leak test before trusting it |
| Ready-cut adhesive ePTFE vents on the same page, some listed as IP67 | €17 to €20 a pack | Check the size and count first |
| [Gore VE80814](https://ie.rs-online.com/web/p/enclosure-ventilation/0425413), pack of 50 | about €250 | Known quality, but listed as 8 x 14 mm, so it does not fit the 8.2 mm recess |

For prototypes we suggest the sheet. For anything used in water every day, use a rated patch.

### Motor without the crank

Similar 180-size motors without a crank cost [€3.09 to €4.79](https://es.aliexpress.com/w/wholesale-ff-180sh-motor.html), so the saving is only €1.30 to €3.00. **We would not do this yet.** The winding must match the firmware's speed setting, and the crank must be made and fixed to a 2 mm round shaft. A press-fitted printed crank is likely to slip.

### Rejected, because they weaken safety or sealing

- Charging contacts through the wall: cheapest, but they add leak paths and corrode.
- Simple coil sets without Qi, €4 to €8: we found no sign that they detect metal objects.
- One O-ring per end, no vent, no fuse, one thermistor, or a flat-top or unbranded cell.

## Chips

JLCPCB catalogue, price for one, in dollars without VAT. All were in stock on 2026-12-25, except the thermistor, which we did not price.

| Part | Code | $ |
|---|---|---:|
| PY32F002AF15P6TU controller | C5292059 | 0.213 |
| DRV8837DSGR motor driver | C39159 | 0.208 |
| CN3058E charger | C112011 | 0.235 |
| HY2112-**BB** protection | C161942 | 0.131 |
| FS8205A switch pair | C2830320 | 0.050 |
| Button sensor. Now a linear type such as the SS39ET, not priced yet; this price is for the UHE4913 switch it replaces | C86815 | 0.090 |
| 10k B3950 thermistor | | 0.020, estimate |

## Buying from Spain

- **Parcels from outside the EU cost extra.** [Correos says](https://www.correos.es/es/en/customer-service/customs-information/arancel-para-envios-de-bajo-valor-en-la-ue) each type of item in a parcel up to €150 now pays €3 duty, plus €2 since 1 November 2026. So the €6 motor may cost about €11. This affects the motor, chips and boards most, so put them in few, larger orders.
- **Lithium cells** ship by ground from EU shops. Akkuteile lists mainland Spain, but not the Canary Islands, Ceuta or Melilla.
- **Tube:** acrylic is easy to buy and fine for leak tests, but it cracks more easily than polycarbonate. [Demetacrilato](https://www.demetacrilato.com/tubos-de-policarbonato/) lists polycarbonate in 25 x 21 mm, in lengths of 2 m or more, without a price.
- **Cell:** the Akkuteile cell guarantees only 480 mAh, so expect about a fifth less run time than the brief's 600 mAh figure.

## Order in this sequence

1. **Now, about €20:** tube, O-rings, rod and one motor. These allow the fit and leak tests, which decide everything else.
2. **After the shaft and neck are measured:** bushes, pins and silicone.
3. **After the boards pass review:** chips, boards, coils, fuse.
4. **Last:** the cell. It is not needed until [stage 4](04-safety-and-waterproofing.md#stage-4-real-cell) of the test plan.

Not included: the brush head, a certified USB supply, tools, and test equipment.

## Cartridge B, Sonicare-type

Replace items 1 and 6 to 8 with a [16 mm sonic motor](https://nfpshop.com/product/16mm-3-7v-dc-sonic-motor-low-nosie-model-nfp-161242-020-02-used-as-electric-toothbrush-motor), listed at $5, and a rod with a metal collar, estimated at €1.
