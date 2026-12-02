[Open the live Liquid Color studio](https://stbange.github.io/liquid_color/)

# Liquid Color

Hold a fountain pen still to grow an ink bead, glaze a watercolor wash, work heavy-body acrylic on gessoed board or drag oil paint into ridges on canvas. A pen draws from a cartridge and feed. A brush carries a finite load and picks up mobile paint when it crosses a wet stroke. Humidity, temperature and pressure govern water loss. A directional lamp lights the sheet, its support and a movable pen cap. [Ink measurements](docs/reference-bench.md) · [Watercolor and shimmer measurements](docs/watercolor-bench.md) · [Acrylic drawdowns](docs/acrylic-bench.md) · [Oil and ink-bead measurements](docs/oil-bench.md)

## Write and save

Draw directly on the sheet with a mouse, pen or finger. A tablet supplies pressure and tilt when available. Pick a nib, ink or paper in the tools panel on desktop. On a phone, tap **Tools**. Use two fingers to zoom and pan. The mouse wheel zooms around the pointer.

Choose **Ink drop study** with the fountain pen selected. Hold the nib still on the hard-sized sheet, lift it, then choose **Inspect surface** and tap the bead. **Side section** shows its true-scale profile in millimetres. **Oblique view** lets you rotate the view and lamp independently while the physical clock is stopped. On a phone, reopen **Tools** to select **Inspect surface**. [Ink-drop experiment](docs/ink-drop-study.md)

Choose **Watercolor** in the kit to use a round, flat, mop or rigger brush. Select **Cold press** or **Hot press**, then a paint. **Clean water** wets the sheet. **Damp lift** picks up accessible pigment, and **Rinse** empties the brush. **Water drop** places one measured drop at the next contact. For a glaze, let the first wash dry before applying the next color. Switching kits keeps your sheet.

Choose **Acrylic**, then **Gesso board** to paint with a filbert or flat brush. Cross a fresh stroke to mix its color, then try **Advance 10 min** and cross it again to feel how much less paint the brush picks up. **Advance 1 min** gives finer control. Turn the lamp in Advanced to see the raised edges.

Choose **Media → Oil**, select **Primed canvas**, then pull the hog bristle or filbert through a fresh stroke. Change color and cross it to pick up paint. **Dry brush** lifts mobile material and **Thinner** adds solvent. **Advance 1 hour** and **Advance 1 day** age the sheet. Use **Inspect surface** on a ridge to compare its profile with a bead.

Choose **Fountain pen → More nibs & shimmer** for extra-fine and broad tips or **Gold shimmer**. On a dry shimmer stroke, rotate the lamp in Advanced to see deposited flakes catch the light.

**Advanced settings** opens the active tool, material, paper and room controls. The arrows select the next quantity in a group. Each quantity has a slider, numeric entry, unit, range and source default. Compare strokes draws the source stroke above the edited stroke. Save a named copy to keep a personal preset. In **Room & light**, select **Move pen cap**, place it on the sheet, then select the control again to resume writing.

**File → Save in studio** stores the wet sheet on this device. **Export sheet** writes a portable `.lcw` document. **Open sheet** restores the physical clock, material, pen and studio. **Pause drying** freezes the clock. **Advance 1 s** steps it deliberately. Undo and redo restore entire strokes. Use **Artwork** for the clean PNG or **Lit studio** to include the lighting, support and shadow. Desktop shortcuts include Ctrl/Cmd+S, Ctrl/Cmd+O and Ctrl/Cmd+Z.

## Build and test

Install a C17 compiler, CMake 3.24 or newer, Ninja and Python 3. The tested tool versions are CMake 3.31.6, SDL 3.4.22, Lua 5.4.8 and Emscripten 4.0.15. CMake downloads and verifies the dependency archives. On Linux, install the SDL3 desktop development headers for your display server and OpenGL. The CI workflow lists the packages for Ubuntu. [Build workflow and native packages](https://github.com/stbange/liquid_color/actions/workflows/studio.yml)

```sh
cmake --preset native
cmake --build --preset native
ctest --preset native
```

Launch `build/native/bundle/liquid_color` or `liquid_color.exe` on Windows. The executable finds its content relative to its own directory. Keep the scripts, assets and license notices beside it when moving an installation. For headless Linux tests use `xvfb-run -a ctest --preset native`.

Activate Emscripten 4.0.15 in the current shell, then build and serve the web bundle.

```sh
cmake --preset web
cmake --build --preset web
python -m http.server 8000 --directory build/web/bundle
```

Open `http://localhost:8000/`. The web build fetches each asset from the project directory. It keeps local sheets and imported content in IndexedDB. Export a project to transfer it to another browser or computer. The publication workflow tests the exact web directory under the repository prefix before deploying it from main.

## Extend the studio

Edit `scripts/studio.lua` beside the executable or import a local API 1 Lua pack from **File → Open Lua pack**. A pack registers nibs, brushes, inks, watercolor pigments, acrylic and oil formulations, grounds, paper grain and a pressure callback. The C engine owns the simulation, document format, renderer and platform integration. [Pack format and units](docs/content-packs.md) · [Bundled Lua source](scripts/studio.lua)

## Project records

- [Detailed implementation plan, including brushes, watercolor, acrylic and oil](docs/implementation-plan.md)
- [Physical reference bench and current limitations](docs/reference-bench.md)
- [Scientific sources and calibration protocol](docs/calibration.md)
- [Proposed fountain-pen drop study and side-view inspection](docs/ink-drop-study.md)
- [Milestone 5 oil and impasto checklist](openspec/changes/add-oil-paint/tasks.md)
- [Milestone 4 acrylic checklist](openspec/changes/add-acrylic-paint/tasks.md)
- [Milestone 3 watercolor and shimmer checklist](openspec/changes/add-watercolor-and-shimmer/tasks.md)
- [Milestones 0–2 OpenSpec checklist](openspec/changes/build-fountain-pen-studio/tasks.md)
- [Coverage gates, reports and painting-session tests](docs/verification.md)

Original code, shaders and Lua scripts use the MIT License. Original artwork and sound use CC BY 4.0. Font, dependency and data credits retain their source terms. [Code license](LICENSE) · [Art license](assets/LICENSE-CC-BY-4.0.txt) · [Credits](assets/CREDITS.md)
