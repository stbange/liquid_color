## ADDED Requirements

### Requirement: Editable content travels with each application

The Windows, Linux, macOS and browser releases SHALL load their shipped scripts, graphics, sounds and shaders as loose external files. The browser release SHALL support user-enabled local content. Packs SHALL use stable identifiers and a versioned API.

#### Scenario: An artist changes a nib without rebuilding

- **GIVEN** a packaged app and an editable round-tip Lua definition
- **WHEN** a compatible definition changes the pressure response and the app reloads the pack
- **THEN** a controlled stroke reflects the new response using the same executable or Wasm binary.

#### Scenario: A browser pack supplies a different surface

- **WHEN** an artist imports an enabled pack with an alternate sheet texture and reopens the browser app
- **THEN** the pack persists locally, the changed texture appears, and built-in content remains available.

### Requirement: Release evidence includes unit and painting-session tests

The release process SHALL require at least 95% executable-line coverage from unit tests independently for first-party C and for Lua. It SHALL record automated painting-session results against the packaged native and browser application.

#### Scenario: Unit coverage or a game test fails

- **WHEN** either first-party unit coverage report falls below 95% or a required painting replay fails
- **THEN** the revision cannot deploy to Pages and its reports identify the missing coverage or failing action.

#### Scenario: The project path contains the repository prefix

- **WHEN** a browser writes a line, saves, reloads and exports under the repository's deployment path
- **THEN** its test verifies the material changes and exported PNG and fails on missing required resources.

### Requirement: Distributed builds record their source, licenses and public link

The project SHALL use main as its only development and publication source branch, deploy the tested web build through GitHub Pages, and place the application link at the top of the repository README. Packages SHALL carry an MIT license for the project's code and CC BY 4.0 with attribution for the project's art.

#### Scenario: A passing revision is published

- **WHEN** all required checks of a main revision pass and its web artifact is deployed to Pages
- **THEN** the first visible README link opens the published pen studio and its loose resources resolve at that URL.

#### Scenario: A release is unpacked

- **WHEN** an artist opens the package credits
- **THEN** project code and art license notices, creator and source credits, modifications, and applicable third-party notices can be located.
