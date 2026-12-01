## ADDED Requirements

### Requirement: Acrylic has formulation-specific open time and film formation

The studio SHALL allow application of waterborne acrylic on a defined ground and SHALL model the evolving water, retained solids, thickness and film formation.

#### Scenario: Thin and thick drawdowns age on the same board

- **GIVEN** two specified thicknesses of one formulation on gessoed board under the reference room conditions
- **WHEN** time advances through the recorded observation points
- **THEN** retained water, reworkability and film endpoints agree with the documented reference intervals for each drawdown
- **AND** pigment and polymer amounts reconcile with what was applied or collected.

### Requirement: Acrylic brush pickup follows the state of the underlying film

The studio SHALL support fresh blending, time-dependent pickup and painting over a formed acrylic film with the chosen brush and material parameters.

#### Scenario: A second stroke crosses fresh and set paint

- **WHEN** a calibrated filbert applies the same overstroke across a fresh deposit and a formed deposit of the reference acrylic
- **THEN** each section transfers the measured or explicitly estimated fraction for its state, with the recorded decrease in pickup over the formed deposit.

#### Scenario: Water is applied after film formation

- **WHEN** a damp brush crosses a formed film under the preset's documented test conditions
- **THEN** the amount lifted and the retained film thickness stay in the declared rewetting range.

### Requirement: Acrylic remains editable and resumable

The studio SHALL expose the supported formulation parameters in Advanced and preserve the state needed to continue film formation across undo, save, reload and intentional time advance.

#### Scenario: A custom wet acrylic is saved halfway through the study

- **WHEN** the artist saves a tuned formulation mid-formation, reopens it and repeats the remaining timed strokes
- **THEN** its parameters, pickup measurements and final film agree with an uninterrupted reference run to the stated tolerance.
