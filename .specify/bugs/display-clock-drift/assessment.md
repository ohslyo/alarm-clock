# Bug Assessment: Displayed clock drifts from real time despite NTP synchronization

- **Slug**: display-clock-drift
- **Created**: 2027-01-02
- **Source**: pasted text
- **Verdict**: valid
- **Severity**: medium

## Report (verbatim or summarized)

The displayed time gradually becomes late. On 2027-01-02, a three-minute
delay was observed and disappeared after NTP resynchronization. During the
period before resynchronization, the main loop increments its local second
counter once per loop, but the loop performs sensor reads and OLED rendering
before sleeping for one second, so processing time is also accumulated as
clock drift.

## Symptom

After NTP synchronization, the displayed clock advances slower than real
time because each loop adds one second while also consuming variable
processing time. The accumulated error can reach several minutes and is reset
by NTP synchronization.

## Reproduction

1. Synchronize the device to NTP successfully.
2. Run the main loop continuously while sensor reads and OLED rendering take
   non-zero time.
3. Observe the displayed time over an extended period.
4. Compare it with a reference clock or wait for NTP resynchronization.

Expected: the displayed time follows real elapsed time within the
approximately one-second update tolerance.

Observed: the displayed time becomes increasingly late until NTP updates the
base timestamp.

## Suspected Code Paths

- `alarm-clock.c:115` — `local_seconds += 1U` advances the clock by one second
  per loop regardless of the elapsed monotonic time.
- `alarm-clock.c:247` — `sleep_ms(1000)` sleeps after sensor and OLED work, so
  loop duration is processing time plus one second.
- `alarm-clock.c:105` — `utc` is read from the shared NTP state and only
  replaces `local_seconds` when the UTC value changes.
- `specs/004-wifi-ntp-clock/spec.md:FR-005` — requires time updates every
  second.
- `specs/004-wifi-ntp-clock/spec.md:SC-002` — allows approximately 0.9–1.1
  seconds of update interval, which is incompatible with a fixed counter
  advanced only once per loop.

## Root Cause Hypothesis

High confidence: the local clock is modeled as a loop-counted integer rather
than as NTP epoch time plus elapsed monotonic time. Because loop duration is
processing time plus a one-second sleep, every loop advances the displayed
clock by more than one real second of elapsed time in the loop's own
counter. The next NTP value changes `previous_utc`, replacing the accumulated
base and making the drift disappear.

## Proposed Remediation

**Preferred**: retain the NTP epoch base and the monotonic time at
synchronization. Derive the displayed epoch from `NTP base + elapsed
monotonic time` for each update, rather than incrementing `local_seconds`
once per loop. Preserve absolute scheduling for display updates and account
for NTP resynchronization by atomically replacing both the epoch base and
monotonic reference.

**Alternatives**:
- Measure loop processing duration and subtract it from the sleep, but this
  is less robust and can still drift under scheduling delays or jitter.
- Increment from `get_absolute_time()` at each loop, but that still requires
  a clear epoch/monotonic reference and careful handling of resynchronization.

**Files likely to change**:
- `alarm-clock.c`
- `tests/test_clock_time.cpp` or a new host-testable clock progression helper

**Tests to add or update**:
- Verify that a synchronized base plus 61 seconds of monotonic elapsed time
  produces a clock 61 seconds ahead.
- Verify that sensor/OLED processing time does not add to the clock's
  progression.
- Verify that NTP resynchronization replaces the epoch and monotonic base.
- Verify the existing JST date/time formatting remains correct across
  day/month boundaries.

## Risks & Considerations

- A monotonic-time source and the NTP epoch must share one synchronization
  point to avoid a partial or inconsistent base update.
- Clock handling must remain correct on 32-bit values and across date
  boundaries.
- If NTP updates are not monotonic or occur while the loop is updating,
  synchronization races should be considered.
- Scheduling changes should not remove the existing sensor and OLED update
  behavior.

## Open Questions

- [NEEDS CLARIFICATION: What monotonic-time API and resolution are available
  and reliable in the Pico SDK build used here?]
- [NEEDS CLARIFICATION: How often does SNTP call `wifi_ntp_set_utc()`, and can
  the same epoch value be observed for a later resynchronization?]
