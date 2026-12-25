# CAD and PCB tools from a Claude session

Checked on 2026-12-25, on the Windows 11 machine this project is developed on.

| Job | Use | Version | Fallback |
|---|---|---|---|
| Mechanical CAD | SolidCraft | 0.72.0 | FreeCAD 1.1.3 (installed; only used here to check files) |
| Schematic and PCB | Kelvin, writing KiCad files | 0.2.0 | KiCad 10.0.8, by hand or through its Python API |
| Independent PCB checks | `kicad-cli` | 10.0.8 | none needed |
| Print checks and slicing | OrcaSlicer | 2.2.0 | Bambu Studio 2.9.2 (installed, not tested) |

**Decision: design the PCB in Kelvin and check it with KiCad.** They are not
competing formats. Kelvin saves ordinary `.kicad_pro`, `.kicad_sch` and
`.kicad_pcb` files, so anyone can open the board in KiCad without Kelvin. Kelvin
adds what a session needs: it builds, places and routes from one script and runs
DRC and ERC on save. KiCad has no comparable session tool, so it is the second
opinion and the fallback.

## SolidCraft

From a session, use the `mcp__solidcraft__*` tools. Read
`skill_reference {"skill":"solidcraft-modeling"}` first, then build with
`run_script`. Units are mm and Z is up.

- **File access:** the session server can only write to its own temp folder. An
  export elsewhere is refused, and the error lists the allowed folder. Export
  there and copy the files into the repo before the session ends. Starting the
  server with `--allow-path <repo>` would remove this step.
- **Visibility:** it runs without a window unless the SolidCraft app is open
  with Preferences > Assistant > Agents through MCP enabled.

For parts kept in the repo, prefer a command script and the command line. It
reads and writes any path and rebuilds with other parameter values. Example,
`cup.json`:

```json
{"commands": [
  {"command": "parameters.add", "params": {"name": "D", "expression": "28 mm"}},
  {"command": "solid.cylinder", "params": {"diameter": "D", "height": 12, "base": [0, 0, 0], "name": "Outer"}},
  {"command": "solid.cylinder", "params": {"diameter": "D - 4 mm", "height": 10, "base": [0, 0, 2], "operation": "cut", "name": "Bore"}}
]}
```

In Bash:

```bash
SC="/c/Program Files/SolidCraft/solidcraft-cli.exe"
"$SC" run cup.json --param "D=32 mm" --out cup.step --out cup.stl --out cup.3mf --save cup.sc
"$SC" snapshot cup.sc --out cup.png
```

`timeline.export_script` turns a design built in a session into such a script.

To fit an enclosure around a board, export the board to STEP (below) and load
it with `"$SC" run board.step --save board.sc`.

## Kelvin

From a session, use the `mcp__kelvin__*` tools and the `kelvin` skill.

- **New board:** `do {path: "hardware/x.kicad_pro", create: true, save: true, code}`
  where `code` returns `kelvin.build({parts, nets, board, finish})`. The search
  `guide:design` has a full example.
- **Saved or not:** only `persisted: true` in the reply means the files were written.
- **Review:** `return kelvin.inspect({refill: true, layout: true})`.
- **Gerbers, drills, BOM and placement:** add `deliver: {folder: "fab"}` to a save.
- **Not checked by its review:** creepage, impedance, thermal vias and antenna
  clearance. Check these by hand, especially around the charger and any antenna.
- **Location:** Kelvin runs from `%USERPROFILE%\Downloads\Kelvin\bin\kelvin.exe`
  and is not on `PATH`. Clearing out Downloads would break it.

## KiCad

`kicad-cli` is not on `PATH`. Run these on every board before calling it done:

```bash
K="/c/Program Files/KiCad/10.0/bin/kicad-cli.exe"
"$K" sch erc --severity-all --exit-code-violations -o erc.rpt board.kicad_sch
"$K" pcb drc --schematic-parity --severity-all --exit-code-violations -o drc.rpt board.kicad_pcb
"$K" pcb export step --subst-models -f -o board.step board.kicad_pcb
```

Messages are in Spanish, so read the exit code (0 means no violations) rather
than the text. If Kelvin stops working, script boards with
`C:\Program Files\KiCad\10.0\bin\python.exe` and `import pcbnew`. That covers the
board only; the schematic would have to be drawn in the KiCad app.

## Print check

```bash
"/c/Program Files/OrcaSlicer/orca-slicer.exe" --info part.stl
```

Look for `manifold = yes` and the expected size.

## What was tested

The test files were throwaway and are not in the repo.

- **CAD:** a 28 mm cup with a shaft hole, built in a SolidCraft session, then
  rebuilt at 32 mm from the command line. FreeCAD read both STEP files with the
  exact volume calculated by hand, and both STL files were watertight and within
  0.05%. OrcaSlicer reported the 32 mm STL as manifold.
- **PCB:** a two-layer 30 x 20 mm board with a connector, resistor and LED,
  built and routed by Kelvin. `kicad-cli` found 0 ERC, DRC, unconnected and
  schematic-parity problems. Kelvin's Gerber and drill check passed.
- **Together:** the board's STEP file loaded into SolidCraft.
- **Not tested:** slicing to G-code, a physical print, a board order, and a
  board with a fine-pitch chip or a charger.
