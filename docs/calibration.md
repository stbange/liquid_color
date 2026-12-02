# Published measurements for Liquid Color

The first release can be calibrated from published observations. Each reference below has a specific observable and a defined role in the test suite. An artist can freely tune a preset. Its saved metadata should distinguish literature values, fitted coefficients, estimates and user edits.

## Fountain pens and writing paper

| Reference | What we can use | How to compare it |
| --- | --- | --- |
| Kim et al., *Hydrodynamics of Writing with Ink* | The real-pen example on rice paper reports a 0.1 mm nib opening, 63 mN/m surface tension and about 3.8 mPa·s viscosity under the tested conditions. At about 5 mm/s the reported line-width measure is 0.7 mm. A stationary contact of about 2 s produces a blot of radius 1.3 mm. | Implement both fixtures. Record the paper's width convention before measuring the rendered profile. The authors' model predicts a blot radius of about 3.0 mm in that example. The observed 1.3 mm is the experimental comparison. Figures 2, 4 and 5 give separate model-substrate tests for wicking and speed scaling. [Author-hosted paper](https://softmath.seas.harvard.edu/wp-content/uploads/2019/10/2011-23.pdf) |
| Ines Fritz, *Identification of fountain pen ink properties which determine the amount put on paper during handwriting* | Measurements of commercial inks link liquid properties with the amount delivered over a written line. | Compare mass per unit length for the same pen and paper. Keep surface tension, viscosity and feed parameters independently tunable. Treat correlations as evidence for the tested combinations. [Study and DOI](https://doi.org/10.1016/j.matdes.2022.110739) |
| Nikolov et al., *How the capillarity and ink-air flow govern the performance of a fountain pen* | An experimental account of the feed, air exchange and cartridge pressure balance. | Check refill and starvation behavior against the documented mechanism. Treat effective feed conductance and nib compliance as estimates until a source supports their magnitude for a specific pen. [Fountain-pen feed study](https://pubmed.ncbi.nlm.nih.gov/32559481/) |
| Micah Boswell, *Pen Paper & Ink* | A downloadable CSV of per-nib smudge-free times and individually timed pen/paper/ink combinations. The retrieved snapshot contains 132 records. | Use named combinations as artist-facing comparison cases. The endpoint is the first smudge-free touch. Surface water and water held in the sheet can still exist at that time. The table does not determine a pressure or humidity coefficient. [Dataset and license](https://penpaperandink.app/datasets) · [CSV](https://penpaperandink.app/dry-time.csv) |
| LAMY nib guide | Documented nib cuts and named widths provide geometry references. | A 1.1 mm calligraphy tip is a physical dimension. The width left on absorbent paper also depends on orientation, feed and spreading. [Manufacturer's nib specifications](https://www.lamy.com/en-gb/equipment-accessories/nibs) |

### A first drying comparison

Selected published smudge-free times in seconds are below. The rows are a reformatted extract from Micah Boswell's *Fountain pen ink dry times by nib width*, retrieved on 1 December 2026. Data are licensed CC BY 4.0. SHA-256 of the full CSV snapshot is `49808f30d8a18f14e539e377387458e0f06263b97dbfc9a97618febbcbafcea6`. Preserve its specimen identifiers and mark missing fields when preparing test fixtures. [Dataset](https://penpaperandink.app/datasets) · [Test definition](https://penpaperandink.app/dry-time) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)

| Standard paper test | Extra-fine | Fine | Medium | Broad |
| --- | ---: | ---: | ---: | ---: |
| Life Airmail Pad | 6 | 8 | 11 | 16 |
| Rhodia No. 16 Dot Pad | 12 | 15 | 20 | 28 |
| Sanzen Tomoe River S | 22 | 28 | 38 | 48 |

For a named combination, record 180 in the same source gives 13 s for a TWSBI Eco with Iroshizuku Kon-peki on the Rhodia No. 16 Dot Pad. Keep paper-series, ink-series and specific-combination observations distinct. Reserve complete records or conditions before fitting. [Timed pairing](https://penpaperandink.app/pairing?id=pairing-180)

### A room-condition check

At 20 °C the saturation vapour pressure of pure water is about 2.34 kPa. For a pure-water surface at that temperature, the initial vapour-pressure deficit is about 1.40 kPa at 40% RH and 0.70 kPa at 70% RH. A fixed-boundary-layer, isothermal diffusion fixture should reproduce that two-to-one flux ratio. In a separate fixture hold temperature and RH fixed and vary absolute pressure using the published water-in-air diffusivity relation. Add dissolved ink, evaporative cooling or changing air motion in separate comparisons so each case has an interpretable result. [NIST water vapour-pressure data](https://webbook.nist.gov/cgi/cbook.cgi?ID=C7732185&Mask=4) · [Water-in-air transport parameters](https://pmc.ncbi.nlm.nih.gov/articles/PMC3600786/)

## Color and subsequent media

- **Gold-colored ink.** A transparent gold-hued dye changes the wavelengths absorbed by the film. A shimmer ink also deposits reflective flakes. Jacques Herbin documents a commercial gold-glitter ink. NIST measured how particle orientation changes directional reflectance in a metallic coating. Use the latter to test the optical mechanism. Label fountain-pen-specific flake sizes, settling and gloss as estimates until suitable ink data are available. [Manufacturer description](https://www.jacquesherbin.com/en/produit/1670-gold-glitter-ink-chivor-emerald/) · [NIST reflectance study](https://www.nist.gov/publications/optical-reflectance-metallic-coatings-effect-aluminum-flake-orientation)
- **Watercolor and pigment optics.** Curtis et al. describe a shallow liquid film, deposition, capillary exchange and optical glazing. RIT publishes artist-paint spectral research and absorption/scattering coefficient resources. Record the binder, thickness, illuminant and redistribution terms when using those measurements. [Watercolor paper](https://grail.cs.washington.edu/projects/watercolor/) · [RIT spectral resources](https://www.rit.edu/science/studio-scientific-imaging-and-archiving-cultural-heritage)
- **Acrylic.** Golden describes water evaporation, particle packing and film coalescence. Use the manufacturer's stated conditions to define open-time and reworking cases. Identify the formulation and film thickness whenever fitting a rate. [Golden technical notes](https://goldenartistcolors.com/resources/drying-technical-notes)
- **Oil.** Published oxygen uptake curves provide evidence for pigment- and oil-dependent curing. The accelerated curves measured at 80 °C can check relative response under those conditions. Room-temperature curing needs room-temperature evidence or a separately validated temperature law. [Oxidation and cross-linking study](https://doi.org/10.1021/acsapm.0c01441)
- **Brush contact.** The authors of *Wetbrush* simulate bristle, paint and canvas contact. Use their work to select useful brush-motion and ridge-profile comparisons. Label simulation-to-simulation comparisons separately from physical measurements of a brush or its paint load. [Wetbrush research](https://wanghmin.github.io/publication/chen-2015-wgb/)
- **Mixed media.** Golden documents different oil-over-acrylic conditions for acrylic gesso, absorbent grounds and acrylic paint films. Record the underlayer preparation, texture, age and overpaint formulation when defining a pairing. Identify immediate wetting and the later adhesion observation as distinct outcomes. [Golden oil-over-acrylic guidelines](https://goldenartistcolors.com/resources/oil-over-acrylic-guidelines)

The oil preset now follows the ambient-temperature ultramarine/linseed control in Ranquet et al. Figure 3 supplies yield stress and roughness. The 0.4 mm gravimetric trace in Figure 6c supplies an induction period and mass gain. The 0.8 mm times, solvent, pickup, other pigments and sized-paper bead angles have separate prediction or estimate labels. [Worked comparisons with conditions and errors](oil-bench.md) · [Primary article](https://doi.org/10.1038/s41467-023-36859-5)

## Calibration protocol

1. Define the independent variables, units, observable, reference interval and permitted reuse for each source. Preserve instrument, paper, liquid, temperature, RH, pressure, sample count and uncertainty when reported. Leave missing metadata unknown.
2. Select the fitting and held-out cases before tuning. For figures, record axis calibration, digitization uncertainty, figure number and any conversion between radius, diameter and stroke width. Retain the source URL and checksum. Distribute third-party curves or images only under their source terms.
3. Check conservation, equilibrium, timestep and grid refinement independently of any visual match. Fit each parameter only to observables that constrain it. Treat several equally good fits as a range and expose the uncertainty in the inspector.
4. Proposed prototype targets are median relative error within 15% for held-out line-width/blot cases and 20% for matched smudge times with adequate protocol metadata. Publish individual errors, sample counts and uncertainty alongside the median. Qualitative and incompletely specified observations remain separately identified. For calibrated dry pigment spectra, propose median CIEDE2000 within 3 under the reference illuminant.
5. Promote a preset to calibrated status only for its documented conditions. Advanced controls retain the physical units and valid domain. Editing a reference preset creates a user variant with its provenance.

The watercolor release records published brush dimensions, coefficient provenance, held-out commercial color differences, and the behavior of water drops and flake deposits under controlled tests. [Watercolor and shimmer results](watercolor-bench.md)

The acrylic release fits one 6 mil Heavy Body drawdown on gesso at 21 °C and 30% RH. It records both a doubled-thickness prediction and the brush pickup protocol so a future matched experiment can test them. The raised-drop proposal collects separate sources for contact-line motion and absorption into paper. [Acrylic measurements](acrylic-bench.md) · [Ink-drop measurement plan](ink-drop-study.md)
