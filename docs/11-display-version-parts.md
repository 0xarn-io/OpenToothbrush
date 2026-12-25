# Parts for the display version

Display, joystick and main chips for the [plus version](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/plus.md) of the handle. Prices and stock were read on 25 December 2026 and change daily. Nothing has been bought or tested.

## Picks

| Part | Pick | Price for one | Backup |
|---|---|---:|---|
| Display | **0.91 inch bare OLED panel, 128 x 32, I2C, SSD1306, 14 solder pads.** [BuyDisplay ER-OLED0.91-7](https://www.buydisplay.com/white-128x32-0-91-inch-i2c-iic-serial-wearable-oled-display-ssd1306), shown in stock | $2.65 | The same type on [AliExpress](https://www.aliexpress.com/item/1005013497583450.html), 13 sold, €3.59. Ask the seller for its thickness |
| Joystick sensor | TI TMAG5273A1QDBVR, [LCSC C3716049](https://www.lcsc.com/product-detail/C3716049.html), 19,570 in stock | $3.39 | TMAG5273D1QDBVR, [C41957025](https://www.lcsc.com/product-detail/C41957025.html), 231 in stock, $1.78 |
| Joystick magnet | 6 x 2 mm disc, N45, nickel: [Supermagnete](https://www.supermagnete.es/imanes-disco-neodimio/disco-magnetico-6mm-2mm_S-06-02-N), in stock | €3.20 for 10 | Same size at [Superimanes](https://www.superimanes.com/imanes-de-neodimio/discos/iman-neodimio-disco-6x2-mm), €0.36 each |
| Joystick spring | None to buy. The three spring arms are printed in TPU with the nub | | |
| 3.3 V supply | TI TPS63900DSKR, [C1518762](https://www.lcsc.com/product-detail/C1518762.html), 3,603 in stock | $1.00 | No drop-in part. See below |
| Crystal, 40 MHz, 10 pF, 3.2 x 2.5 mm | SCTF SX3B40.000F1010F30, [C7302016](https://www.lcsc.com/product-detail/C7302016.html), 18,420 in stock | $0.08 | JWT CF4040M00010T8188051, [C2933053](https://www.lcsc.com/product-detail/C2933053.html), 5,740 in stock, $0.12 |
| Antenna | Rainsun AN3216-245, [C2916136](https://www.lcsc.com/product-detail/C2916136.html), 420 in stock | $0.14 | Johanson 2450AT18A0100001E, [C17430588](https://www.lcsc.com/product-detail/C17430588.html), 1,912 in stock, $0.80 |
| Main chip | ESP8684H4X, [C48929155](https://www.lcsc.com/product-detail/C48929155.html), **only 86 in stock** | $1.41 | The same chip at Mouser or DigiKey |

LCSC and BuyDisplay prices are without VAT or delivery. LCSC sells the crystals and the antenna in fives.

## Display

Arnau chose the 0.91 inch size and its black look, as on the [Waveshare module](https://www.waveshare.com/0.91inch-oled-module.htm). That whole module is 36 x 12.5 mm with a plug on the end, and does not fit above our board. The handle takes the **bare panel**, the kind used on such modules, and our board does the module's job.

| | 0.91 inch (pick) | 0.87 inch | 0.69 inch |
|---|---|---|---|
| Panel | 30.0 x 11.5 x 1.45 mm | 29.0 x 8.7 x 1.25 mm | 26.3 x 8.0 x 1.2 mm |
| Dots | 128 x 32 | 128 x 32 | 96 x 16 |
| Lit area | 22.4 x 5.6 mm | 21.4 x 5.3 mm | 17.3 x 3.2 mm |
| Tail, 14 pads 0.62 mm apart, same pin order | 1.15 mm off centre | centred | centred |
| Controller | SSD1306 | SSD1316 | SSD1306, or SSD1315 in some shops |
| Charge pump supply, panel datasheet | 3.3 to 4.2 V | 3.5 to 4.2 V | 3.3 V in one place, 3.5 V in another, up to 4.2 V |
| Sleep current | 2 uA typical, 10 uA at most | 3 uA typical, 15 uA at most | Not given |
| Current from the pump supply, every dot lit | 22 mA typical, 27 mA at most | 13 mA typical, 18 mA at most | Not given |
| Brightness resistor (IREF) | 390k | 560k | 560k |
| Datasheet | [EastRising](https://www.buydisplay.com/download/manual/ER-OLED0.91-7_Series_Datasheet.pdf), [Univision original](https://cdn-shop.adafruit.com/datasheets/UG-2832HSWEG02.pdf) | [EastRising](https://www.buydisplay.com/download/manual/ER-OLED0.87-1_Datasheet.pdf) | [DisplayModule](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-OLED069-642.pdf) |

- **The fit is tight.** The CAD check says 11.5 x 1.45 mm fits. The largest panel the datasheet allows, 11.7 x 1.55 mm, just touches the tube. Peel off the shipping film and tab, then measure your panel before closing the tube.
- **Some makers are thinner.** [Sinda's version](https://sindadisplay.com/uploads/files/20230918/f44680644a7a2fe95f6a0975c88aa249.pdf) is 1.38 mm at most, with the same outline and tail. We found no shop price for it.
- **Keeping it black.** The dark film covers only 8.8 mm of the 11.5 mm glass on the EastRising panel, and 10.5 mm on Sinda's. The window must be no larger than the film, or have a black edge.
- **The board supply is at the panel's lower limit,** 3.3 V. Test the brightness of one panel before ordering more.
- **Buy the SSD1306 version with solder pads.** Shops also sell this size with a CH1115 controller, or with a tail for a connector. Neither suits the board.
- **Solder it by hand after the board is assembled.** We found no bare panel at LCSC.
- **The Waveshare module is useful on a desk,** to try the look and write the firmware first. It costs $6.99 from Waveshare and [€5.90 at Welectron](https://www.welectron.com/Waveshare-14657-091inch-OLED-Module_1) in Germany, before delivery. A search result showed €11.99 on Amazon.es, not confirmed.

## Joystick

- **Sensor backup.** The D1 version has the same pads and range, and only its I2C address differs (0x44 instead of 0x35). Avoid versions ending in 2, which read a wider range more coarsely.
- **Sensor price.** LCSC is expensive for this part today. Search results showed about $1.15 to $1.24 at DigiKey and Mouser, but we could not open their pages to confirm.
- **Magnet.** Nickel plating is not lasting protection in a wet handle, and we found no epoxy-coated 6 x 2 mm disc. Seal it completely inside the nub with the epoxy already on the list. Every magnet must face the same way, so mark one face first.
- **TPU.** The nub needs a flexible filament. PETG will not do.

## Main chips

- **3.3 V supply.** The TPS63900 draws 75 nA by itself. The best stocked alternative, TPS63802 ([C2845237](https://www.lcsc.com/product-detail/C2845237.html), 18,268 in stock, $0.97), draws 11 uA and needs a different footprint. If LCSC runs out, buy the same TPS63900 at Mouser or DigiKey.
- **Crystal.** The one first drawn (C5210647) shows no stock at LCSC, though JLCPCB still lists 3,354. The pick has the same size and load.
- **Antenna.** The backup has the same 3.2 x 1.6 mm size, but its matching parts must be tuned again.
- **Main chip.** JLCPCB lists 215, and the older ESP8684H4 shows none. Search results showed about 4,900 each at Mouser and DigiKey, not confirmed on their pages.
