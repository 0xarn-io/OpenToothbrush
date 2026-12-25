# Parts for the display version

Display, touch controls and main chips for the [handle](../hardware/plus.md). This is now the only version. Prices and stock were read on 25 December 2026 and change daily. Nothing has been bought or tested.

**The case is being redrawn.** It is a new handle printed in resin, with [touch controls](#touch-controls) instead of the joystick. **The table below still lists the older handle's screen, joystick sensor and magnet.** The new one takes a [0.91 inch screen](#display), and the plan is now the ready-made Waveshare module, if the new resin housing has room for it. The [pressure light and strain gauge](#pressure-light-and-strain-gauge) are new.

## Picks

| Part | Pick | Price for one | Backup |
|---|---|---:|---|
| Display | **0.87 inch bare OLED panel, 128 x 32, I2C, SSD1316, 14 solder pads.** [BuyDisplay ER-OLED0.87-1W](https://www.buydisplay.com/white-0-87-inch-oled-display-panel-128x32-iic-i2c-ssd1316), shown in stock | $1.83 | The same size on [AliExpress](https://www.aliexpress.com/item/1005005110682872.html), 211 sold, €2.11, or [another listing](https://www.aliexpress.com/item/1005012636531461.html), 40 sold, €1.81. **Ask for SSD1316** |
| Joystick sensor | TI TMAG5273A1QDBVR, [LCSC C3716049](https://www.lcsc.com/product-detail/C3716049.html), 19,570 in stock | $3.39 | TMAG5273D1QDBVR, [C41957025](https://www.lcsc.com/product-detail/C41957025.html), 231 in stock, $1.78 |
| Joystick magnet | 6 x 2 mm disc, N45, nickel: [Supermagnete](https://www.supermagnete.es/imanes-disco-neodimio/disco-magnetico-6mm-2mm_S-06-02-N), in stock | €3.20 for 10 | Same size at [Superimanes](https://www.superimanes.com/imanes-de-neodimio/discos/iman-neodimio-disco-6x2-mm), €0.36 each |
| Joystick spring | None to buy. The three spring arms are printed in TPU with the nub | | |
| 3.3 V supply | TI TPS63900DSKR, [C1518762](https://www.lcsc.com/product-detail/C1518762.html), 3,603 in stock | $1.00 | No drop-in part. See below |
| Crystal, 40 MHz, 10 pF, 3.2 x 2.5 mm | SCTF SX3B40.000F1010F30, [C7302016](https://www.lcsc.com/product-detail/C7302016.html), 18,420 in stock | $0.08 | JWT CF4040M00010T8188051, [C2933053](https://www.lcsc.com/product-detail/C2933053.html), 5,740 in stock, $0.12 |
| Antenna | Rainsun AN3216-245, [C2916136](https://www.lcsc.com/product-detail/C2916136.html), 420 in stock | $0.14 | Johanson 2450AT18A0100001E, [C17430588](https://www.lcsc.com/product-detail/C17430588.html), 1,912 in stock, $0.80 |
| Main chip | ESP8684H4X, [C48929155](https://www.lcsc.com/product-detail/C48929155.html), **only 56 in stock** | $1.41 | The same chip at Mouser or DigiKey |

LCSC and BuyDisplay prices are without VAT or delivery. LCSC sells the crystals and the antenna in fives.

## Display

Arnau chose the layout with the **screen above the thumb and the joystick mid-handle**. There the screen lies over the motor, and the 0.91 inch panel Arnau liked is too wide to fit. The 0.87 inch one shows the same 128 x 32 white dots on black, and its lit area is only about 1 mm shorter.

| | 0.87 inch (pick) | 0.69 inch (backup) | 0.91 inch (too wide) |
|---|---|---|---|
| Panel | 29.0 x 8.7 x 1.25 mm | 26.3 x 8.0 x 1.2 mm | 30.0 x 11.5 x 1.45 mm |
| Dots | 128 x 32 | 96 x 16 | 128 x 32 |
| Lit area | 21.4 x 5.3 mm | 17.3 x 3.2 mm | 22.4 x 5.6 mm |
| Tail, 14 pads 0.62 mm apart, same pin order | centred | centred | 1.15 mm off centre |
| Controller | SSD1316 | SSD1306, or SSD1315 in some shops | SSD1306 |
| Charge pump supply, panel datasheet | 3.5 to 4.2 V | 3.3 V in one place, 3.5 V in another, up to 4.2 V | 3.3 to 4.2 V |
| Sleep current | 3 uA typical, 15 uA at most | Not given | 2 uA typical, 10 uA at most |
| Current from the pump supply, every dot lit | 13 mA typical, 18 mA at most | Not given | 22 mA typical, 27 mA at most |
| Brightness resistor (IREF), panel datasheet | 560k | 560k | 390k |
| Datasheet | [EastRising](https://www.buydisplay.com/download/manual/ER-OLED0.87-1_Datasheet.pdf) | [DisplayModule](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-OLED069-642.pdf) | [EastRising](https://www.buydisplay.com/download/manual/ER-OLED0.91-7_Series_Datasheet.pdf), [Univision original](https://cdn-shop.adafruit.com/datasheets/UG-2832HSWEG02.pdf) |

- **The fit is tight.** The CAD work finds only 0.2 mm to spare in the worst case, over a motor turned by 90 degrees. Peel off the shipping film, then measure your panel before closing the tube.
- **Keeping it black.** The dark film covers only 7.7 of the 8.7 mm glass, and about 25 of the 29 mm length. The window must be no larger than the film, or have a black edge.
- **It may be dim.** The panel's datasheet asks for 3.5 V, and the board gives 3.3 V. The controller's own datasheet allows 3.0 V. Test one panel before ordering more.
- **Our board uses 220k, not 560k,** because it runs the panel's supply lower than the datasheet does. By calculation that gives about 11 uA, and the controller wants 8 to 12 uA.
- **Check the controller.** Shops also sell this size with an SSD1312. The firmware must be set up for the SSD1316, not for the SSD1306 of the bench module below.
- **Solder it by hand after the board is assembled.** We found no bare panel at LCSC.
- **The backup** has the same tail and pads, but only 96 x 16 dots, so the screens would have to be drawn again.

### Bench test screen

The [Waveshare 0.91 inch module](https://www.waveshare.com/0.91inch-oled-module.htm) does not fit in the older handle. It is planned for the new one, with its plug removed. It is 36 x 12.5 mm. It costs $6.99 from Waveshare and [€5.90 at Welectron](https://www.welectron.com/Waveshare-14657-091inch-OLED-Module_1) in Germany, before delivery. It has the same number of dots, so it shows how the menus look, but its controller is an SSD1306.

## Touch controls

On 2026-12-25 Arnau chose **touch only**: no buttons, no rubber pad and no hole in the wall. The thumb swipes in four directions or taps. **Nothing here is tested.** The board is drawn in [draft PR 11](https://github.com/0xarn-io/OpenToothbrush/pull/11), but it needs a [change](05-bill-of-materials.md#before-ordering-the-boards) before anyone orders it. Arnau has not approved the shape either.

**The chip: Microchip MTCH2120-V/REB,** [C45606479](https://www.lcsc.com/product-detail/C45606479.html), $3.17 for one, 128 at LCSC. A search showed about 3,600 at DigiKey for about $1. The facts below are from its [datasheet](https://datasheet.lcsc.com/datasheet/pdf/ba73ee23bc7d27512874526285c92c58.pdf?productCode=C45606479).

| | MTCH2120, planned | AT42QT2120, fallback | CY8CMBR3108, rejected |
|---|---|---|---|
| Water | Drives a shield ring and the idle pads with the same signal, so a drop across two pads should not count as a touch | Guard key only. We found no driven shield in its datasheet | Locks its controls in streaming water |
| Raw value of each pad | Yes | Not checked | Not checked |
| Supply | 3.0 to 5.5 V | 1.8 to 5.5 V | 1.71 to 5.5 V |
| Price for one, stock | $3.17, 128 at LCSC | $1.93, 955 at JLCPCB | $0.73, 1,381 at JLCPCB |

- **Swipes:** the chip reports each pad, and the firmware reads the order.
- **Asleep:** the datasheet gives about 14 uA for two joined pads, checked five times a second. That is about 10 mAh a month. Five pads may take more.
- **Watch the supply.** The chip needs at least 3.0 V, so our 3.3 V must not dip much when the motor starts.
- **Bridged water can still fool it.** Microchip says a large spill that reaches a grounded part may look like a touch.

**Pads and wall,** as drawn, following [Microchip's design guide](https://ww1.microchip.com/downloads/en/Appnotes/Capacitive-Touch-Sensor-Design-Guide-DS00002934-B.pdf):

- Five pads in a 15 x 19 mm area with 0.5 mm gaps. Up and down are 15 x 5.5 mm. Left and right are 4.5 x 7 mm, and the centre is 5 x 7 mm.
- A 0.7 mm shield ring around them, open at the chip end. The board is 19 x 24.4 mm. **Ground must stay at least 1 mm from every pad.** Next to the lower pad it is only 0.35 mm away now, so that part has to be redrawn.
- A flat, rigid board with two copper layers, 0.8 mm thick, glued behind the wall with no air gap. The chip and small parts sit on the back at one end. Behind the pads there is only a light copper hatch on the shield signal, and no ground.
- A wall of 1.0 to 1.5 mm. As drawn it is 1.25 mm in the hollow and 2.0 mm at the edges. We set 2.0 mm as the limit until a test shows more. Microchip gives no maximum.
- No metallic or carbon-filled paint over the pads.
- The thumb hollow has no drain as drawn, so water can stay right over the pads. Test it full of water. If that fails, only the window needs a new print.

**Test before drawing the final board.** Microchip's EV64Z42A test board, about $31 by a search, takes our own pads.

1. Log every pad with the motor off, starting and running, and nobody touching.
2. Repeat with a dry thumb, a wet thumb, a hollow full of water, running water and toothpaste foam, through clear resin pieces 1.0, 1.5 and 2.0 mm thick.
3. It passes with no false touches, and if it works again within a few seconds after the water stops.

**If it fails,** the version with five push buttons under a rubber pad is kept in [an earlier commit](https://github.com/0xarn-io/OpenToothbrush/commit/a4c73e2).

## Soft grip

On 2026-12-25 Arnau chose **printed TPU now, and perhaps cast silicone later.** This replaces the plan for Flexible 80A. The sleeve is 12.3 ml, about 15 g.

- **Skin.** Pick a filament whose maker shows skin-contact tests. [Siraya Tech](https://siraya.tech/blogs/news/siraya-tech-flex-tpu-filaments-achieve-iso-biocompatibility-certification) links ISO 10993 reports for its Flex TPU 85A. [Ultrafuse](https://forward-am.com/gain-knowledge/blog/biocompatibility-for-ultrafuse-filaments/) states tests for its TPU 85A and 95A, and says the finished part must be tested again. Colours can change the result, so ask about the exact one.
- **Not PolyFlex TPU90 on its word alone.** Polymaker's [skin page](https://wiki.polymaker.com/polymaker-products/more-about-our-products/safety-in-3d-printing/skin-contact-safety) links "ISO 10993 results", but the file we opened is a food-contact test, and it fails the overall migration limit in acid.
- **Cleaning.** Printed layers hold dirt and water. Take the sleeve off to rinse and dry it.

### Later: a silicone grip

**An idea, not tested.**

- **Mould:** four printed parts, two outer halves, a core and an end cap, with the seams down the left and right sides. Fill it slowly from below with a syringe, and let the air out through small holes at the top.
- **Thinnest wall:** 1.5 mm, so the sleeve's tail grows by about 0.6 mm. [Formlabs](https://formlabs.com/white-papers/silicone-part-production-with-3d-printed-tools/) suggests at least 2 mm when silicone is cast over a part.
- **Print the mould in PETG.** Resin prints can stop platinum silicone from curing. We found no test with PETG, so cast a small sample first. Resin moulds have worked for some users after a full wash and cure, often with an acrylic coat.
- **Silicone:** [Easyl 925-FDA Translucent](https://feroca.com/es/siliconas-de-platino-adicion/1105-3127-easyl-925-fda-translucent-silicona-alimentaria-.html), 20 Shore A, food grade, €58.08 for 2 kg. It can be opened after 1.5 to 3 hours. Food grade is not the same as tested for skin.

## Joystick, replaced

The older handle uses this. The new one does not.

- **Sensor backup.** The D1 version has the same pads and range, and only its I2C address differs (0x44 instead of 0x35). Avoid versions ending in 2, which read a wider range more coarsely.
- **Sensor price.** LCSC is expensive for this part today. Search results showed about $1.15 to $1.24 at DigiKey and Mouser, but we could not open their pages to confirm.
- **Magnet.** Nickel plating is not lasting protection in a wet handle, and we found no epoxy-coated 6 x 2 mm disc. Seal it completely inside the nub with the epoxy already on the list. Every magnet must face the same way, so mark one face first.
- **TPU.** The nub needs a flexible filament. PETG will not do.

## Pressure light and strain gauge

Arnau asked for a light that shows whether you press right. A strain gauge measures the force, and two small RGB LEDs light a ring around the handle. The [firmware](../firmware/plus/README.md) is a draft. **Nothing here has been built or tested.**

| Part | Pick | Price | Backup |
|---|---|---:|---|
| RGB LED, two | WS2812B-2020-V6, [C52917434](https://www.lcsc.com/product-detail/C52917434.html), 766,255 in stock | $0.46 for five | WS2812C-2020-V6, [C55109522](https://www.lcsc.com/product-detail/C55109522.html), $0.10. Dimmer |
| Gauge amplifier | NAU7802SGI, [C2614351](https://www.lcsc.com/product-detail/C2614351.html), 1,746 in stock | $1.95 | None with the same pins found |
| Strain gauge | BF350-3EB, full bridge, 350 ohm, [AliExpress](https://es.aliexpress.com/item/1005010445048863.html) | €8.06 for five | [BF350-3AA](https://es.aliexpress.com/item/4001224750880.html), a single gauge, €2.15 for five |
| Strip that bends | Aluminium flat bar, 10 x 2 mm, 21 mm long | [€2.19 for 1 m](https://www.leroymerlin.es/productos/plano-de-aluminio-gris-alt-0-2-x-an-1-x-l-100-cm-80109372.html) at Leroy Merlin | Any bar of 6060, 6063 or 6082, T5 or T6 |

### LED

- **Buy the V6 by name.** Its [datasheet](https://datasheet.lcsc.com/datasheet/pdf/a29e59ba4bc7e47e236b4d50b6c26345.pdf?productCode=C52917434) allows a 3.3 V supply. Older WS2812B-2020 parts need more.
- **3.3 V is the lowest it allows,** and its other figures are given at 5 V. Test the brightness and colours at 3.3 V.
- It draws 1 uA at most when dark, and 12 mA for each colour at full brightness.
- It takes up damp from the air (MSL 5a). Solder it by hand, or dry it before using an oven.

### Amplifier

- Supply 2.7 to 5.5 V, address 0x2A, so it can share the bus with the joystick sensor and the display.
- It takes 10 to 320 readings a second. In standby it draws 0.2 uA, 1 uA at most.
- While measuring, it draws about 2 mA, and the gauge 8 to 9 mA more. Its own regulator feeds the gauge, so both can be switched off.
- For a bench test there is a [ready-made board](https://opencircuit.shop/product/adafruit-nau7802-24-bit-adc-stemma-qt-qwiic) for €11.50.

### Gauge and strip

- **Size:** 9.2 x 7.7 mm, with four grids of 2.25 x 2.65 mm, by the [maker's catalogue](http://www.htc-sensor.com/uploadfile/download/20172171455151802.pdf), page 8. The 3EB-A has the same size but different pads, and shops mix the two names.
- **One gauge is enough.** Two of its grids lie along the strip and two across, so it needs no extra resistors, and most of the temperature drift cancels.
- **Glue it to metal, not to PETG.** Plastic slowly gives way under load, so the zero would drift.
- **Do not use soft pure aluminium (1050).** By calculation, the strip sees about 25 MPa at 2.5 N on the head, and about 53 MPa at the hard stop, which acts at about 5.3 N. A [metal dealer's table](https://alsimet.es/es/aluminio/pletina-de-aluminio) gives 20 MPa before 1050 bends for good, 160 for 6060 T6, 175 for 6063 T5 and 255 for 6082 T6. Leroy Merlin does not state the alloy of its bar.
- **Check an unmarked bar before gluing.** Fit the strip, press it against its stop ten times, and see if it is still straight against a steel rule. *Our suggestion, not tried.* Once the gauge is on, its zero reading must come back after the same test.
- **The single BF350-3AA** needs two or four pieces, or matching resistors.
- **Ready-made load cells do not fit.** The small [TAL221](https://www.antratek.com/load-cell-500g-straight-bar-tal221) is 47 x 12 x 6 mm. A cheap 1 kg bar is still useful for checking the gauge on a desk.

### How hard is right

| Force at the head | Source |
|---|---|
| 0.8 to 2.5 N shows green, above 2.5 N red | Oral-B iO, in a [paper by its maker](https://pmc.ncbi.nlm.nih.gov/articles/PMC9379190/) |
| Above 1.5 N, almost no extra cleaning in 2 minutes | [Trial with 12 people](https://pubmed.ncbi.nlm.nih.gov/12716332/) and a powered brush |
| 1.0 to 1.4 N is how hard people press an electric brush on their own | [Trial from 1996](https://pubmed.ncbi.nlm.nih.gov/8877657/) |

We found no official figure from a dental association. The firmware starts at 80 g (0.8 N) and 250 g (2.5 N), and both can be changed. **Calibrate each brush with a kitchen scale.** Motor current alone cannot tell the force: in our simulation it depends too much on how slippery the bristles are.

## Main chips

- **3.3 V supply.** The TPS63900 draws 75 nA by itself. The best stocked alternative, TPS63802 ([C2845237](https://www.lcsc.com/product-detail/C2845237.html), 18,268 in stock, $0.97), draws 11 uA and needs a different footprint. If LCSC runs out, buy the same TPS63900 at Mouser or DigiKey.
- **Crystal.** The one first drawn (C5210647) shows no stock at LCSC, though JLCPCB still lists 3,354. The pick has the same size and load.
- **Antenna.** The backup has the same 3.2 x 1.6 mm size, but its matching parts must be tuned again.
- **Main chip.** JLCPCB lists 215, and the older ESP8684H4 shows none. Search results showed about 4,900 each at Mouser and DigiKey, not confirmed on their pages.

## Ordinary parts

Three parts were changed to ones that JLCPCB fits without an extra fee, and the charger's two temperature resistors became the same fee-free part. All were in stock on 25 December 2026.

| Part | Now | Watch for |
|---|---|---|
| 10 uF capacitor, 0603 | [C19702](https://www.lcsc.com/product-detail/C19702.html), 10 V instead of 25 V, for C15, C29 and C31 | Only on the battery and 3.3 V lines. C14 and C26, between the receiver and the charger, stay 25 V parts ([C7393892](https://www.lcsc.com/product-detail/C7393892.html)). Never use the 10 V part on the charging coil side, which can reach 18 V |
| 100 nF capacitor, 50 V, 0603 | [C14663](https://www.lcsc.com/product-detail/C14663.html) | |
| Power transistor AO3401A | [C15127](https://www.lcsc.com/product-detail/C15127.html), from AOS | |
| Charger temperature resistors | Two 15 kohm 1%, [C25756](https://www.lcsc.com/product-detail/C25756.html) | Must match the [thermistor](04-safety-and-waterproofing.md#one-thermistor-on-the-cell) |
