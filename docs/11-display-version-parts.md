# Parts for the display version

Display, joystick and main chips for the [handle](../hardware/plus.md). This is now the only version. Prices and stock were read on 25 December 2026 and change daily. Nothing has been bought or tested.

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
| Main chip | ESP8684H4X, [C48929155](https://www.lcsc.com/product-detail/C48929155.html), **only 86 in stock** | $1.41 | The same chip at Mouser or DigiKey |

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

The [Waveshare 0.91 inch module](https://www.waveshare.com/0.91inch-oled-module.htm) is **only for trying things on a desk.** It is 36 x 12.5 mm, has a plug, and does not fit in the handle. It costs $6.99 from Waveshare and [€5.90 at Welectron](https://www.welectron.com/Waveshare-14657-091inch-OLED-Module_1) in Germany, before delivery. It has the same number of dots, so it shows how the menus look, but its controller is an SSD1306.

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

## Ordinary parts

Three parts were changed to ones that JLCPCB fits without an extra fee, and the charger's two temperature resistors became the same fee-free part. All were in stock on 25 December 2026.

| Part | Now | Watch for |
|---|---|---|
| 10 uF capacitor, 0603 | [C19702](https://www.lcsc.com/product-detail/C19702.html), 10 V instead of 25 V, for C15, C29 and C31 | Only on the battery and 3.3 V lines. C14 and C26, between the receiver and the charger, stay 25 V parts ([C7393892](https://www.lcsc.com/product-detail/C7393892.html)). Never use the 10 V part on the charging coil side, which can reach 18 V |
| 100 nF capacitor, 50 V, 0603 | [C14663](https://www.lcsc.com/product-detail/C14663.html) | |
| Power transistor AO3401A | [C15127](https://www.lcsc.com/product-detail/C15127.html), from AOS | |
| Charger temperature resistors | Two 15 kohm 1%, [C25756](https://www.lcsc.com/product-detail/C25756.html) | Must match the [thermistor](04-safety-and-waterproofing.md#one-thermistor-on-the-cell) |
