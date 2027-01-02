# Bug Assessment: NTP display clock is delayed by accumulated subsecond timing error

- **Slug**: ntp-display-clock-delay
- **Created**: 2027-01-02
- **Source**: pasted text
- **Verdict**: valid
- **Severity**: medium

## Report (verbatim or summarized)

> 表示時刻が約2秒遅れている。NTP時刻を秒単位で切り捨てて保存し、基準の単調時刻をメインループの検知時点で記録し、表示更新の位相も秒境界に合っていないため、最大3秒弱の遅れが積み上がる。受信時点で基準を記録し、小数秒を保持し、表示更新を秒境界に合わせたい。

The report says the displayed clock is roughly two seconds late. It attributes
the delay to integer-second NTP storage, recording the monotonic reference
only when the main loop later detects a changed NTP value, and scheduling
updates on a phase unrelated to the UTC second boundary. The requested
behavior is to capture the reference at NTP receipt, retain subsecond
precision, and align display updates to second boundaries.

## Symptom

After NTP synchronization, the displayed time can remain behind real time by
as much as nearly three seconds. The expected behavior is for the display to
stay synchronized with NTP, including subsecond timing, and update on a
second-aligned schedule.

## Reproduction

1. Synchronize the device to NTP successfully.
2. Observe the displayed clock against a reference clock.
3. Repeat around the NTP synchronization boundary and during normal display
   updates.

[NEEDS CLARIFICATION: Exact hardware/session conditions and reference-clock
comparison procedure that reproducibly produce the reported roughly two-second
delay.]

[NEEDS CLARIFICATION: Whether the reported delay is observed immediately
after a single synchronization or also accumulates over later resynchronizations.]

## Suspected Code Paths

- `wifi_ntp.c:87` — `wifi_ntp_set_utc(uint64_t seconds)` stores only an
  integer UTC epoch second from the SNTP callback.
- `lwipopts.h:72` — `SNTP_SET_SYSTEM_TIME(sec)` routes lwIP's SNTP result into
  `wifi_ntp_set_utc` with an integer-second callback API.
- `alarm-clock.c:123` — the main loop detects a changed `utc` value and only
  then stores `local_seconds_base` and `local_clock_synced_at`.
- `alarm-clock.c:130` — elapsed monotonic time is added to the integer-second
  base, so the callback's receipt-time phase is not retained.
- `alarm-clock.c:106` — `next_display_at` is initialized with
  `make_timeout_time_ms(1000)`, not explicitly aligned to an NTP second
  boundary.
- `alarm-clock.c:265` — the display loop advances an absolute deadline by
  1000 ms, preserving a phase established at loop startup rather than at a
  clock second boundary.
- `clock_time.c:56` — `clock_time_add_elapsed` accepts microsecond elapsed
  time but adds only whole elapsed seconds to an integer base.

## Root Cause Hypothesis

High confidence: the current implementation separates NTP receipt from the
point at which both bases are established. `wifi_ntp_set_utc` stores a whole
UTC second, while `alarm-clock.c` later notices the changed value and records
the monotonic reference. The delay between callback receipt and detection,
plus any subsecond offset discarded by integer-second storage, can therefore
make the clock's initial phase late. The display deadline is also started
from a relative 1-second timeout and is not aligned to UTC/JST second
boundaries, so the final update phase may differ from the second transition.
These independent timing offsets explain the reported multi-second upper
bound.

## Proposed Remediation

**Preferred**: establish a synchronized time base inside or immediately from
the SNTP receive callback, recording both the NTP epoch/subsecond value and
the corresponding monotonic timestamp in one atomic state update. Preserve
subsecond precision through the shared NTP state and all clock progression
calculations. In the main loop, derive the displayed epoch from that base and
elapsed monotonic time rather than later detecting an integer-second value
change. Initialize and advance display deadlines from an absolute schedule
aligned to the selected second boundary, accounting for the existing
sensor/OLED processing time without changing the schedule phase.

The exact way to obtain the NTP fractional component depends on the lwIP
SNTP API used by this build. If that API exposes only whole seconds,
the remediation must add or enable a callback path that exposes the server
timestamp/fraction or otherwise retain an explicit subsecond offset and
document its source; it must not silently assume that the callback's integer
second is the exact receive instant.

**Alternatives**:
- Keep the callback API whole-second-only and use the callback monotonic
  receipt time as the subsecond origin. This is simpler but cannot recover
  the original NTP fractional offset and may leave a fraction-of-a-second
  error.
- Align only the display loop without changing NTP state. This would improve
  update phase but would not remove the callback/detection delay or discarded
  subsecond precision.

**Files likely to change**:
- `wifi_ntp.c`
- `wifi_ntp.h`
- `lwipopts.h`
- `alarm-clock.c`
- `clock_time.c`
- `clock_time.h`
- `tests/test_clock_time.cpp`
- Any host-testable shared time-base helper added for the synchronization
  state

**Tests to add or update**:
- Verify that a callback receives and stores a subsecond NTP offset together
  with the monotonic receipt reference.
- Verify that the main loop does not introduce a delay by detecting the NTP
  value later.
- Verify that a base plus 61.25 seconds of monotonic elapsed time produces the
  correct displayed second and subsecond phase.
- Verify that resynchronization atomically replaces both the epoch/fraction
  base and monotonic reference.
- Verify display scheduling remains on the intended second boundary across
  sensor/OLED processing delays and multiple loop iterations.
- Verify JST date/time formatting remains correct across day/month boundaries.

## Risks & Considerations

- A whole-second callback API may not expose server fractional precision;
  changing the lwIP integration or callback contract requires verification
  against the actual SDK/lwIP version.
- Replacing epoch and monotonic references must be atomic from the main-loop
  consumer's perspective, or the display may briefly combine mismatched bases.
- 32-bit Pico time values, `uint64_t` epoch values, and signed/unsigned
  monotonic differences need careful overflow and ordering handling.
- An absolute display schedule can catch up by one or more missed deadlines
  after a blocking operation; define whether to skip missed phases or process
  the next aligned deadline.
- The change may affect serial timing logs and the existing 1-second update
  cadence even though the display behavior is intended to improve.

## Open Questions

- [NEEDS CLARIFICATION: Which lwIP/SNTP version and callback API are used by
  the current Pico SDK build, and does it expose NTP fractional timestamp
  information?]
- [NEEDS CLARIFICATION: What exact reference clock and measurement method
  confirmed the roughly two-second delay?]
- [NEEDS CLARIFICATION: Is the desired second boundary UTC, JST, or a display
  schedule aligned to the received NTP second?]
