# Mechanical and electronic interface, v0.1

The dimensions the case and the boards must agree on. Change them here first.
Nothing here has been checked on physical parts.

> **The handle with a display** is the one we are building. For it, use the table right below. The older
> one-button handle's board and button sections are kept for reference. Cartridge, coil and dock sections apply to both,
> except where the table says otherwise.

| [Handle with a display](plus.md) | Value |
|---|---|
| Main board | 17 x 105.5 mm, 1.0 mm thick, 2 layers, Z = -22 to -127.5, parts at Y = +7.25 and up |
| Touch board | 19 x 24.4 mm, 0.8 mm thick, 2 layers, Z = -58.8 to -83.2, touch side at Y = +13.35. Middle of the pads at Z = -69.55 |
| Touch pads | Up and down 15 x 4.75 mm, 6.375 mm above and below the middle. Middle row 7 mm high: left and right 4.5 mm wide, 5.25 mm to each side, middle pad 5 mm wide. Gaps 0.5 mm |
| Wires between the boards | J11 on the main board to J1 on the touch board, same names: INT, RST, SDA, SCL, GND, 3V3 |
| Display module | 36 x 12.5 mm, Z = -28 to -64. Its thickness, 4.8 mm, is a guess |
| Charging coil | Round, 22 mm, in the back of the body at Z = -98 |

## Handle position reference

Tube axis is Z. Z = 0 is the front (head) end of the tube, and the handle runs
towards negative Z. +Y is the side of the button, or of the display.

## Handle board

| Item | Value |
|---|---|
| Outline | 15.0 x 50.0 mm rectangle, 1.0 mm thick, 4 copper layers (the brief said 16 mm; that left too little rail wall) |
| Position in the handle | Front edge at Z = -77.3, rear edge at Z = -127.3, with either cartridge; component face at Y = +5.6, facing +Y |
| Components | One side only. **No through-hole parts or pins on the back**: the cell is 0.3 mm behind it |
| Mounting | Slides from the rear into two slots along the long edges, up to a front stop. No screws or holes |
| Slot keep-out | Outer 1.0 mm of both long edges, component side: no parts, pads or tracks |
| Back side | Tracks and solder mask only, no exposed pads |

Maximum part height by distance from the board's centre line:

| Distance from centre line | 0 | 4 mm | 5 mm | 6 mm | 7 mm |
|---|---|---|---|---|---|
| Height | 4.5 mm | 3.7 mm | 3.2 mm | 2.6 mm | 1.8 mm |

Fixed positions, measured from the front edge along the board:

| Item | Position |
|---|---|
| Cartridge connector, 4-pin: M+, M-, ID, GND | At the front edge, cable leaving forwards |
| Hall sensor | 10 mm, on the centre line |
| Button magnet | 4 x 2 mm disc on the grip above the Hall sensor. Its face is 9.0 mm from the board face at rest and 7.5 mm when pressed, behind 0.6 mm of epoxy, before subtracting the sensor height |
| Status LED | 40 mm, near the centre line (visible behind the grip) |
| Receiver coil connector, 2-pin | At the rear edge, cable leaving backwards |
| BAT+ wire pad | Front end, 2.3 mm from the left edge seen from the parts side with the front at the top, beside the fuse |
| BAT- wire pad | Rear end |
| Cell thermistor wire pads | **Two separate pairs**: controller at 18 and 21 mm, charger at 25 and 33 mm |

## Button

One magnet moving 1.5 mm changes the field only about 1.7 times. No digital Hall
switch has thresholds tight enough for that, so the sensor is **linear**, powered
from a controller pin and sampled about 20 times a second. Firmware learns the
resting level and looks for a rise.

| Item | Value |
|---|---|
| Magnet | 4 x 2 mm N35 disc, **north pole facing the board**, so the reading rises on a press |
| Sensor | DRV5053RA linear Hall, output to PA6, supply switched by PA0 (low = on) |
| Field at the sensor, calculated | 6.1 to 7.3 mT at rest, 10.2 to 12.6 mT pressed |
| Assumes | Sensing plane 0.9 to 1.45 mm above the board, 1.2 T magnet, on its axis |

## Cartridge space

**Fixed.** Every cartridge, now and later, must fit this, so that the tube, chassis, grip,
board and cell never change. `mechanical/check.mjs` checks the length and width.

