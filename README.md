[Open the live Liquid Color studio](https://stbange.github.io/liquid_color/)

# Liquid Color

Write on a physical sheet with a fountain pen. Ink comes from a finite cartridge and feed, spreads along the paper fibres, binds and dries at the room's temperature, humidity and pressure. Four nibs, three inks and two writing papers ship with the first studio. The paper rests on a lit support beside a movable pen cap. [Measurements, errors and performance results](docs/reference-bench.md)

## Write and save

Draw directly on the sheet with a mouse, pen or finger. A tablet supplies pressure and tilt when available. Pick a nib, ink or paper in **Writing kit** on desktop. On a phone, tap **Tools**. Use two fingers to zoom and pan. The mouse wheel zooms around the pointer.

**Advanced settings** opens the nib, ink, paper and room controls. The arrows select the next quantity in a group. Each quantity has a slider, numeric entry, unit, range and source default. Compare strokes draws the source pen above the edited pen. Save a named copy to keep a personal preset. In **Room & light**, select **Move pen cap**, place it on the sheet, then select the control again to resume writing.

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

Edit `scripts/studio.lua` beside the executable or import a local API 1 Lua pack from **File → Open Lua pack**. A pack registers nibs, inks, papers, an optional paper grain and a pressure callback. The C engine owns the simulation, document format, renderer and platform integration. [Pack format and units](docs/content-packs.md) · [Bundled Lua source](scripts/studio.lua)

## Project records

- [Detailed implementation plan, including brushes, watercolor, acrylic and oil](docs/implementation-plan.md)
- [Physical reference bench and current limitations](docs/reference-bench.md)
- [Scientific sources and calibration protocol](docs/calibration.md)
- [Milestones 0–2 OpenSpec checklist](openspec/changes/build-fountain-pen-studio/tasks.md)
- [Coverage gates, reports and painting-session tests](docs/verification.md)

Original code, shaders and Lua scripts use the MIT License. Original artwork and sound use CC BY 4.0. Font, dependency and data credits retain their source terms. [Code license](LICENSE) · [Art license](assets/LICENSE-CC-BY-4.0.txt) · [Credits](assets/CREDITS.md)
