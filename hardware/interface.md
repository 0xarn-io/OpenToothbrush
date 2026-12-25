# Mechanical and electronic interface, v0.1

The dimensions the case and the boards must agree on. Change them here first.
Nothing here has been checked on physical parts.

## Handle position reference

Tube axis is Z. Z = 0 is the front (head) end of the tube, and the handle runs
towards negative Z. +Y is the button side.

## Handle board

| Item | Value |
|---|---|
| Outline | 15.0 x 50.0 mm rectangle, 1.0 mm thick (the brief said 16 mm; that left too little rail wall) |
| Position in the handle | Front edge at Z = -71, rear edge at Z = -121, with either cartridge; component face at Y = +5.6, facing +Y |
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
| BAT+ wire pad | Front end |
| BAT- wire pad | Rear end |
| Cell thermistor wire pads | Middle |

## Coils

| Coil | Limit |
|---|---|
| Handle receiver, with ferrite | 16.0 mm diameter, 2.0 mm thick; sits behind a 1.2 mm floor |
| Dock transmitter, with ferrite | 30 mm diameter, 3.0 mm thick; sits behind a 1.2 mm floor |
| Expected gap between coils | About 3 mm including clearance |

## Dock board

| Item | Value |
|---|---|
| Outline | 40.0 x 20.0 mm, 1.6 mm thick |
| Parts | One side, 4 mm maximum height |
| USB-C receptacle | Centred on one 20 mm edge, flush with the edge |
| Coil | Two wire pads |
| Mounting | Lies in a pocket and is potted; no screws |
