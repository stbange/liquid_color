## ADDED Requirements

### Requirement: Reflective flakes are carried, deposited and relit

The studio SHALL provide a tunable gold shimmer ink whose flake load and deposition affect its appearance under a directional light. Artists SHALL be able to save and reapply its settings.

#### Scenario: A lamp moves over matched dry ink strips

- **GIVEN** reference strips of golden dye and an ink with a known nonzero flake load on the same paper
- **WHEN** the artist changes lamp angle with time paused
- **THEN** the shimmer strip's angular response agrees with its declared fixture and both strips retain their material quantities and deposit locations.

#### Scenario: A user tunes and restores the flake load

- **WHEN** a user edits flake concentration in Advanced, paints the reference stroke and reopens the project on a compatible target
- **THEN** the recorded preset, deposited flake quantity and orientation pattern are restored within the cross-platform tolerances.
