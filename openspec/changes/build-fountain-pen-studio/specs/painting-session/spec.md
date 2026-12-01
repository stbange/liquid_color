## ADDED Requirements

### Requirement: Input follows the active writing device

The application SHALL present touch controls on touch-first mobile devices and accept mouse and pen input where available. Navigation gestures SHALL preserve the ink already on the page.

#### Scenario: An artist changes a finger contact into a pinch

- **GIVEN** a mobile browser with its touch controls visible and a recorded pre-gesture sheet state
- **WHEN** a single contact is joined by a second for a pinch or pan before the stroke is committed
- **THEN** the view changes and the sheet matches the pre-gesture ink state.

#### Scenario: A pen and palm touch the same display

- **WHEN** a pressure-capable pen draws a pressure ramp with a flex nib while a palm touches the canvas
- **THEN** the source pen produces one continuous stroke with the expected contact-width response
- **AND** the palm and synthetic mouse events add no marks.

### Requirement: Visible light and shadows respond to scene geometry

The studio SHALL render a lit sheet on a support, including a nearby object's cast shadow and wet-dependent sheen. Artists SHALL be able to set the light direction and move an occluder.

#### Scenario: The lamp and pen cap move

- **GIVEN** an inked sheet with physical time paused, and a raised object of known dimensions on its support
- **WHEN** the artist rotates the directional light and then moves the object
- **THEN** the shadow footprint follows the projected geometry in both positions
- **AND** the ink quantities, wetness and recorded physical time are preserved.

### Requirement: One wet sheet can resume and undo complete strokes

The application SHALL save and reload the material, ordered deposits, tool, studio and timing state needed to continue painting. Closed documents SHALL resume at their saved simulation time. A failed replacement save SHALL preserve the previous valid document.

#### Scenario: A wet project is opened the next day

- **GIVEN** two sessions at the same tick using the same preset versions on the same reference build
- **WHEN** one session saves and reopens after its wall clock advances a day and both run the same next 120 ticks
- **THEN** their physical fields, tool loads and scene settings agree at the recorded precision.

#### Scenario: A save fails partway

- **GIVEN** a previously saved project
- **WHEN** replacement storage fails or is interrupted before commit
- **THEN** the previous project remains readable and the application reports the save failure.

#### Scenario: An artist undoes and redoes a line

- **WHEN** a single stroke and its recorded evolution are undone and then redone
- **THEN** the pen and sheet are restored to the corresponding recorded ticks and material quantities.

### Requirement: Export supports artwork and studio views

The application SHALL export an sRGB artwork PNG at the selected sheet resolution and SHALL allow a lit studio image as a separate user choice.

#### Scenario: Two exports of a shadowed page

- **WHEN** the artist exports the same paused page in artwork and studio modes
- **THEN** the artwork contains the ink and paper under the reference illuminant
- **AND** the studio image contains the selected lamp and occluder's shadow.
