## 1. Brushes and paper

- [x] 1.1 Record brush geometries, physical sheet dimensions, paper tooth and pigment source data with units and uncertainty. Set aside reference cases for validation.
- [x] 1.2 Implement finite brush load, elastic contact, two-way transfer and rinse. Unit-test depletion, zero load, pickup direction and mass accounting including waste.
- [x] 1.3 Add and tune round, flat, mop and rigger Lua presets, cold- and hot-press cotton paper, and the advanced brush/paper controls. Exercise extra-fine and broad round nib variants against the existing pen model.

## 2. Washes and glazes

- [x] 2.1 Implement mobile pigment advection, settling, binding, rewetting and lifting. Run wet-front, wet-to-dry and cross-tile conservation checks.
- [x] 2.2 Render a wet pigment mixture and successive dry glazes using reference absorption and scattering data. Compare reflectance over two backings and at known layer order.
- [x] 2.3 Replay a stroke across a prewetted edge, a timed clean-water drop, a lift and a second glaze. Record spread, edge accumulation, lifted mass and calibrated color where reference data exist.

## 3. Shimmer and delivery

- [x] 3.1 Add editable flake load, size, settling, deposit orientation and angular reflectance to an external ink preset. Test the balance between reservoir, feed, page and waste.
- [x] 3.2 Render matched dry golden-dye and shimmer strips at several lamp angles. Verify stable flake locations, directional response and repeatability after reload.
- [x] 3.3 Version the new document fields and test that prior pen projects load. Exercise a wet save, undo/redo, preset edits and clean/lit exports on desktop and mobile web.
- [x] 3.4 Run unit-coverage, game-test, performance and loose-content release gates for the packaged builds. Record credits for all new content.

## Release evidence

The [watercolor bench](../../../docs/watercolor-bench.md) records the source dimensions, the independent optical and commercial swatch comparisons, and the brush, drying, backrun, lifting and shimmer measurements. The [verification record](../../../docs/verification.md) describes the coverage denominators, native and browser painting replays, and cross-target document tests. The studio pigment and paper presets retain their estimated status where matched specimen measurements are missing.

The software-rendered 2048 px wet-area benchmark exceeds the reference laptop frame budget. Measurements on the named laptop, Android phone, iPhone and physical pen remain open in [reference-device task 4.6](../build-fountain-pen-studio/tasks.md).
