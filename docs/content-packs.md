# Editable studio content

Start with a copy of `scripts/studio.lua`. Give the copy a unique top-level `id`, edit the definitions and open it with **File → Open Lua pack**. The first nib, ink and paper in each group become active. Use **File → Use original kit** or **Use local kit** to switch on the same sheet. The native application stores the active local pack in its preference directory. The web application stores it in IndexedDB. To transfer a custom studio, take its Lua file and the wet project to the other device, import the pack, then open the project.

```lua
return {
  api = 1, id = "field_notes",
  nibs = {{id="stub", name="Field stub", values={tip=0.85, aspect=0.25, angle=33}}},
  inks = {{id="blue", name="Blue ink", color=0, values={concentration=35}}},
  papers = {{id="notebook", name="Field notebook", values={wick=0.045, uptake=0.05}}},
  pressure = function(force, tilt)
    return math.min(1, force * (1 + math.abs(tilt) / 900))
  end
}
```

The API accepts up to 16 entries per group. Identifiers contain letters, digits, underscores or hyphens. Each entry supplies an identifier, display name and values table. Omitted quantities use the engine's declared defaults. Ink color indices select midnight dye, carbon particles or gold-hued dye in that order from zero. Each paper can include a `tile` array with 64 grayscale bytes in row-major order for a repeating 8 × 8 grain. Larger original artwork, shader source, sound and fonts live under `assets`.

The pressure callback receives normalized force and tilt away from the surface normal in degrees. Its result is clamped to 0–1. The host exposes the Lua math library and bounds the script's memory and instruction budget. A rejected pack leaves the current pen and sheet available. The engine's [parameter declarations](../engine/sheet.c) supply the keys, source notes, legal ranges, units and defaults for the inspector and pack validator.

| Group | Quantities |
| --- | --- |
| Nib and feed | Tip width and flex in mm, aspect and virtual force as ratios, rotation in degrees, feed in µL/s, capacity in µL, stationary flow in µL/s, moving film load in µL/mm, bridge speed in mm/s |
| Ink | Viscosity in mPa·s, surface tension in mN/m, colorant concentration in g/L, binding rate per second, water activity as a ratio |
| Paper and support | Uptake and backing drainage per second, wicking in mm²/s, fibre anisotropy and tooth as ratios, pore capacity in µL/mm² |
| Room and light | Temperature in °C, RH in percent, absolute pressure in kPa, support slope and lamp angles in degrees, lamp intensity as a ratio, cap position in percent of sheet and height in mm |

To share the current settings independently of a page, name a copy in Advanced and choose **File → Export preset**. The text format records schema, source pack, source tools, physical units and resolved values. An imported preset needs the matching pack. A wet project additionally stores the physical clock, seed, ordered cell contents, tool reservoirs and their ledger in a little-endian checksummed file. LCW2 records the local ink formulation and reads earlier LCW1 sheets using their saved ink settings. Project readers validate a candidate before replacing the sheet.
