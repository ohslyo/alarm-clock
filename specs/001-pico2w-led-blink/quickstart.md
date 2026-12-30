# Quickstart: Pico 2 W Onboard LED Blink

## Prerequisites

- Raspberry Pi Pico 2 W
- Pico SDK project configured for `pico2_w`
- Raspberry Pi Pico VS Code extension
- USB data/power connection suitable for loading firmware

## Build

1. Open the project in VS Code.
2. Run **Compile Pico Project** from the Raspberry Pi Pico extension.
3. Confirm the build completes with no compiler or linker warnings.

## Run

1. Load the generated firmware onto the Pico 2 W.
2. Reset or power-cycle the board.
3. Observe the onboard LED for at least 10 seconds.

## Expected Result

- The onboard LED turns on after startup.
- It remains on for approximately 0.5 seconds.
- It turns off for approximately 0.5 seconds.
- The sequence repeats continuously while powered.
- No Wi-Fi connection or credential entry is needed.

## Pass Criteria

The check passes when at least 10 uninterrupted on/off cycles are visible and each on/off period
is approximately 0.5 seconds. The check fails if the LED remains fixed, flashes on a normal RP2350
GPIO-only path, or stops cycling while the board remains powered.
