# Fountain-pen reference bench

The first studio models aqueous ink on one 148 mm-wide physical sheet. A 30 Hz clock advances the cartridge, feed, surface and pore water, mobile colorant and bound deposits. Capillary uptake, anisotropic lateral transport, gravity, backing drainage and evaporation transfer material through a water and color ledger. Local carrier fluidity and water activity move with the water. Each mobile colorant carries its binding rate. Changing the pen leaves earlier deposits drying with their own formulation. Numerical substeps keep lateral fluxes stable during refinement. A thinner film connects less of the cell boundary. The [watercolor bench](watercolor-bench.md) covers brush loads, washes, glazes and shimmer. The [full implementation plan](implementation-plan.md) records the acrylic and oil milestones.

## Measured comparisons

Build the native configuration and run `ctest --test-dir build/native -R physical-reference -V`. The program uses the same C kernels and loose studio presets as the application. It writes the individual readings to `build/native/reference-results.csv`. The held-out quantities below were excluded from the coefficient-fitting cases. These development comparisons share sources and paper families with the fitted cases. Independent specimens would give a stronger out-of-sample test.

| Source and observable | Role | Published | Studio | Relative error |
| --- | --- | ---: | ---: | ---: |
| Kim, rice paper, 2 s blot radius | Fit | 1.30 mm | 1.206 mm | −7.2% |
| Kim, rice paper, 5 mm/s line half-width | Held out | 0.70 mm | 0.800 mm | +14.3% |
| Oxford notebook, wet fine nib, volume per metre | Fit | 8.51 µL/m | 8.41 µL/m | −1.2% |
| Same notebook and feed, wet 1.1 mm italic | Held out | 18.18 µL/m | 19.91 µL/m | +9.5% |
| Second, drier 1.1 mm italic | Feed sensitivity | 8.16 µL/m | 8.11 µL/m | −0.6% |
| Rhodia No. 16, medium, first smudge-free touch | Fit for smooth paper | 20 s | 21.07 s | +5.3% |
| Life Airmail, medium, first smudge-free touch | Fit for absorbent paper | 11 s | 11.67 s | +6.1% |
| Rhodia No. 16, fine, first smudge-free touch | Held out | 15 s | 16.87 s | +12.4% |
| Life Airmail, fine, first smudge-free touch | Held out | 8 s | 10.03 s | +25.4% |
| Platinum Carbon Black ink series, medium | Pigment fit | 32 s | 32.27 s | +0.8% |
| Platinum Carbon Black ink series, fine | Pigment held out | 26 s | 26.43 s | +1.7% |
| Diamine Amber ink series, medium | Gold-dye fit | 16 s | 15.87 s | −0.8% |
| Diamine Amber ink series, fine | Gold-dye held out | 13 s | 14.27 s | +9.7% |

