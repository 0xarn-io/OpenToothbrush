# Mechanical and electronic interface, v0.1

The dimensions the case and the boards must agree on. Change them here first.
Nothing here has been checked on physical parts.

## Handle position reference

Tube axis is Z. Z = 0 is the front (head) end of the tube, and the handle runs
towards negative Z. +Y is the button side.

## Handle board

| Item | Value |
|---|---|
| Outline | 15.0 x 50.0 mm rectangle, 1.0 mm thick, 4 copper layers (the brief said 16 mm; that left too little rail wall) |
| Position in the handle | Front edge at Z = -73.5, rear edge at Z = -123.5, with either cartridge; component face at Y = +5.6, facing +Y |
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

## Cartridge ID

A 1% resistor in the cartridge, between ID and GND. The board pulls ID up with 10 kohm.

| Cartridge | Resistor |
|---|---|
| A, Oral-B classic | 10 kohm |
| B, Sonicare-type | 3.3 kohm |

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