| Item | Value |
|---|---|
| Room inside the tube | Z = 0 to **-71.3 mm**, in a 21.0 mm bore |
| Plug and sleeve | 20.7 mm diameter |
| Front collar | At most 25 mm diameter, flush with the tube. It rests on the tube end at Z = 0 |
| O-rings | Two 18 x 1.5 mm, in 18.6 mm grooves 2 mm wide, centred at Z = -9.5 and -13 |
| Front screws | Two M2 along X, one on each side, at Z = -3.5. 1.6 mm pilot holes, 4 mm deep |
| Rear joint | Socket 16.2 mm diameter and 6 mm deep, open to the rear. Takes the chassis spigot |
| Joint pins | Two of 1.75 mm filament along X, at Y = +5.2 and -5.2, Z = -68.3 |
| Wires | Leave through the socket to the 4-pin plug. No fifth wire, so no position sensor |
| Ahead of Z = 0 | Free. **Neck, shaft, boot and front opening always belong to the cartridge**, never to the handle |

Sonic heads share cartridge B's **motor bay**. Only three parts change with the head: the
front, the shaft end and the boot.

| Joint between motor bay and front | Value |
|---|---|
| Face | Flat, at Z = +0.8, 25 mm diameter |
| Screws | Three M2 x 8, at X, Y = 0, +8.6 and +8.2, -3 and -8.2, -3 mm |
| Seal | One 10 x 1.5 mm O-ring in the front, in a groove 1.15 mm deep, inside the screws |
| Centring | 8.9 mm spigot in the bay's 9 mm bore. It also holds the shaft O-ring |
| Shaft | Shaft end up to the 8 mm metal collar on the motor shaft |

## Cartridge ID

A 1% resistor in the cartridge, between ID and GND. The board pulls ID up with 10 kohm.

| Cartridge | Resistor | Code expected | State |
|---|---:|---:|---|
| Spare | 1 kohm | 372 | Free |
| B, Sonicare-type | 3.3 kohm | 1016 | In use |
| C, Xiaomi and Soocas-type | 5.6 kohm | 1470 | Reserved |
| A, Oral-B classic | 10 kohm | 2048 | In use |
| D, Oral-B iO | 18 kohm | 2633 | Reserved |
| E, one more sonic shaft | 33 kohm | 3143 | Reserved |
| Spare | 68 kohm | 3570 | Free |

The firmware accepts a code within 200 of the expected one, and must refuse reserved and
spare values until that cartridge exists. The reasons for C, D and E are in
[head compatibility](../docs/09-head-compatibility.md). None of them is designed.

The connector must be keyed so it cannot be fitted backwards.

## Safety items that cross both sides

- About 1.5 A hold resettable fuse on the board. The wire from the cell contact to it
  is unprotected, so it must be short and insulated.
- The insulating film between board and cell is **mandatory**, at least 0.1 mm thick.
- Vent path: open cell bay and board slot, coil bore, 3 mm hole, membrane. Keep it
  open. Glue behind the coil stays under 0.5 mm.

## Coils

| Coil | Limit |
|---|---|
| Handle receiver, with ferrite | 16.0 mm diameter, 2.0 mm thick; sits behind a 1.2 mm floor |
| Dock transmitter, with ferrite | 30 mm diameter, 3.0 mm thick; sits behind a 1.2 mm floor |
| Expected gap between coils | About 3 mm including clearance |

Coils the tuning is calculated for: Wurth 760308101219 (15 x 0.6 mm) in the handle,
TDK WT303012-12F2-ID (30 x 2.15 mm) in the dock. Another coil means new capacitors.

The controller pin table is in [electronics](electronics/README.md).

## Dock heat sensing

| Item | Space |
|---|---|
| Thermistor, on wires from the board | In the open centre of the coil, against the cup floor. At most 0.8 mm thick; the wires cross the coil in the slack above it |
| Thermal switch, in the 5 V line | Pocket 20 x 8 mm, 5 mm high, touching the edge of the coil. The chosen one has a metal case: insulate it |

## Dock board

| Item | Value |
|---|---|
| Outline | 40.0 x 20.0 mm, 1.6 mm thick |
| Parts | One side, 4 mm maximum height |
| USB-C receptacle | Centred on one 20 mm edge, flush with the edge |
| Coil | Two wire pads |
| Mounting | Lies in a pocket and is potted; no screws |
