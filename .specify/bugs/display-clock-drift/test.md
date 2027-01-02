# Bug Verification: Displayed clock drift

- **Slug**: display-clock-drift
- **Tested**: 2027-01-02
- **Assessment**: ./assessment.md
- **Fix**: ./fix.md
- **Result**: partial

## Summary

The host-side clock progression and firmware build pass with the fix, including
the new 61-second elapsed-time check. The original long-running hardware
reproduction was not performed in this session, so end-to-end disappearance
of the three-minute drift has not been demonstrated on a Pico 2 W.

## Checks Performed

| Check | Command / Action | Result | Notes |
|-------|------------------|--------|-------|
| Post-fix reproduction | Extended Pico 2 W comparison with a reference clock | not-run | Hardware was not available in this session |
| New / updated tests | `tests/build/alarm_clock_host_tests --gtest_filter=ClockTime.*` | pass | 4 clock-time tests passed |
| Regression suite | `ctest --test-dir tests/build --output-on-failure` | pass | 15 tests passed |
| Firmware build | `cmake -S . -B build -G Ninja && cmake --build build --parallel` | pass | Pico 2 W firmware configured and linked |

## Output Excerpts

```text
[==========] 15 tests from 5 test suites ran.
[  PASSED  ] 15 tests.
```

```text
Linking CXX executable alarm-clock.elf
```

## Residual Risks

- The monotonic elapsed-time helper is tested, but the NTP callback and
  resynchronization path are not exercised by the host suite.
- The original symptom requires an extended real-time comparison to verify
  that no drift accumulates through sensor and OLED processing.
- Absolute display scheduling was compiled successfully, but device-level
  timing behavior remains to be observed.

## Recommendation

Hold final closure until the Pico 2 W is run for a sufficiently long period
against a reference clock and NTP resynchronization is observed. The source
and host checks support the fix, but the end-to-end reproduction remains
unverified on hardware.