Kim and colleagues report the ink opening, viscosity and surface tension. Their cross-section relation uses twice the width variable. The fixture therefore measures half the colored cross-section in the middle of a 10 mm line, 1 s after the contact passed it. The simulated front uses 0.008 µg/mm² colorant. The printed image does not specify a detection threshold or exact imaging delay. The rice surrogate uses a 0.10 mm opening, 3.8 mPa·s, 63 mN/m, isotropic wicking of 0.085 mm²/s and effective binding of 0.10/s. At 0.05 mm cells the radius and half-width are 1.206 and 0.800 mm. At 0.0333 mm cells they are 1.203 and 0.767 mm. One transverse cell is the resolution of the width reading. The publication gives approximate dimensions with no replicate error bars. [Kim et al., Figure 1 and equations 2–3](https://softmath.seas.harvard.edu/wp-content/uploads/2019/10/2011-23.pdf)

The Oxford volume measurements use one LAMY Safari feed, LAMY Green and a 90 g/m² Oxford notebook. Glittertinden dispensed 0.4 mL on a 0.1 mL syringe scale and measured 47, 22 and 49 m. Half a scale division corresponds to 12.5% of the fill before accounting for residual ink. Each nib has one reported length. The fixture assumes 20 mm/s because the source omits speed. It measures the drop in tool volume per metre of writing. The two wet-nib runs share the ink and feed model. The sensitivity run restricts conductance to 0.16 µL/s. Fritz's study independently motivates varying surface tension and viscosity across inks. The quantitative volume values in this table come from the Oxford experiment. [Glittertinden, protocol and results](https://nibbinibnibb.com/2017/10/27/ink-consumption-of-a-fine-nib-versus-an-italic-1-1mm-nib-lamy-safari-z50/) · [Fritz, Materials & Design](https://doi.org/10.1016/j.matdes.2022.110739)

The smudge fixture draws 10 mm at 20 mm/s and measures from pen lift until mobile colorant falls below 0.002 µg across the line. This threshold represents the visibility of transferred color. The experiment reports integer seconds and omits ambient conditions, replicate variance and the transfer mass at first smudge-free contact. Simulated tests use 20 °C, 50% RH and 101.325 kPa. The median absolute relative error on the two held-out fine-nib times is 18.9%. Life Airmail takes 2.03 seconds longer than observed. Paper and ink presets remain editable surrogates. The separate ink-series fixtures use the smooth studio sheet because the dataset identifies the ink and nib width without identifying a paper for those rows. The fit uses the medium reading, with fine reserved for comparison. Binding and effective solvent activity constrain carbon drying. Amber uses a fitted binding rate. Spectral measurements for these optical presets remain outstanding. Original source data by Micah Boswell under CC BY 4.0. [Published dataset and terms](https://penpaperandink.app/datasets) · [Snapshot identifiers and measurement definitions](calibration.md)

## Room and optics

Air diffusivity scales with absolute temperature and inverse absolute pressure. The water vapour deficit follows saturation pressure, temperature, local ink water activity and relative humidity across a fixed effective boundary layer of 1.2 mm. The independent unit fixture uses a tabulated 2.34 kPa vapour pressure and the ideal gas law at 20 °C. Its allowable flux difference is 0.6%. Additional fixtures check the 2:1 deficit at 40% and 70% RH, temperature response and pressure response. Geometry tests vary stub orientation and flex load. A 1,000-tick transport test reconciles all three colorant identities and both water reservoirs, including losses to air, backing and discarded ink. [NIST data and aqueous transport references](calibration.md)

Rendering uses three effective absorption bands, weak carbon backscatter, ordered transparent glazes, a wet sheen and a directional lamp over a movable raised cap. Clean PNGs use reference illumination. Studio PNGs include the support, lamp and shadow. The coefficients, sheen and simulated grain are estimates. Colorimetric validation against measured ink spectra remains open. Antique gold uses a warm dye. The separate Gold shimmer formulation adds reflective particles. [Dry-strip lamp test](watercolor-bench.md#directional-shimmer)

## Performance protocol

The reference laptop is a ThinkPad T14 Gen 2 with Core i5-1135G7, Iris Xe and 16 GB. The reference Android phone is a Pixel 6a with 6 GB. An iPhone SE (third generation) is the companion Safari target. These proposed models make the agreed hardware classes reproducible. A 2048-pixel canvas uses a 768 × 512 transport grid, and the 1024-pixel canvas uses 512 × 341. The desktop and touch controls fit the available viewport. Export keeps the canvas's configured pixel width.

Run the release test executable with `--benchmark` from its bundle. Each case warms up for five frames and samples 100 frames. The script advances half a physics tick per rendered frame, moves a nib over 10% or 100% wet sheet area, and measures until swap returns. The expected simulated progress over 105 frames is 52 or 53 ticks. Targets for the 10% scene are p95 ≤16.7 ms on the reference laptop and ≤33.3 ms on the phone.

| Linux software-rendered viewport | Wet area | p50 | p95 | p99 |
| --- | ---: | ---: | ---: | ---: |
| 2048 × 1365 | 10% | 28.7 ms | 34.7 ms | 38.5 ms |
| 2048 × 1365 | 100% | 35.7 ms | 80.4 ms | 97.7 ms |
| 1024 × 682 | 10% | 8.7 ms | 12.7 ms | 16.0 ms |
| 1024 × 682 | 100% | 26.9 ms | 57.3 ms | 89.8 ms |

This Linux/Xvfb Mesa run peaked at 143.0 MiB resident across all four cases. It supplies a reproducible software-rendered baseline. The laptop-sized baseline exceeds its proposed frame budget. On the named devices, repeat the run against the physical display, record peak app memory, then measure input-to-visible latency from first contact to changed pixels using high-speed video. Touch emulation exercises the gesture logic. Measurements on the named integrated GPU, Android Chrome, iOS Safari and a physical pressure/tilt pen remain outstanding.


On a browser, add `?benchmark` to the studio URL. It opens a temporary sheet, runs both wet-area cases through the real renderer and prints a copyable JSON report containing viewport, canvas width, p50/p95/p99 animation-frame intervals, simulated ticks, browser version and allocated Wasm heap. Browser timing includes the animation-frame scheduler. The native table measures time spent in the frame and swap in an uncapped loop. The operating system's resident memory and the Wasm heap measure different allocations. [Run the browser benchmark](https://stbange.github.io/liquid_color/?benchmark)
