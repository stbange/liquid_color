## ADDED Requirements

### Requirement: Contact depends on the ordered media and their states

The studio SHALL preserve material identity on a single sheet and apply the documented interaction for each supported underlayer, overlayer and material state. The pairing's calibration status SHALL be discoverable.

#### Scenario: An ink line crosses a wet wash

- **GIVEN** reference amounts of dye and watercolor pigment and a known wetness at the point of contact
- **WHEN** a calibrated nib crosses the still-mobile wash
- **THEN** the boundary spread and movement of each colorant follow the applicable fixture and the total amounts reconcile.

#### Scenario: A damp brush crosses a dried soluble line

- **WHEN** the reference watercolor stroke passes over the selected dried line on the specified paper
- **THEN** the retained line, dye in the brush and dye in the wash agree with the documented pickup and spreading bounds.

#### Scenario: An oil stroke is applied over a formed acrylic ground

- **GIVEN** the ground's preparation, film state, topography and the selected oil formulation
- **WHEN** the artist applies the reference overstroke
- **THEN** coverage, wetting, brush pickup, exposed relief and retained underlayer satisfy the recorded criteria for that pair.

### Requirement: Mixed studies persist across devices and releases

The studio SHALL preserve physical state, deposit order, resolved presets and scene settings for supported projects across native and web targets. Readers SHALL continue to open documented earlier project versions.

#### Scenario: An artist takes a wet ink-and-wash study to another device

- **WHEN** the artist exports the project, imports it on another supported target, repeats the next timed stroke and undoes and redoes it
- **THEN** the resulting dye and pigment quantities, brush load, physical time and optical order agree with the reference continuation within declared tolerances.

#### Scenario: An oil-over-acrylic project is exported in two views

- **WHEN** the saved project is reopened with compatible packs and the artist exports an artwork PNG and a lit studio image
- **THEN** both preserve the paint ordering, and the studio export reproduces the chosen lamp, relief and occluder's shadow.
