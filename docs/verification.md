# Painting and verification

The main-branch workflow builds the native studio on Windows, Linux and macOS and the WebGL studio with Emscripten. A publication needs successful native unit and painting sessions, browser units and game replays, OpenSpec validation and the cross-platform C coverage gate. Each native ZIP contains a release executable and editable content. The Pages job deploys the same web artifact that passed browser testing. [Current builds, packages and reports](https://github.com/stbange/liquid_color/actions/workflows/studio.yml)

## Unit denominators

| Gate | Counted source | Report |
| --- | --- | --- |
| First-party C, ≥95% | Executable physical source lines in `engine` and `app`. GCC supplies native Linux counters. MinGW GCC instruments the Windows document implementation, including replacement under a live file lock. Clang instruments the WebAssembly application, including browser-specific entry points. A line appearing in multiple builds counts once and passes when any applicable unit run executes it. All first-party production C files must appear. | `cross-platform-unit-coverage/unit-lines.json` contains per-file and total numerators and denominators. Linux reports include HTML, branch counts and functions. Windows and Wasm provide LCOV branch records. |
| Shipped Lua, ≥95% | The Lua 5.4 VM lists executable lines of the external studio chunk and pressure callback. The unit runner records executed lines with the line hook. | The CTest log records 38 of 38 executable lines. The shipped callback clamps using Lua's math library and has no Lua conditional branches. |
| Handwritten web JavaScript, ≥95% | Node's V8 coverage includes `web/shell.js` and `web/bridge.js`. Tests exercise successful and failed fetches, local storage, file transfer, mobile entry, lifecycle and the benchmark. | `browser-session/adapter.info` records 122 of 122 lines and 61 of 61 branches for this release. |

The native unit runner and the instrumented Wasm unit application include the real SDL/OpenGL application components. The browser test retrieves the compiled Clang counters from the unit application's filesystem. The release Wasm has a separate output directory. Game runs begin after collecting unit coverage. Vendored libraries, generated Emscripten glue, build scripts and test drivers are outside the production-language denominators. Compiler branch instrumentation differs across targets, so each compiler retains its own branch report.

## Painting sessions

The engine tests exercise sealed mass balance, humidity, pressure and temperature response, subpixel and angled contact, starvation, mixing and earlier wet-document migration. Application tests check duplicate suppression, pen axes, palm input, editing, document restoration and matching timed input at two frame cadences.

The native game drives the event queue and the actual widgets. It writes with a stub, undoes and redoes a stroke, changes studio conditions, moves the cap, pauses and reopens the sheet, refills an empty feed and tests a cancelled finger stroke during a pinch. A render fixture samples the predicted shadow footprint after rotating the lamp and verifies that the wet material and clock remain fixed. Clean and lit PNGs are read back from disk.

The web game uses the packaged canvas under the GitHub project prefix. It physically draws with browser mouse and touch input, transfers a wet file written by the native engine, exports it back for native verification, persists a fourth ink and custom paper grain in IndexedDB, opens the compact toolbar after resizing a desktop session, and checks both PNG exports. A fresh public session writes again after deployment. Browser failures capture the visible frame and observed application state. [Browser test](../tests/browser_game.py) · [Native replay](../tests/app_test.c)

The watercolor unit runner checks brush depletion, a moisture boundary, a displaced pigment ring, lift and rinse, two paper reliefs, repeated glazes, flake settling and wet-state serialization. A second implementation independently checks the finite-layer optical calculation. The native replay measures pixel brightness at a predicted dry flake as the lamp rotates over matched dye and shimmer strips. Browser sessions paint with a brush using mouse and touch, save and reload, add a drop, export both clean and lit PNGs, and exchange wet watercolor and shimmer with the native reader. [Watercolor measurements](watercolor-bench.md)

The acrylic units compare two known wet thicknesses, controlled brush pickup, the temperature threshold, a water drop on a formed film, overpainting, conservation and resuming midway through formation. A fixed wet watercolor file created with release `40c1b88` must still round-trip. Native game tests paint, age, undo and save through the actual controls. An image test samples opposite raised edges before and after reversing the lamp. The browser game drives acrylic on desktop and touch and exchanges a paused, partially formed native LCW4 file with the browser. The CI artifacts include the measured drawdowns and native ridge images. [Acrylic measurements](acrylic-bench.md) · [Acrylic units](../tests/acrylic_unit.c)

The [physical reference bench](reference-bench.md) gives individual measurement errors, the software-rendered performance baseline and the remaining physical-device checks.
