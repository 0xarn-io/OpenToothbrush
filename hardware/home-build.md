# Can it be built at home?

**The rule, from Arnau (2026-12-25):** a DIY user can build it at home. Every part is printed, bought
as a standard part, or made with hand tools: saw, file, hand drill, pliers, soldering iron.

**Today it is not met.** This page lists what fails and what we propose. Nothing below is drawn yet
unless it says so.

## What fails, and the proposal

| Part today | Why it fails | Proposal |
|---|---|---|
| Metal crank | Needs a lathe or drill press | **Printed crank, longer, glued on.** With a 6.6 mm grip the motor shaft need not be cut or filed, and there is no set screw. The motor's strongest pull loads the glue to only about 0.2 MPa; epoxy holds many times that. Costs about 3 mm of handle length |
| Metal link and rocker | Need accurate holes in thin metal | **Slotted rocker, printed.** A bought MR52ZZ ball bearing rolls in the slot, so nothing rubs in a plastic hole. No link. Already drawn for the bench rig, and it fits the handle |
| Loose 2 mm pins, cut from rod | Short cuts are fiddly | One bought **2 x 8 mm steel dowel pin**, a standard size |
| Shaft: 1 mm cross hole | Stainless this thin is very hard to drill by hand | File a flat on the shaft's end and glue it into a D-shaped hole in a longer rocker hub |
| Shaft: E-clip groove | Needs a lathe | A stop that needs no groove. To be designed, see below |
| Shaft: tip thinned from 3 to 2.8 mm, with a flat | The flat is fine with a file. Thinning is slow | **Wait for the gauge pins.** If the head takes 3 mm or 2.5 mm, use rod of that size as it is |
| Cast silicone boot | Mould, mixing, bubbles, curing | **A piece of bought 3 x 5 mm silicone tube**, pushed over the shaft and over a printed nipple on the neck |
| M2 threads cut in the tube's rear end | Needs a tap, and can crack the tube | Plain holes, with the screws cutting their thread in the printed tail plug, as at the front |
| Handle board | Chips with hidden pads and very small parts | **Buy it assembled**, after five hand-built boards have been tested |
| Cartridge B: metal collar, thinned shaft end, second boot | Same reasons | Later, with the lessons from cartridge A |

Fine as they are: all other printed parts, sawing and drilling the tube, ball bearings or bronze
bushes, O-rings, gluing the coil, magnet and vent, and wiring.

## What we do not know yet

- **Slot:** it may knock or wear. The bench rig decides, and its parts are ready to print.
- **Shaft stop:** pushing a head on presses the shaft backwards. Push-on washers for a 3 mm shaft need
  no groove, but are [9 to 9.7 mm wide](https://www.efc-intl.com/compare/shaft---bolt-retainers/starlock-round-uncapped-metric-push-on-fasteners),
  so the neck must grow. The other way is a glued ring between the two bearings, with an opening in
  the motor plate so that the shaft can go in from behind.
- **Silicone tube as boot:** by calculation it takes 0.3 to 1.6 N mm to twist, close to the cast boot's 1.1,
  and it fits inside the neck. Its life, and the seal at the nipple, need a test in water. The O-ring
  behind it stays.
- **Printed crank and rocker in daily use:** heat, creep and a sudden jam. By calculation a jam loads the
  rocker's glue to about 7 MPa, so the filed flat has to carry it.

## Order of work

1. Bench rig with the slotted rocker, as already drawn.
2. Redraw the crank and rocker for glue and the dowel pin, for the rig first.
3. Tube boot and shaft stop in a new neck, once a real neck has been measured.
4. Tube screws.
