## 1. Measurements and platform skeleton

- [x] 1.1 Pin SDL3, Lua, Emscripten, OpenSpec and CMake build inputs. Establish native and web presets on main.
- [x] 1.2 Define a reference laptop and phone. Record benchmark scenes, grid and output sizes, collection method and frame budgets.
- [x] 1.3 Prepare provenance-tagged fixtures for the published blot/line, ink deposition and smudge-time cases. Declare fit and holdout sets and error tolerances.
- [x] 1.4 Open an SDL3 surface and GL context on all four targets, load one loose Lua preset and shader, and build a headless CTest runner.

## 2. Pen, paper and environment

- [x] 2.1 Give the sheet physical dimensions. Add surface and pore water, dye, suspended/deposited particles, cartridge and feed reservoirs with a conservation ledger.
- [x] 2.2 Implement fixed-clock transport, capillary exchange, fibre-direction wicking, stable wet/dry fronts and support boundary conditions.
- [x] 2.3 Implement room temperature, RH and total-pressure coupling for aqueous evaporation in the supported range and check it against an independent calculation.
- [x] 2.4 Add round, stub and flex contact geometry, pressure mapping, angle, feed resistance, depletion and recovery. Verify area deposition when a nib spans less than a display pixel.
- [x] 2.5 Fit and test the two writing papers, first dye and pigment inks and gold-hued dye preset. Report each held-out line, blot and smudge result with its uncertainty.

## 3. Artist controls and content

- [x] 3.1 Expose Lua tool/material registrations and stroke-level callbacks. Validate units, identifiers, API versions, required files and bounded parameter ranges.
- [x] 3.2 Create the simple first-launch pen toolbar and closed Advanced groups for nib/feed, ink, sheet/support and room/light.
- [x] 3.3 Add unit-aware numeric entries, useful sliders, source and uncertainty notes, group reset, named preset copy, comparison stroke and persistent import/export.
- [x] 3.4 Normalize SDL3 mouse, touch and stylus events. Implement pinch and pan, palm handling, cancellation, duplicate suppression and pressure/angle fallbacks.
- [x] 3.5 Render the sheet on its support with validated ink optics, wet sheen, directional lighting, and a movable pen cap or block.

## 4. Documents and release

- [x] 4.1 Serialize a wet project with its time, tool, studio and resolved presets. Restore it on another target and handle unsupported or incomplete saves.
- [x] 4.2 Implement stroke undo/redo, atomic native save, transactional browser save, project file download/import and clean or lit PNG export.
- [x] 4.3 Test external scripts, graphics, sounds and shaders in relocatable native packages and under the web project path. Reopen an imported local web pack.
- [x] 4.4 Gate first-party C and Lua unit lines independently at 95% or more and check any handwritten web adapter at the same threshold. Publish denominators, branch data and exclusions.
- [x] 4.5 Run full application replays for writing, parameter edits, starvation/refill, wet save/reopen, shadow movement, mobile gestures and export. Capture numerical and render failures.
- [ ] 4.6 Measure frame time, peak memory and touch/pen latency on the reference devices. Exercise iOS Safari and Android Chrome on hardware.
- [x] 4.7 Package original code and artwork under their respective licenses and record asset credits. Deploy the exact passing main web artifact to Pages, verify public assets and a stroke, then mark the top README link live.


## Verification record

The [reference bench](../../../docs/reference-bench.md) records fitted and held-out comparisons, grid refinement and performance. CTest covers the physical and document kernels, the Lua catalog, input normalization, actual OpenGL rendering and the native painting replay. The browser replay writes with mouse and touch, checks a rollback during a pinch, transfers a wet sheet to and from the native engine, reopens a local Lua pack and exports both PNG views. The [main-branch workflow](https://github.com/stbange/liquid_color/actions/workflows/studio.yml) records packaging and public deployment.

Task 4.6 awaits measurements on the named physical laptop, Android phone, iPhone and pen display. The release benchmark and browser benchmark are available for those runs. Software-rendered cloud timings and mobile emulation results are recorded separately.

The first public release passed the three native jobs, WebAssembly build, browser replay and deployment smoke test on main. The public README link was also followed from a fresh browser session to write with a mouse and touch. [First passing publication](https://github.com/stbange/liquid_color/actions/runs/46769427936)
