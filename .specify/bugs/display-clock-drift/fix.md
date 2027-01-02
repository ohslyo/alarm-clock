# Bug Fix: Prevent displayed clock drift from accumulated loop time

- **Slug**: display-clock-drift
- **Fixed**: 2027-01-02
- **Assessment**: ./assessment.md
- **Status**: applied

## Summary

The display clock now derives its value from an NTP epoch base plus elapsed
monotonic time instead of incrementing once per main-loop iteration. Display
loop scheduling also advances from an absolute deadline.

## Changes

| File | Change | Notes |
|------|--------|-------|
| `clock_time.h` | added elapsed-time helper declaration | exposes host-testable epoch progression |
| `clock_time.c` | added elapsed-time helper | converts elapsed microseconds to seconds |
| `alarm-clock.c` | replaced loop-count increment | keeps NTP base and monotonic synchronization point |
| `alarm-clock.c` | replaced fixed sleep | schedules subsequent updates from an absolute deadline |
| `tests/test_clock_time.cpp` | added elapsed-time test | pins 61-second progression to the base time |

## Diff Highlights

- On NTP change, store `clock_time_to_jst(utc)` and
  `get_absolute_time()` as the clock base.
- On subsequent loops, calculate
  `base + elapsed_monotonic_microseconds / 1_000_000`.
- Advance `next_display_at` with `delayed_by_ms()` after sleeping until the
  existing absolute deadline.

## Tests Added or Updated

- `tests/test_clock_time.cpp::ClockTime.AddsElapsedMonotonicTimeToBase` —
  verifies elapsed monotonic time advances the base epoch by the expected
  seconds.

## Local Verification

- Commands run: `make -C tests/build -j2` → built successfully.
- Commands run:
  `tests/build/alarm_clock_host_tests --gtest_filter=ClockTime.*` → 4 tests
  passed.
- Firmware build unavailable in this environment because `ninja` and `cmake`
  executables are not installed.
- Pico SDK header inspection confirmed `absolute_time_diff_us()` and
  `delayed_by_ms()` are available in the configured SDK.

## Deviations from Assessment

No source-level deviation. The NTP update and monotonic reference are stored
together in the existing main-loop state. The proposed remediation's
host-testable helper was added to keep elapsed-time behavior testable.

## Follow-ups

- Run the firmware build with the project's normal toolchain when available.
- Exercise the device over an extended period and compare with a reference
  clock.
