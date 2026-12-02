# Watercolor and shimmer reference bench

Choose **Watercolor** in the studio kit, select **Cold press**, and use the mop with **Clean water** on half the sheet. Switch to a round brush and draw Ultramarine across the wet boundary. **Water drop** adds one measured drop at the next contact. **Damp lift** draws wet color back into the brush. Let a wash dry before brushing Hansa yellow over it to make a glaze. Each tool and material has editable values in Advanced. [Open the studio](https://stbange.github.io/liquid_color/) · [Lua pack format and physical units](content-packs.md)

The interactive sheet is 148 mm wide and about 98.7 mm high. The simulation runs at 30 Hz. Tests use smaller sheets to resolve marks and compare identical conditions. Build the native release, then run `ctest --test-dir build/native -R watercolor -V`. The output in `build/native/watercolor-reference.json` contains the measured marks, wash, lift, granulation, flake mass and color comparisons. The workflow retains this report from each native target. [Unit and scene fixtures](../tests/wash_unit.c) · [Independent optical calculation](../tests/check_watercolor.py) · [Build reports](https://github.com/stbange/liquid_color/actions/workflows/studio.yml)

## Brushes and cotton sheets

Published brush dimensions determine the unloaded diameter or flat width and the exposed bristle length. The studio treats each tuft as one elastic bundle. Normalized pressure maps to an estimated maximum load of 1 N. This bends the bundle and changes its contact ellipse. Tilt and brush angle orient that footprint. Capacity, effective stiffness, splay and release rate are estimates. The catalog listings give nominal dimensions without a tolerance or a measured water load.

| Brush and dimensional source | Width × length | Estimated capacity | Modeled contact at 65% pressure | Water used on a 25 mm line |
| --- | ---: | ---: | ---: | ---: |
| [Jackson's Studio round, size 6](https://www.jacksonsart.com/jackson-s-studio-synthetic-watercolour-brush-round-size-6) | 4 × 18 mm | 36 µL | 4.56 × 3.12 mm | 65.2% |
| [Jackson's Icon flat, ¼ inch](https://www.jacksonsart.com/en-us/jackson-s-icon-synthetic-mix-watercolour-brush-flat-1-4in) | 6 × 9.5 mm | 28 µL | 5.52 × 1.29 mm | 63.3% |
| [Da Vinci Casaneo mop, size 0](https://www.jacksonsart.com/da-vinci-casaneo-synthetic-watercolour-brush-series-498-wash-size-0) | 5.4 × 19 mm | 72 µL | 7.40 × 5.37 mm | 48.0% |
| [Jackson's Studio rigger, size 0](https://www.jacksonsart.com/jackson-s-studio-synthetic-watercolour-brush-rigger-size-0) | 2.1 × 17 mm | 9 µL | 2.04 × 0.66 mm | 76.8% |

Each brush starts full. The line travels at 20 mm/s across the same sheet. The model conserves water and pigment during delivery, pickup, rinse and refill. The extra-fine and broad round nibs use estimated nominal tips of 0.22 and 0.77 mm. At the same pressure and speed, the broad tip delivers more than twice the volume of the extra-fine tip in the contact test. [Pen reference measurements](reference-bench.md)

Arches documents 100% cotton watercolor paper in hot- and cold-press finishes, including a 300 g/m² stock. The studio uses the two finishes as material categories. Each has an original 8 × 8 relief tile repeating every 9 mm. The shader and deposition solver sample the same pattern. The loose preset specifies tooth, uptake, fibre anisotropy, wicking and pore capacity. Magnitudes are estimates pending measured surface profiles and absorption curves from identified sheets. [Arches Aquarelle paper specifications](https://arches-papers.com/arches-range-of-papers/watercolor-and-wet-techniques/arches-aquarelle/)

## Spreading, backrun and lifting

Five clean-water mop lines wet the left side of a 40 × 25 mm cold-press sheet with 0.25 mm cells. After 0.8 s a round brush deposits Ultramarine across the moisture boundary. The pigment travels with the surface film and disperses between wet neighbors. Paper relief and the granulating fraction influence local settling. Incoming water and brush contact can remobilize a deposit's remaining liftable fraction.

| Observable | Protocol | Measurement |
| --- | --- | ---: |
| Lateral spread | Pigment-mass-weighted RMS distance from the stroke centerline after 2.5 s | 1.376 mm on prewetted paper, 0.995 mm on dry paper |
| Backrun | Add 8 µL at the stroke center. Compare after 2.5 s to an identical saved sheet advanced without the drop | 0.673 µg less inside 1 mm and 6.132 µg more in the 3–10 mm ring |
| Lift | Pass a damp brush 13 mm across the wash. Measure the recovered pigment and then rinse | 45.527 µg recovered in the brush and transferred to waste |
| Granulation | In identical films, subtract mean bound fraction on ridges from mean bound fraction in valleys after 0.5 s | 0.11265 cold press, 0.01352 hot press |

The drop comparison integrates two differently sized regions. Pigment also crosses the intermediate ring. The full-sheet ledger includes the brush, free film, deposits and rinse waste. The tests allow a residual of 0.015% of each supplied amount, with an absolute tolerance of 0.00015 µL or µg on loads smaller than one unit. The spread, backrun and lift numbers document reproducible model behavior. Published specimen-matched measurements for those scenes remain outstanding.

## Pigment optics and dry glazes

The film carries the mass-weighted absorption and scattering coefficients of each load. Pigments present in a wet layer contribute to a mixture. When the surface film dries, a later pass creates a new glaze above the previous one. The physical replay paints Hansa yellow onto both a wet ultramarine stroke and a version dried and reopened from a saved sheet. The 24 mm test sheet dried in 214.47 simulated seconds at 20 °C and 50% RH. The unit test inspects the deposited pigments and verifies that the dry pass adds a second layer. Trace flux at the edge of a drying film finishes the current coat. A new continuous film can begin a separate glaze. A separate optical fixture exercises repeated blue–yellow–blue layers.

The reference triples below come from the synthetic pigments in Figure 5 of Curtis et al. Each coefficient is per reference coat. The mass conversion of 2 µg/mm² per coat is an estimate. The finite-layer Kubelka–Munk solver carries front and back reflectance and transmission, then composes the stack over the backing. The reference bench evaluates a separate two-flux transfer matrix on black and white backings for three individual pigments, a wet mixture and three dry stacks. Across 14 cases and 42 channel readings, maximum absolute reflectance error was 1.18 × 10⁻⁸ against a tolerance of 2 × 10⁻⁶. [Curtis et al., *Computer-Generated Watercolor*, Figure 5](https://grail.cs.washington.edu/projects/watercolor/paper_small.pdf)

| Preset | Absorption, R G B | Scattering, R G B | ΔE₀₀ against published commercial sample |
| --- | --- | --- | ---: |
| Quinacridone rose | 0.22, 1.47, 0.57 | 0.05, 0.003, 0.03 | 10.91 |
| French ultramarine | 0.86, 0.86, 0.06 | 0.005, 0.005, 0.09 | 14.57 |
| Hansa yellow | 0.06, 0.21, 1.78 | 0.50, 0.88, 0.009 | 4.69 |

DANIEL SMITH's published CIELAB values for Quinacridone Rose, French Ultramarine and Hansa Yellow Light were held out of coefficient selection. The comparison uses a one-coat prediction on white under D65. The publication omits the coat mass and measurement geometry needed to reproduce a matched sample. Median ΔE₀₀ was 10.91 against the project's proposed target of 3 for calibrated pigments. These editable presets carry three broad optical bands and estimated coat mass. A brand-matched calibration would require measured spectra, thickness and backing. [Manufacturer's watercolor coordinates](https://danielsmith.com/daniel-smith-watercolors-cie-lab-coordinates/) · [Project calibration criteria](calibration.md#calibration-protocol)

## Directional shimmer

**Antique gold** is a dye. **Gold shimmer** carries the same dye plus a finite flake suspension. The editable defaults are 5.5 g/L flake load, 23 µm diameter, a settling rate of 0.055/s at 20 µm, 24° mean tilt and 10° angular spread. Size influences settling and feed retention. Each sheet seed fixes the deposited orientation field. The values are estimates for fountain-pen ink. Jacques Herbin documents a commercial gold-glitter ink. NIST's angular coating measurements support the role of flake orientation. [Jacques Herbin ink description](https://www.jacquesherbin.com/en/produit/1670-gold-glitter-ink-chivor-emerald/) · [NIST flake-orientation study](https://www.nist.gov/publications/optical-reflectance-metallic-coatings-effect-aluminum-flake-orientation)

At 4 s the reference stroke held 0.172 µg of settled flakes and 0.488 µg of mobile flakes on the sheet. A separate native rendering replay dries paired dye and shimmer strips, points the lamp at a predicted flake orientation, reverses its direction and reads the pixels. The sampled red channel changed from 158 to 91 over shimmer and from 104 to 107 over dye on Mesa. The clock, deposited flake mass and location were held fixed. The same seed and sheet reproduce the flake map after reopening. [Rendering replay](../tests/app_test.c)

## Frame time and device checks

The release benchmark applies a moving mop on the same wet rectangles as the ink benchmark, with ultramarine added to the film. The following run used Linux, Xvfb and software-rendered OpenGL. Each case warms up for five frames and measures 100 frames advancing at 1/60 s of simulated time per frame. The 30 Hz physics clock advanced 52 or 53 ticks in every case. The combined native ink and watercolor run peaked at 313 MiB resident.

| Wet area | Canvas long edge | Transport grid | p50 | p95 | p99 |
| --- | ---: | --- | ---: | ---: | ---: |
| 10% | 2048 px | 768 × 512 | 28.1 ms | 78.1 ms | 93.2 ms |
| Whole sheet | 2048 px | 768 × 512 | 33.8 ms | 472.4 ms | 515.2 ms |
| 10% | 1024 px | 512 × 341 | 13.6 ms | 18.9 ms | 31.4 ms |
| Whole sheet | 1024 px | 512 × 341 | 15.0 ms | 98.7 ms | 104.6 ms |

The 10%-wet desktop run exceeds the 16.7 ms laptop budget. The corresponding 1024 px run is below 33.3 ms on this host. Timing alternates between render-only frames and frames with a full simulation step. Hardware measurements on the reference laptop, Android phone, iPhone and pressure/tilt pen remain open, including end-to-end input latency. The browser benchmark runs on a temporary sheet and reports animation-frame percentiles and allocated Wasm memory. [Run the watercolor browser benchmark](https://stbange.github.io/liquid_color/?benchmark=watercolor) · [Reference devices and protocol](reference-bench.md#performance-protocol)
