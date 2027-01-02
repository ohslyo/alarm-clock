# Bug Verification: NTP display clock delay

- **Slug**: ntp-display-clock-delay
- **Tested**: 2027-01-02
- **Assessment**: ./assessment.md
- **Fix**: ./fix.md
- **Result**: verified

## Summary

The firmware builds and all 16 host tests pass, including the new
second-boundary calculation test. The user has confirmed that the OLED clock
delay was checked and is resolved on hardware.

## Checks Performed

| Check | Command / Action | Result | Notes |
|-------|-------------------|---------|-------|
| Reproduction (post-fix) | Compare OLED/JST time with a reference clock after NTP sync on Pico 2 W | pass | The user confirmed the hardware check resolved the reported delay |
| New / updated tests | `ctest --test-dir tests/build --output-on-failure` | pass | 16/16 tests passed |
| Regression suite | Host test build and CTest suite | pass | Includes all existing clock, sensor, and holiday tests |
| Firmware build | `cmake --build build --parallel` | pass | Existing configured firmware build completed with no work needed |
| Lint / type-check | Not configured | not-run | No project lint/type-check command is configured |

## Output Excerpts

```text
100% tests passed, 0 tests failed out of 16
Total Test time: 0.07 sec
```

```text
ninja: no work to do.
```

## Residual Risks

- The exact hardware measurement values and reference-clock procedure were
  not recorded in this session.
- The desired second boundary is assumed to be UTC/JST second-aligned,
  matching the assessment contract; no external reference-clock comparison
  was available.
- The test suite verifies the boundary helper and existing time formatting,
  but does not directly exercise the lwIP callback or Pico monotonic
  timestamp state.

## Recommendation

Close the bug. The Pico 2 W hardware check was confirmed by the user, and the
firmware build plus 16 host tests also pass.
