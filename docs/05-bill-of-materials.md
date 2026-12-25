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
| 5 | O-ring 3 x 1 mm for the shaft | 1 | 1.00 | 1.00 | Same shop | Estimate |
| 6 | Stainless rod, 3 mm, 1 m | 0.1 | 0.14 | 1.39 | [Comment Fer, ships to Spain](https://www.commentfer.es/hierro-redondo-inox/605-varilla-redonda-acero-inoxidable-diametro-3-mm-3701102705851.html) | Listed |
| 7 | Plain bush, 3 x 4.5 x 3 mm, igus GSM-0304-03. The CAD still shows 3 x 5 x 4 mm | 2 | 2.88 | 22.26 | [ERIKS](https://shop.eriks.be/en/bearings-plain-bushes/straight-bushing-maintenance-free-iglidur-g-iglidur-g-series-gsm-pr2412787353808458/), pack of 10. [RS Spain](https://es.rs-online.com/web/p/rodamientos-lineales/6671419) sells 30 for about €43 | Search |
| 8 | Steel pins, 2 mm and 1 mm, and a 2.3 mm E-clip | 1 set | 0.70 | 3.00 | Any hardware shop | Estimate |
| 9 | Wireless coil pair and dock electronics | 1 | 3.75 | 7.00 | Marketplace 5 V sets; check the receiver coil is 16 mm or less | Estimate |
| 10 | Chips: see [below](#chips) | 1 set | 1.07 | 1.07 | JLCPCB or LCSC | Listed |
| 11 | Passives, LED, connectors | 1 set | 0.50 | 5.00 | LCSC | Estimate |
| 12 | Handle and dock boards | 1 set | 1.50 | 15.00 | JLCPCB, five of each | Estimate |
| 13 | Platinum silicone, food grade, 20 Shore A | 10 g | 0.60 | 58.08 | [Feroca, Spain](https://feroca.com/es/92-siliconas-de-platino-adicion), Easyl 925-FDA | Listed; size not shown |
| 14 | Adhesive ePTFE vent patch, 8 mm, IP67 or better | 1 | 0.60 | 10.00 | **No small-quantity seller found** | Estimate |
| 15 | Resettable fuse, second thermistor, charger input switch, insulating film, dock thermal cut-out | 1 set | 0.50 | 3.00 | LCSC | Estimate |
| 16 | M2 screws, 4 x 2 mm magnet, cell contacts | 1 set | 0.50 | 8.00 | [Supermagnete](https://www.supermagnete.es/) and any hardware shop | Estimate |
| 17 | PETG or ASA filament | 100 g | 2.00 | 20.00 | Any | Estimate |
| 18 | Silicone grease | 1 g | 0.10 | 5.00 | Any | Estimate |
| | **Total** | | **31.83** | **175.79** | | |

## What this means for the $25 goal

**We miss it.** €31.83 with VAT is €26.31, or $28.13, without VAT. The earlier $25.48 used cheap guesses for O-rings and bushes that real shops do not match in ones and twos.

Three changes would bring it back:

| Change | Saves € | Catch |
|---|---:|---|
| O-rings from [HUG Technik, Germany](https://www.hug-technik.com/shop/Praezisions-O-Ring--18-00-x-1-50-mm--NBR70.html), listed at €0.55 each | About 1.50 | Another parcel |
| Printed bushes for the first prototype | 2.88 | They will wear faster |
| 180-size motor without the crank, listed at $2 to $5 | 1 to 4 | We must make the crank |

**A first build costs far more than the share.** You pay about €176 because silicone, bushes, filament and boards come in packs. The silicone alone is a third of it. If you already own a spool, or share a silicone kit, expect about €100 to €150, plus shipping from six or more shops.

## Chips

JLCPCB catalogue, price for one, in dollars without VAT. All were in stock on 2026-12-25, except the thermistor, which we did not price.

| Part | Code | $ |
|---|---|---:|
| PY32F002AF15P6TU controller | C5292059 | 0.213 |
| DRV8837DSGR motor driver | C39159 | 0.208 |
| CN3058E charger | C112011 | 0.235 |
| HY2112-**BB** protection | C161942 | 0.131 |
| FS8205A switch pair | C2830320 | 0.050 |
| Button sensor, [not settled](06-design-review.md#findings-that-need-a-change); price is for a UHE4913 | C86815 | 0.090 |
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
