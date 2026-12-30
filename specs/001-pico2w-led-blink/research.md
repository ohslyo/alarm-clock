# Research: Pico 2 W Onboard LED Blink

## Decision: Initialize CYW43 and control its LED GPIO

Use `cyw43_arch_init()` for the CYW43 subsystem and
`cyw43_arch_gpio_put(CYW43_WL_GPIO_LED_PIN, value)` for the onboard LED.

**Rationale**: Pico 2 W's onboard LED is connected to the CYW43 wireless chip, not to a normal
RP2350 GPIO. The Pico SDK board header defines `CYW43_WL_GPIO_LED_PIN`, and the CYW43 architecture
API provides the required wireless-chip GPIO operation.

**Alternatives considered**:
- Normal `gpio_put` on an RP2350 pin: rejected because the onboard LED is not directly attached
  to that GPIO.
- Direct CYW43 driver calls: rejected as less consistent than the Pico SDK architecture API.

## Decision: No Wi-Fi network connection

Do not call station or access-point enable/connect APIs. Only initialize the CYW43 subsystem needed
for onboard LED access.

**Rationale**: The requested behavior does not require network service, and avoiding connection
setup keeps the initial hardware check small and independent of credentials.

**Alternatives considered**:
- Existing Wi-Fi connection flow: rejected because it requires credentials and is outside the
  initial hardware check.

## Decision: Use `sleep_ms`

Alternate the LED state in an indefinite loop, calling `sleep_ms(500)` between state changes.

**Rationale**: This directly produces the requested 0.5-second on/off intervals and matches the
existing Pico SDK project conventions.

**Alternatives considered**:
- Hardware timers or alarms: rejected as unnecessary complexity for this single learning stage.

## Decision: Preserve existing project structure

Keep CMake configuration and the existing `alarm-clock.c` entry point. Obsolete Wi-Fi and I2C
behavior is excluded from this feature's implementation.

**Rationale**: This follows the constitution's small-increment rule and the requested no-new-module
constraint.

**Alternatives considered**:
- New LED module or helper library: rejected because the feature explicitly requires one entry
  point and no module split.
