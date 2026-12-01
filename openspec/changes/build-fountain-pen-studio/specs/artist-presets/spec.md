## ADDED Requirements

### Requirement: Ready to write on first use

An artist SHALL be able to write, choose a nib and ink, undo and save on first use. Detailed physical parameters SHALL be initially hidden inside the relevant submenus.

#### Scenario: An artist opens the studio for the first time

- **GIVEN** a fresh install or cleared browser profile
- **WHEN** the artist opens the studio and draws with one pointer
- **THEN** a loaded default nib deposits ink on writing paper while all advanced parameter groups are collapsed.

#### Scenario: A mobile artist returns from settings

- **WHEN** the artist opens the ink settings, changes a valid value and returns to a partially written page
- **THEN** the same sheet and viewport are visible and the next stroke uses the new ink setting.

### Requirement: Advanced physical parameters are editable and traceable

Each supported artist-relevant physical parameter SHALL be discoverable in the relevant advanced group. It SHALL have a named quantity, units where applicable, a valid domain, a default, and provenance describing whether its value is measured, fitted, estimated or user-edited.

#### Scenario: An artist tunes a stub

- **WHEN** the artist changes tip width and feed conductance, then replays the preset's comparison stroke
- **THEN** the stroke reflects the new geometry and supply, shows the applied units and can be compared with the original preset.

#### Scenario: A parameter falls outside its numeric domain

- **WHEN** a typed value or imported value is nonfinite, has an incompatible unit or exceeds a supported numeric bound
- **THEN** the affected parameter is identified and the previous valid preset remains usable.

#### Scenario: A gold-hued ink is tuned

- **WHEN** the artist changes dye concentration in a copy of the gold-hued dye preset
- **THEN** the next reference stroke shows the corresponding change in optical density and the edit is recorded with its concentration unit.

### Requirement: Editable presets survive a restart and can be shared

The studio SHALL let the artist copy, name, reset, save, export and import compatible tool or material presets. Presets SHALL identify their schema and persist the values used to reproduce a stroke.

#### Scenario: A custom pen is reopened on another target

- **GIVEN** a named pen with an edited flex response
- **WHEN** it is saved, exported and opened on another supported target with compatible content
- **THEN** the resolved parameters and reference-stroke response agree within the declared cross-platform tolerances.

#### Scenario: A parameter group is reset

- **WHEN** an artist resets the nib group in a custom pen
- **THEN** the source preset's nib defaults are restored and the artist's edits to other groups are retained.
