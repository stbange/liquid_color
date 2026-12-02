# Oil impasto and raised ink

Choose **Media → Oil → Primed canvas**. Pull a blue bristle stroke, load red earth and cross the blue. Select **Inspect surface**, tap the crossing and look along the groove with **Side section**. **Oblique view** and **Rotate lamp** let you see how the highlights follow the same surface. On a phone the controls are in **Tools**. [Open the studio](https://stbange.github.io/liquid_color/)

## Reference paint

Ranquet and colleagues studied synthetic ultramarine blue in cold-pressed linseed oil. The reference here is their ordinary oil-paint control, with 32% solid pigment and 68% oil by volume. The paper gives a pigment density of 2.35 g/cm³. Figure 3 reports yield stress of approximately 10 ± 1 Pa and brushstroke roughness Rz of 59 ± 6 µm. Figure 6 records a 0.4 mm film during exposure to air at 20 °C, 30–50% relative humidity and fixed illumination. The authors describe film formation on the order of 20 days and show how oxygen uptake is followed by a slower mass loss. [Article and methods](https://doi.org/10.1038/s41467-023-36859-5) · [Brushstroke figure](https://www.nature.com/articles/s41467-023-36859-5/figures/3) · [Gravimetry figure](https://www.nature.com/articles/s41467-023-36859-5/figures/6)

The loose ultramarine preset uses the published pigment fraction and yield stress. Its effective retained-oxygen capacity of 0.108 g/g initial oil and a 22-day half-uptake time fit the rise of the blue triangles in Figure 6c. The reference run uses 40% RH and assumes 101.325 kPa. The effective binder density is 0.93 g/mL. Estimated inputs include flow consistency, shear exponent, bristle spacing and drag, weave height, solvent kinetics, light scattering, and the temperature, oxygen-access and pickup response outside the reference condition. The other oil colors are editable example formulations. The hog-bristle preset has a 7 × 17 mm bundle and the filbert a 6 × 14 mm bundle. [Editable pack](../scripts/studio.lua) · [Parameter units](content-packs.md)

## Two films under the same air

A known quantity of paint on each 1 mm² test cell gives a 0.4 mm or 0.8 mm film. The substrate is flat for this comparison. All runs start solvent-free. Retained oxygen is counted as added mass in µg. Binder, pigment and solvent are counted by volume in µL. The thinner film’s mass gains below use the original binder mass as denominator.

| Simulated day | 0.4 mm model gain | 0.4 mm figure readout | 0.8 mm predicted uptake as % of capacity |
| ---: | ---: | ---: | ---: |
| 20 | 1.29% | ~1.3% | 0.017% |
| 21 | 2.90% | ~4.0% | 0.034% |
| 22 | 5.40% | ~6.5% | 0.065% |
| 23 | 7.90% | ~8.9% | 0.127% |
| 27 | 10.73% | ~10.0% | 1.80% |

The ordinate in Figure 6c is normalized mass, initially 100%. The readouts subtract that baseline. In the 698 × 579 reference raster, the origin is approximately (59.5, 524.5), 3 pixels/day and 12.8 pixels per percentage point. Marker-centre readings have roughly 0.3 percentage point graphical uncertainty. The regression checks days 21, 23 and 27 against their graphical readings with a 1.6 percentage point tolerance. These checks use the same formulation and published series as the fit. SHA-256 for the figure raster is `9b6703906db74e014ba6efb2c0704911b249a229f2e75d9beba18e067dd86634`. [Figure 6 raster](https://cdn.ncbi.nlm.nih.gov/pmc/blobs/2113/10050151/af7d618654e7/41467_2023_36859_Fig6_HTML.jpg)

At day 22, a standard contact that removes half of a fresh film picks up 12.50% of the thinner deposit and 49.93% of the thicker one. The pickup rule follows the square of the remaining mobile fraction. A formed layer retains its ridge when a fresh color is added above it. In another trial, both films start with 25% added solvent and a 100 Pa yield stress to keep the deposited patch in place. After one hour they retain 38.13% and 52.62% of their original solvent, respectively. Lower ambient pressure accelerates volatile loss and reduces the modeled oxygen supply. These thickness, pickup, solvent and pressure responses are predictions. The model omits later oxidative byproduct loss, pigment-specific reaction networks and wrinkling. External geometry uses constituent volumes.

## Bristle tracks, leveling and light

A test brush carries 10% of its preset load. It travels 20 mm in 0.6 s at half pressure. After 60 s the central 1.5 mm transect at x = 12 mm gives the following results on a smooth ground. The measured Rz guided the simulated brush-load choice. Rz in the paper comes from instrument profiles of dried, automatically applied strokes. A single wet transect is a roughness proxy with a different measurement protocol.

| Physical grid spacing | Minimum height | Maximum height | Peak-to-valley |
| ---: | ---: | ---: | ---: |
| 0.250 mm | 0.0527 mm | 0.1067 mm | 54.0 µm |
| 0.125 mm | 0.0564 mm | 0.1158 mm | 59.5 µm |

For a resting ridge, basal stress from the free-surface gradient and board slope must exceed the paint’s yield stress before it levels. Once moving, flux follows the shear-thinning law and is limited by the material available and the local height difference. An isolated 0.4 mm deposit of the reference paint stays in place on the level grid. In a separate low-yield trial (0.05 Pa, 22° support tilt), the centre of a 2.00 mm deposit reaches 0.347 mm after 60 s. These trials check limiting behavior. A physical time series for a matched wet crossing and slump is still needed. [Simulation and acceptance tolerances](../tests/oil_unit.c)

The rendering test puts a 0.3048 mm red-earth ridge on the primed canvas. At 16° lamp elevation, the left and right edge red-channel values on the Linux software renderer were 154 and 219. Reversing the lamp produced 218 and 151. CI checks the direction and minimum size of the change, then verifies that material amounts stayed fixed. Both PNGs accompany each native test artifact. [Native rendering fixture](../tests/app_test.c)

## Ink held above paper

The hard-sized paper exposes advancing and receding contact angles in Advanced. A stationary nib delivers finite ink into a spherical cap. A pinned footprint allows changes in height. Beyond the selected angle limits the edge moves. Pore uptake carries dye and liquid into the sheet, while evaporation removes water from the exposed surface. Overlapping beads merge conservatively. On an incline, gravity can overcome contact-line retention. The model uses an instantaneous merger and an estimated sliding mobility. The advancing and receding angles of 75° and 25° are illustrative for this paper. [Ink study and physical references](ink-drop-study.md)

At 1 µL and a 1 mm contact radius the analytical cap is 0.574 mm high. Integrating the reconstructed radial height agrees with that volume within 0.000001 µL. A separate three-second nib test delivered 0.216 µL and left 0.212 µL in a 0.405 mm-high, 1.056 mm-wide bead. The test closes the water and dye balances across free liquid, paper, air, waste and pen. The inspector reports the current bead dimensions and scales horizontal and vertical millimetres equally. Its independent camera and lamp controls hold the clock fixed.

## Reproducing the studies

Run `ctest --preset native -R oil-and-surface-unit -V`. The output `build/native/oil-reference.csv` contains cure fractions and pickup by day, retained solvent at one hour, refined bristle profiles, the resting ridge and the applied and retained ink. Reloading a partially aged sheet and continuing to the same tick reproduces the uninterrupted film byte for byte in the native reference case. Desktop and touch browser tests open a native LCW5 file containing oil and a bead, paint on its other half, then return it to the independent native reader. Original LCW4 acrylic sheets remain readable. [Native units](../tests/oil_unit.c) · [Browser painting sessions](../tests/browser_game.py) · [CI artifacts](https://github.com/stbange/liquid_color/actions/workflows/studio.yml)

The native Linux software renderer measured oil p95 at 52.9 ms for the 10% scene and 51.6 ms for the whole sheet at 2048 px. At 1024 px the corresponding values were 16.0 and 13.6 ms. The full benchmark process peaked at 322.4 MiB. The stable full-sheet ridge has little leveling work, so it need not be the slower case. The 2048 px software result exceeds the proposed laptop budget of 16.7 ms.

The oil frame-time test uses 10% active paint and a whole-sheet stress scene at 2048 px and 1024 px output. The release workflow records native p50/p95/p99 and peak resident memory, plus browser animation-frame intervals and allocated Wasm heap. The desktop and phone-size runs use 768 × 512 and 512 × 341 simulation grids. Physical integrated-GPU laptop, phone, iOS Safari and pen latency measurements remain open. [Run the browser benchmark](https://stbange.github.io/liquid_color/?benchmark=oil)
