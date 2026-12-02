# Editable studio content

Start with a copy of `scripts/studio.lua`. Give the copy a unique top-level `id`, edit the definitions and open it with **File → Open Lua pack**. The first tool and its first compatible color and paper become active. Use **File → Use original kit** or **Use local kit** to switch on the same sheet. The native application stores the active local pack in its preference directory. The web application stores it in IndexedDB. To transfer a custom studio, take its Lua file and the wet project to the other device, import the pack, then open the project.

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

Set `paint=true` on a brush, watercolor or cotton-paper entry. A pack that registers a brush needs a watercolor in the ink group. Set `medium="acrylic"` on an acrylic brush, paint or ground. Use `medium="oil"` for oil brushes, paints and primed canvas. Both media use the same three groups and require a compatible paint for their brushes. Give each acrylic paint a pigment slot with `color=0`, `1` or `2`. Supply the six optical coefficients in its `values` table. Ink-only API 1 packs can omit both medium fields. The optional `extra=true` flag reveals a supply through **More nibs & shimmer**. In the watercolor kit, **More papers** also exposes writing papers.

A watercolor has a pigment slot `color=0`, `1` or `2`. Supply `absorbR/G/B` and `scatterR/G/B` as six separate values, such as `absorbR=0.86` and `scatterR=0.005`. The brush carries these coefficients with each load. Editing a formula or importing a pack preserves the colors already on the sheet. Both the renderer and the pigment-settling model sample an optional paper tile over a 9 mm repeat.

The pressure callback receives normalized force and tilt away from the surface normal in degrees. Its result is clamped to 0–1. The host exposes the Lua math library and bounds the script's memory and instruction budget. A rejected pack leaves the current pen and sheet available. The engine's [parameter declarations](../engine/sheet.c) supply the keys, source notes, legal ranges, units and defaults for the inspector and pack validator.

| Group | Quantities |
| --- | --- |
| Nib and feed | Tip width and flex in mm, aspect and virtual force as ratios, rotation in degrees, feed in µL/s, capacity in µL, stationary flow in µL/s, moving film load in µL/mm, bridge speed in mm/s |
| Brush | Bundle width and exposed length in mm, stiffness in N/mm, splay and aspect as ratios, capacity in µL, release per second, water drop in µL |
| Watercolor | Pigment load in g/L, liftable and granulating mass fractions, RGB absorption and scattering per reference coat |
| Acrylic | `solids` is wet solids volume fraction, `binder` is polymer volume fraction within dry solids, `paintViscosity` is apparent viscosity in Pa·s, `dryScale` is a dimensionless vapour transfer factor, `filmTemperature` is the minimum formation temperature in °C, `formationTime` is a time constant in minutes, `finish` is normalized dry gloss. `absorbR/G/B` and `scatterR/G/B` set pigment optics per reference coat. |
| Oil paint | `oilBinder` is the binder volume fraction of solvent-free paint and `oilSolvent` is the volatile volume fraction of the wet load. `oilYield` is fresh yield stress in Pa, `oilConsistency` the consistency in Pa·sⁿ, and `oilPower` the dimensionless shear-thinning exponent. `oilDays` sets days to half oxygen uptake at 0.4 mm, 20 °C and 101.325 kPa. `oxygenGain` is effective retained oxygen capacity in g/g of initial binder. `solventMinutes` sets the reference solvent half-life in minutes. Oil pigment slots and RGB optical coefficients follow the brush pack convention. |
| Oil brushes and ground | `bristleDrag` sets the mobile fraction available for displacement at full contact. `bristlePitch` is bundle spacing in mm. `weaveHeight` scales the normalized ground relief in mm. |
| Drop-forming paper | `advancingAngle` and `recedingAngle` set the effective ink–paper contact angles in degrees. A positive advancing angle above the receding angle enables stationary bead deposition. The original writing papers use the film and pore model. |
| Gold shimmer | Flake concentration in g/L, diameter in µm, settling rate at 20 µm per second, mean tilt and angular spread in degrees |
| Ink | Viscosity in mPa·s, surface tension in mN/m, colorant concentration in g/L, binding rate per second, water activity as a ratio |
| Paper and support | Uptake and backing drainage per second, wicking in mm²/s, fibre anisotropy and tooth as ratios, pore capacity in µL/mm², `groundR/G/B` for the dry ground's normalized sRGB reflectance |
| Room and light | Temperature in °C, RH in percent, absolute pressure in kPa, support slope and lamp angles in degrees, lamp intensity as a ratio, cap position in percent of sheet and height in mm |

To share the current settings independently of a page, name a copy in Advanced and choose **File → Export preset**. The text format records schema, source pack, source tools, physical units and resolved values. An imported preset needs the matching pack. A wet project additionally stores the physical clock, seed, ordered cell contents, tool reservoirs and their ledger in a little-endian checksummed file. LCW3 adds the brush load, resolved paper relief, wet pigments, ordered glazes, rinse totals, carrier flakes and deposited orientations. Its pen record remains readable by the shared earlier-format reader. LCW4 adds ordered acrylic layers, water in the surface, interior and ground, pigment identity, polymer, coalescence, age, material properties and the retained brush load. Artwork made with earlier supplies can keep its earlier format. LCW5 adds chronological oil layers, binder, pigment and solvent volumes, retained oxygen, work left on the brush, and each raised bead’s location, footprint, volume, dye and wetting properties. Reopening resumes at the stored simulation tick. The current reader accepts LCW1–LCW5 and older LCP1 presets. It validates a candidate before replacing the sheet. [Acrylic worked example](acrylic-bench.md) · [Oil and bead examples](oil-bench.md)
