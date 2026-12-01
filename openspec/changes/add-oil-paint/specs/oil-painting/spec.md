## ADDED Requirements

### Requirement: Oil retains and redistributes physical stroke relief

The studio SHALL allow loaded bristles to deposit, displace, mix and pick up oil paint on primed canvas, with height and leveling determined by the selected material.

#### Scenario: An artist pulls a brush through a wet ridge

- **GIVEN** a known oil volume and two distinguishable pigments on the reference canvas
- **WHEN** a calibrated bristle stroke crosses the fresh ridge and the sheet rests for the prescribed interval
- **THEN** the resulting height profile, pigment transfer and recovered brush load meet the declared bounds and the material budget reconciles.

#### Scenario: Raking light crosses a paused stroke

- **WHEN** the artist changes the direction of a low-angle light over a saved ridge with physical time paused
- **THEN** the highlight and shading respond to the stored relief and the sampled height profile and pigment quantities are preserved.

### Requirement: Solvent evaporation and binder curing can be distinguished

The studio SHALL represent the optional volatile fraction and the oxygen-dependent cure of a drying oil separately. Pickup SHALL respond to the supported cure state and formulation.

#### Scenario: A solvent-free stroke cures

- **WHEN** a solvent-free reference paint advances through its calibrated exposure interval
- **THEN** its binder state and pickup response follow the reference curve, modeled oxygen uptake is accounted for, and volatile-solvent loss is zero.

#### Scenario: Two thicknesses age under the same environment

- **WHEN** a thin and a thick deposit with a known volatile fraction are advanced under the source conditions
- **THEN** their solvent balances and cure observables are reported separately at the reference times and agree with their respective comparison intervals.

### Requirement: An oil project preserves its material age and shape

The studio SHALL expose the supported oil and brush properties in Advanced and retain paint height, composition, cure, tool load and elapsed simulation time through save, undo and interchange.

#### Scenario: Accelerated time and a wet save meet at the same age

- **WHEN** an artist saves a partly cured test stroke, reopens it and advances to the same simulated age as the reference run
- **THEN** the retained profile, composition and pickup measurements agree within the declared integration and cross-platform tolerances.
