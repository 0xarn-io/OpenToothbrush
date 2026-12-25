# Parts for the display version

Display, joystick and main chips for the [plus version](https://github.com/0xarn-io/OpenToothbrush/blob/claude/project-thread-ra7lg4/hardware/plus.md) of the handle. Prices and stock were read on 25 December 2026 and change daily. Nothing has been bought or tested.

## Picks

| Part | Pick | Price for one | Backup |
|---|---|---:|---|
| Display | **0.87 inch OLED, 128 x 32, I2C, SSD1316, 14 pads.** [AliExpress](https://www.aliexpress.com/item/1005012636531461.html), 40 sold, or [BuyDisplay](https://www.buydisplay.com/white-0-87-inch-oled-display-panel-128x32-iic-i2c-ssd1316), shown in stock | €1.81 or $1.83 | 0.69 inch, 96 x 16, SSD1315, 14 pads: [AliExpress](https://www.aliexpress.com/item/1005012829406695.html), €1.19 |
| Joystick sensor | TI TMAG5273A1QDBVR, [LCSC C3716049](https://www.lcsc.com/product-detail/C3716049.html), 19,570 in stock | $3.39 | TMAG5273D1QDBVR, [C41957025](https://www.lcsc.com/product-detail/C41957025.html), 231 in stock, $1.78 |
| Joystick magnet | 6 x 2 mm disc, N45, nickel: [Supermagnete](https://www.supermagnete.es/imanes-disco-neodimio/disco-magnetico-6mm-2mm_S-06-02-N), in stock | €3.20 for 10 | Same size at [Superimanes](https://www.superimanes.com/imanes-de-neodimio/discos/iman-neodimio-disco-6x2-mm), €0.36 each |
| Joystick spring | None to buy. The three spring arms are printed in TPU with the nub | | |
| 3.3 V supply | TI TPS63900DSKR, [C1518762](https://www.lcsc.com/product-detail/C1518762.html), 3,603 in stock | $1.00 | No drop-in part. See below |
| Crystal, 40 MHz, 10 pF, 3.2 x 2.5 mm | SCTF SX3B40.000F1010F30, [C7302016](https://www.lcsc.com/product-detail/C7302016.html), 18,420 in stock | $0.08 | JWT CF4040M00010T8188051, [C2933053](https://www.lcsc.com/product-detail/C2933053.html), 5,740 in stock, $0.12 |
| Antenna | Rainsun AN3216-245, [C2916136](https://www.lcsc.com/product-detail/C2916136.html), 420 in stock | $0.14 | Johanson 2450AT18A0100001E, [C17430588](https://www.lcsc.com/product-detail/C17430588.html), 1,912 in stock, $0.80 |
| Main chip | ESP8684H4X, [C48929155](https://www.lcsc.com/product-detail/C48929155.html), **only 86 in stock** | $1.41 | The same chip at Mouser or DigiKey |

LCSC and BuyDisplay prices are without VAT or delivery. LCSC sells the crystals and the antenna in fives.

## Display

The 0.87 inch panel replaces the 0.69 inch one because it has twice as many rows and a datasheet with a sleep current. From the two makers' drawings:

| | 0.87 inch (pick) | 0.69 inch (backup) |
|---|---|---|
| Panel | 29.0 x 8.7 x 1.25 mm | 26.3 x 8.0 x 1.2 mm |
| Lit area | 21.4 x 5.3 mm | 17.3 x 3.2 mm |
| Tail | 14 pads, 0.62 mm apart, 9 mm wide | The same, with the same pin order |
| Sleep current | 3 uA typical, 15 uA at most | Not given |
| Current with every dot lit | 13 mA typical, 18 mA at most | 10 mA typical, 15 mA at most, measured on the panel's own supply |
| Charge pump supply, panel datasheet | 3.5 to 4.2 V | 3.3 V in one place, 3.5 V in another, up to 4.2 V |
| Charge pump supply, controller datasheet | from 3.0 V | from 3.3 V |
| Datasheet | [EastRising](https://www.buydisplay.com/download/manual/ER-OLED0.87-1_Datasheet.pdf) | [DisplayModule](https://cdn.shopify.com/s/files/1/0264/7629/files/DM-OLED069-642.pdf) |

- **The same board takes either panel,** because the tails match on paper. The frame and window have to fit the larger one.
- **It just fits the 21 mm bore.** The back of the panel has to sit about 0.1 mm lower than drawn for the same clearance, or 0.25 mm lower to allow for the largest panel. This is a hand calculation, to check in CAD.
- **It may be dim.** The board gives 3.3 V, which is below the panel datasheet's range but inside the controller's. Test one before ordering more.
- **Check the controller before buying.** Shops sell the same 0.87 inch size with an SSD1312 instead. It needs its own firmware settings, and we have not compared its tail. The backup from AliExpress has an SSD1315, while the datasheet below is for a panel with an SSD1306.
- **Solder it by hand after the board is assembled.** We found no bare panel of either size at LCSC. LCSC does stock a 0.91 inch module (C5248081), but at 38 x 12 mm it is too wide for the tube.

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
