## Context

The reference action is a nib touching the sheet, pausing to make a blot, then moving at a known speed. Public measurements give different observables for that action, including width, mass deposited and time until a test touch ceases to smudge. A useful model should predict each observable separately.

## Decisions

1. Implement a portable C17 core and normalized commands for sheet coordinates, physical time, tool selection and device axes. Use a fixed clock with stability-limited substeps. Extend the path from an input event through contact, feed transfer, paper transport, evaporation, deposition and rendering. Unit-test that path's numerical components independently.
2. Track reservoir and feed volume, surface and pore liquid, dissolved dye, suspended particles and deposited colorant. Use a reversible pressure-to-tine-deflection curve within safe preset bounds. Compute ink transfer from available supply, contact geometry and driving pressure. Carry conservation across the nib, paper and any collected waste.
3. Give each artist-editable model parameter an identifier, units, default, domain and provenance. Use this declaration for a Lua preset, an advanced editing control and project serialization. Keep the first-launch toolbar small. Generate a repeatable comparison stroke using the same engine as the painting.
4. Choose one ordinary writing paper and a second of different absorbency. Model tooth, fibre direction, permeability and sizing. Presets can be fitted from published cases. A rice-paper experiment checks one material and geometry. Record any limits when applying it to other papers.
5. Normalize SDL3 mouse, finger and stylus input. Use a capability-aware mobile palette and a two-contact navigation gesture. Keep fallback sliders for missing pressure or tilt axes. Set up desktop GL and WebGL 2 context-loss recovery from CPU-authoritative document state.
6. Render a directional light, wet-dependent specular response, a support and one movable caster. The base gold-hued ink uses wavelength-dependent absorption. Metallic flake reflectance is a later content and physics change with its own acceptance evidence.
7. Serialize the state, time, seed, resolved preset parameters and required pack identities. Restoring a saved file resumes the recorded tick regardless of elapsed wall time. Use atomic or transactional writes, bounded chunk validation, and stroke-level undo/redo. Opening a painting reads data and uses enabled script packs.
8. Use a relocatable content directory on native systems and the same relative URLs on Pages. Scripts, shaders, graphics and sounds remain editable. Give locally imported web packs durable storage. Keep the browser runtime single-threaded for the first release and avoid a requirement for special hosting headers.

## Alternatives and risks

- A coarse field can hide a fine tip at full-page scale. Compare area-based deposition and local refinement against the reference before raising the whole canvas resolution.
- Feed resistance, paper uptake and viscosity can yield similar line widths. Fit using independent width, transfer and smudge observations and record underdetermined parameters as ranges.
- Device pressure is commonly normalized. Record the device curve for force-sensitive calibration and use a consistent virtual pressure for mouse and touch.
- A source with unspecified room conditions can still support relative comparisons. Validate environmental response against a documented transport calculation or measurements with known conditions.

Acceptance targets, source links, platform packaging and release gates are in the [implementation plan](../../../docs/implementation-plan.md).
