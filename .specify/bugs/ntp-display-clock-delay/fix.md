# Bug Fix: Align NTP display time to received microseconds and second boundaries

- **Slug**: ntp-display-clock-delay
- **Fixed**: 2027-01-02
- **Assessment**: ./assessment.md
- **Status**: applied

## Summary

The SNTP callback now preserves microsecond precision and records the
monotonic timestamp at receipt. The main loop derives display time from that
paired base and realigns display deadlines to the next UTC/JST second
boundary.

## Changes

| File | Change | Notes |
|------|--------|-------|
| `lwipopts.h` | modified | Uses lwIP's microsecond SNTP callback |
| `wifi_ntp.h` | modified | Replaced whole-second API with synchronized time-base API |
| `wifi_ntp.c` | modified | Stores epoch microseconds and monotonic receipt time atomically by generation |
| `alarm-clock.c` | modified | Derives elapsed time from the paired base and realigns display scheduling |
| `clock_time.h` | modified | Added next-second wait helper |
| `clock_time.c` | modified | Added next-second wait calculation |
| `tests/test_clock_time.cpp` | modified | Added second-boundary phase tests |
| `specs/004-wifi-ntp-clock/contracts/wifi-time-api.md` | modified | Updated the Wi-Fi/NTP API contract |

## Diff Highlights (optional)

- `SNTP_SET_SYSTEM_TIME_US(sec, us)` forwards whole seconds and fractional
  microseconds to `wifi_ntp_set_utc_microseconds`.
- The callback stores `epoch_microseconds` and
  `monotonic_at_sync` under a generation marker.
- The main loop computes `utc_microseconds = base + elapsed_monotonic_us`
  and uses `clock_time_microseconds_until_next_second` to choose the next
  display deadline.

## Tests Added or Updated

- `tests/test_clock_time.cpp::ClockTime.CalculatesMicrosecondsUntilNextSecond`
  — pins exact, fractional, and submicrosecond boundary waiting behavior.

## Local Verification

- Commands run:
  - `g++ -std=c++17 ... tests/test_clock_time.cpp clock_time.c ...` → 5
    clock-time tests passed.
  - `cmake -S . -B build -G Ninja && cmake --build build --parallel` after
    loading the `BUILDING.md` environment → passed; firmware linked
    successfully.
- The initial shell did not contain CMake/Ninja on `PATH`. They are available
  under `$HOME/.pico-sdk/cmake/v4.3.4/bin` and
  `$HOME/.pico-sdk/ninja/v1.13.2`, as documented in `BUILDING.md`.
- Manual checks: confirmed no remaining production references to
  `wifi_ntp_get_utc()` or `wifi_ntp_set_utc()`.

## Deviations from Assessment

- No source-remediation deviation.
- The Wi-Fi/NTP API contract was added to the change scope because the
  existing contract still documented the removed whole-second API.

## Follow-ups

- Run the full firmware build when `cmake`/`ninja` are available.
- Validate on hardware that the OLED update aligns to the expected
  UTC/JST second boundary and that callback fractional precision is retained.
