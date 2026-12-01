## ADDED Requirements

### Requirement: A brush carries a finite and editable load

The studio SHALL support round, flat, mop and rigger brush presets with finite water and pigment. Contact SHALL support application and pickup, and a rinse SHALL account for removed material.

#### Scenario: An artist loads, lifts and rinses

- **GIVEN** a known brush load and a wash of a liftable pigment
- **WHEN** the artist paints, lifts part of the wash with a clean damp brush and then rinses the brush
- **THEN** the brush, paper, mobile film and rinse totals account for the original and supplied pigment within the conservation tolerance
- **AND** the lifted paper region loses the pigment recorded as pickup or redistribution.

#### Scenario: A mop and a rigger use different contact shapes and capacity

- **WHEN** the two presets make the same recorded motion after loading to their respective capacities
- **THEN** their footprints and depletion curves agree with the documented reference ranges for each preset.

### Requirement: Wetness and paper affect a watercolor wash

The studio SHALL allow wet-on-wet and wet-on-dry strokes, backruns, granulation and rewetting with material-specific staining and lifting.

#### Scenario: One stroke crosses a moisture boundary

- **GIVEN** a reference cotton sheet with one half prewetted and the other dry
- **WHEN** a loaded brush crosses both halves and a clean-water drop lands in the still-mobile wash at the recorded time
- **THEN** the lateral spread and pigment redistribution are recorded against the wet/dry and backrun fixtures at their specified ticks.

#### Scenario: Paper tooth retains a granulating pigment

- **WHEN** the same granulating wash dries on the two reference cotton papers
- **THEN** the deposited distribution follows the respective calibrated paper relief and accounts for the supplied pigment.

### Requirement: Wet mixtures and ordered glazes can be restored

The studio SHALL preserve the identities of pigments in wet mixtures, the order of deposited glazes and the remaining brush load across undo, save and reload.

#### Scenario: An artist glazes over a dry wash

- **WHEN** two reference pigments are mixed wet in one swatch and applied as two successive dry glazes in another
- **THEN** each swatch reproduces its own reference reflectance within the stated optical tolerance
- **AND** after saving and reopening, both reproduce their stored state and appearance under the same illuminant.
