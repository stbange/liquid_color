## ADDED Requirements

### Requirement: Finite ink supply and line formation

The studio SHALL transfer finite amounts of liquid and colorant through a pen feed to the physical sheet. Available ink, nib geometry, writing speed, angle, pressure response and paper properties SHALL affect the stroke.

#### Scenario: A pen pauses and writes

- **GIVEN** a calibrated fixture with a reference nib, ink, sheet and environment
- **WHEN** the pen dwells for the reference interval and then draws a line at the specified speed
- **THEN** the blot radius and line-width metric are recorded separately and fall within their predeclared comparison intervals.

#### Scenario: A stub turns through ninety degrees

- **GIVEN** a loaded 1.1 mm stub under a consistent contact load on the reference sheet
- **WHEN** the same controlled stroke is made at the two orthogonal tip orientations
- **THEN** the long and short tip dimensions produce the expected difference in deposited width within the preset's tolerance.

#### Scenario: A flex nib responds to load

- **WHEN** the reference flex nib draws at constant speed while applied load increases and is then released
- **THEN** its deposited width follows the bounded preset response and its tip spacing returns to the resting range.

#### Scenario: A pen runs short of ink

- **GIVEN** a feed demand greater than the available refill flow
- **WHEN** writing continues, pauses to recover with ink in the cartridge, and resumes
- **THEN** delivery decreases as the feed empties and recovers within the documented refill interval.

### Requirement: Conserved transport in a porous sheet

The studio SHALL represent surface liquid, moisture held in the sheet and mobile and deposited colorant. Transfers SHALL preserve nonnegative state and account for all introduced, collected and evaporated material.

#### Scenario: A closed colorant budget

- **GIVEN** a known nonzero pen load and a sealed-edge sheet
- **WHEN** a writing and resting sequence advances 1,000 ticks
- **THEN** total colorant in the tool, sheet and collected waste agrees with initial plus injected colorant within 0.1% of the known load
- **AND** the water ledger reconciles to the same relative tolerance after evaporation and refill are accounted for.

#### Scenario: Two papers take the same ink

- **GIVEN** a sized writing paper and a more absorbent paper with recorded reference observations
- **WHEN** the same pen lays down a repeatable line on each
- **THEN** the spreading and smudge-time observations can be compared at the specified physical scale and time against each paper's declared reference intervals.

### Requirement: Environment and support have physical effects

The studio SHALL expose temperature, relative humidity and absolute pressure with units and SHALL use the supported values in its aqueous transport model. Mobile liquid on a tilted support SHALL respond to gravity.

#### Scenario: Humidity changes evaporation

- **GIVEN** equal aqueous films with the same surface and air temperature, pressure, paper and air movement
- **WHEN** one runs at 40% RH and the other at 70% RH
- **THEN** the higher-humidity film loses less water to evaporation during the comparison interval.

#### Scenario: Temperature and pressure are varied independently

- **WHEN** a reference film runs at two temperatures and two total pressures within the supported room range
- **THEN** its evaporation flux agrees with independent reference calculations or measurements within the declared tolerance for each condition.

#### Scenario: The board tilts

- **WHEN** a sufficiently mobile puddle rests on a tilted sealed-edge board
- **THEN** the centre of mass of the free liquid moves downslope over the reference interval while its accounted material remains balanced.
