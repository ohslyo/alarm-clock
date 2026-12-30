# Data Model: Pico 2 W Onboard LED Blink

This feature has no persistent data or external interfaces.

## Runtime State

### Onboard LED State

- **Meaning**: Whether the visible onboard LED is on or off.
- **Values**: `on`, `off`
- **Initial state**: `on`
- **Transitions**:
  - `on -> off` after 0.5 seconds
  - `off -> on` after 0.5 seconds
- **Invariant**: The state alternates continuously while the board remains powered.

## Validation Rules

- The LED state MUST change once at each 0.5-second interval.
- The CYW43 LED GPIO is used for state changes.
- No credential, network address, or persistent configuration state is required.
