## 1. Measurements and platform skeleton

- [ ] 1.1 Pin SDL3, Lua, Emscripten, OpenSpec and CMake build inputs. Establish native and web presets on main.
- [ ] 1.2 Define a reference laptop and phone. Record benchmark scenes, grid and output sizes, collection method and frame budgets.
- [ ] 1.3 Prepare provenance-tagged fixtures for the published blot/line, ink deposition and smudge-time cases. Declare fit and holdout sets and error tolerances.
- [ ] 1.4 Open an SDL3 surface and GL context on all four targets, load one loose Lua preset and shader, and build a headless CTest runner.

## 2. Pen, paper and environment

- [ ] 2.1 Give the sheet physical dimensions. Add surface and pore water, dye, suspended/deposited particles, cartridge and feed reservoirs with a conservation ledger.
- [ ] 2.2 Implement fixed-clock transport, capillary exchange, fibre-direction wicking, stable wet/dry fronts and support boundary conditions.
- [ ] 2.3 Implement room temperature, RH and total-pressure coupling for aqueous evaporation in the supported range and check it against an independent calculation.
- [ ] 2.4 Add round, stub and flex contact geometry, pressure mapping, angle, feed resistance, depletion and recovery. Verify area deposition when a nib spans less than a display pixel.
- [ ] 2.5 Fit and test the two writing papers, first dye and pigment inks and gold-hued dye preset. Report each held-out line, blot and smudge result with its uncertainty.

## 3. Artist controls and content

- [ ] 3.1 Expose Lua tool/material registrations and stroke-level callbacks. Validate units, identifiers, API versions, required files and bounded parameter ranges.
- [ ] 3.2 Create the simple first-launch pen toolbar and closed Advanced groups for nib/feed, ink, sheet/support and room/light.
- [ ] 3.3 Add unit-aware numeric entries, useful sliders, source and uncertainty notes, group reset, named preset copy, comparison stroke and persistent import/export.
- [ ] 3.4 Normalize SDL3 mouse, touch and stylus events. Implement pinch and pan, palm handling, cancellation, duplicate suppression and pressure/angle fallbacks.
- [ ] 3.5 Render the sheet on its support with validated ink optics, wet sheen, directional lighting, and a movable pen cap or block.

## 4. Documents and release

- [ ] 4.1 Serialize a wet project with its time, tool, studio and resolved presets. Restore it on another target and handle unsupported or incomplete saves.
- [ ] 4.2 Implement stroke undo/redo, atomic native save, transactional browser save, project file download/import and clean or lit PNG export.
- [ ] 4.3 Test external scripts, graphics, sounds and shaders in relocatable native packages and under the web project path. Reopen an imported local web pack.
- [ ] 4.4 Gate first-party C and Lua unit lines independently at 95% or more and check any handwritten web adapter at the same threshold. Publish denominators, branch data and exclusions.
- [ ] 4.5 Run full application replays for writing, parameter edits, starvation/refill, wet save/reopen, shadow movement, mobile gestures and export. Capture numerical and render failures.
- [ ] 4.6 Measure frame time, peak memory and touch/pen latency on the reference devices. Exercise iOS Safari and Android Chrome on hardware.
- [ ] 4.7 Package original code and artwork under their respective licenses and record asset credits. Deploy the exact passing main web artifact to Pages, verify public assets and a stroke, then mark the top README link live.
