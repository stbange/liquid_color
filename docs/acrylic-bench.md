# Acrylic on gessoed board

Select **Acrylic**, then **Gesso board**. Load a filbert with oxide red, lay down a stroke, change to blue and cross one end immediately. Advance the clock by ten minutes and cross the other end. The brush picks up more red on the first pass. Turn the lamp in **Advanced settings → Room & light** to inspect the two edges. **File → Export sheet** keeps the polymer, pigment, brush and partially formed film available for the next session.

## A published drawdown

Golden measured its Heavy Body acrylic on gessoed cards at 21 °C and 30% RH. The wet film was 6 mil (0.1524 mm). We fit two effective coefficients, vapour transfer and film-formation time, to three published handling observations. The simulation uses 101.325 kPa and an authored rigid gesso ground. The manufacturer did not report pressure or the card's pore capacity. A second drawdown at twice the thickness uses the same coefficients. [Golden comparison table, Heavy Body row](https://goldenartistcolors.com/resources/open-acrylic-colors)

| End of stage | Published, 6 mil | Simulated, 6 mil | Simulated, 12 mil |
| --- | ---: | ---: | ---: |
| Wet | <5 min | 4 min 25 s | 4 min 44 s |
| Workable | about 10 min | 9 min 21 s | 12 min 34 s |
| Touch dry | about 30 min | 29 min 50 s | 30 min 11 s |

The reference uses handling and touch. The test substitutes repeatable criteria. The wet and workable stages end when modeled mobility first falls below 90% and 20% of its initial value. Touch dry requires at least 90% surface film formation and less than 0.001 µL of surface water per mm². The 12 mil results are predictions. The source also gives a multi-day lock-down observation. Long-term adhesion, durability and wet-scrub resistance still need their own tests. [Reference fixture](../tests/acrylic_unit.c) · [Film-formation mechanism](https://goldenartistcolors.com/resources/drying-technical-notes)

## What a second pass takes away

Both deposits cover 1 mm². Each pickup observation starts from a copy of the sheet at the stated age. A damp brush with ample spare capacity makes one controlled 50% pickup pass. The table gives the fraction of the oxide-red pigment present immediately before contact that ends up in the brush. These are model outputs for this contact protocol.

| Age | Pigment picked up, 6 mil | Pigment picked up, 12 mil |
| --- | ---: | ---: |
| Fresh | 50.0% | 50.0% |
| 5 min | 40.1% | 43.9% |
| 10 min | 8.20% | 17.27% |
| 30 min | 0.015% | 0.181% |

At 30 minutes the thin deposit retains 0.00818 µL of water and stands 0.0844 mm high. The thicker one retains 0.05375 µL and stands 0.2061 mm high. Their surfaces have reached about 90% formation, while their interiors are at 81% and 35%. After two hours a water drop and the same pickup pass lift less than 0.1% of the thin film's pigment. A new coat sits above the formed red layer. These values provide reproducible reworking tests. The thick-film values and pickup fractions still need a matched physical experiment.

The engine accounts for water in the brush, films and ground, as well as evaporation, drainage and rinse waste. It tracks polymer and each pigment through application, pickup and rinsing. The unit test tolerances are 10⁻⁶ for water and 10⁻⁸ for solids, relative to the larger of one native unit and the amount introduced. A sheet reopened at five minutes reproduces the ten-minute reference byte-for-byte. At 8 °C the preset loses water while film formation pauses. It resumes after warming. [Implementation](../engine/acrylic.c)

## Materials and light

- **Paint.** Golden describes an aqueous acrylic copolymer dispersion and reports an apparent viscosity of 12–30 Pa·s at 100 rpm. The studio uses 20 Pa·s. The 10 °C formation threshold uses the manufacturer's minimum application temperature as an estimate. Solids volume fraction 0.50, binder fraction 0.76 within the solids, representative dry pigment density 3.0 g/mL, the three RGB absorption/scattering pairs per paint and the dry gloss of 0.34 are estimates. Gloss is a rendering parameter, with no assigned glossmeter units. The fitted vapour factor is 0.32 and the formation time constant is 11 min. [Golden Heavy Body technical information](https://goldenartistcolors.com/products/golden-artist-acrylics/heavy-body) · [Loose formulations](../scripts/studio.lua)
- **Ground and brush.** The white ground is based on sandable acrylic gesso for rigid supports. Its repeating grain, porosity, absorbency and reflectance are authored. The filbert is 6 mm wide with 14 mm of exposed hair, using published dimensions for the Pro Arte Series 205 size 4. The flat is 6 × 9.5 mm. Brush stiffness, splay, transfer and capacity are estimates. [Gesso](https://goldenartistcolors.com/resources/sandable-hard-gesso) · [Filbert dimensions](https://www.jacksonsart.com/pro-arte-brush-filbert-series-205-size-4) · [Flat brush reference](watercolor-bench.md)
- **Relief.** The renderer derives edge normals from deposited volume per area. At a 16° lamp elevation, the left and right edges of the same 0.3048 mm drawdown read 155 and 227 in the 8-bit red channel on the Linux software renderer. Reversing azimuth exchanges the readings. The polymer ledger and clock are identical in both frames. The test checks the reversal across native platforms and saves both lit PNGs. The current studio looks down on the sheet. [Render test](../tests/app_test.c) · [Proposed inspection from the side](ink-drop-study.md)

## Timing and reproduction

On the Linux software renderer, the release benchmark produced these p95 frame times. It measured 10% and whole-sheet scenes separately. The acrylic scenes use the engine's active grid and the real studio draw path.

| Output long edge | Simulation cells | 10% active | Whole sheet |
| --- | ---: | ---: | ---: |
| 2048 px | 768 × 512 | 46.3 ms | 216.8 ms |
| 1024 px | 512 × 341 | 15.0 ms | 136.0 ms |

The full benchmark process peaked at 321.5 MiB. The 2048 px result exceeds the 16.7 ms desktop frame budget. The 1024 px software run is a smaller desktop viewport. Physical phone and integrated-GPU laptop timing, input latency and mobile memory are still open. To repeat the measurements, run `ctest --preset native -R acrylic-unit -V` and `build/native/bundle/lc_app_test --benchmark`. The unit produces `build/native/acrylic-reference.csv`. Its sample rows give the initial thickness, seconds, remaining film water in µL, surface and core formation fractions, pigment pickup fraction, height in mm, display gloss, linear red over white and ground water in µL. Endpoint rows give thickness and the three crossing times in seconds. [CI reports](https://github.com/stbange/liquid_color/actions/workflows/studio.yml)
