## Why

Fountain-pen ink on writing paper provides a measurable starting point for Liquid Color. One page of handwriting exercises nib geometry, ink supply, paper uptake, evaporation, mobile input and the ability to resume a still-wet painting.

## What Changes

- Ship a pen loaded on first launch, several nibs, writing papers and ink presets. Artists can write immediately and open detailed settings when they want to tune the materials.
- Model finite ink transfer, wicking, deposition and room-dependent drying. Render a lit sheet on a support with movable shadow-casting objects.
- Persist one physical sheet, the tool and the wet state. Provide undo/redo, native and web project interchange, and PNG export.
- Deliver a portable C/SDL3/OpenGL runtime and artist-editable external Lua and assets on four targets. Publish the tested web artifact from main.

## Capabilities

### New Capabilities

- `pen-and-paper` specifies observable nib, transport, deposition and environmental behavior.
- `artist-presets` specifies first use, advanced parameter editing and repeatable use of custom presets.
- `painting-session` specifies input, lighting, document continuity and export.
- `studio-distribution` specifies loose content, platforms, quality evidence, licensing and publication.

### Modified Capabilities

None.

## Impact

One C solver serves native, Wasm and headless tests. An embedded Lua interpreter and external assets expose the tool and material definitions. The [implementation plan](../../../docs/implementation-plan.md) sequences watercolor, brushes, acrylic, oil and mixed-media work after the pen release. The [calibration catalog](../../../docs/calibration.md) provides the initial published comparisons.
