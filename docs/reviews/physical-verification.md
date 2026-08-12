# Milestone-one physical verification

**Date:** 2026-08-12

**Candidate:** `e046e2cf96c6419623f373768f3ef1d548a23cc8`

**Overall status:** **Partial / Unverified**

This record separates direct tool evidence, user-observed presentation evidence,
and remaining measurement gaps. It contains no credentials, device address,
private endpoint, captured private data, full serial log, or build product.

## Authorized device action

The user explicitly approved one normal flash and bounded physical verification.
The orchestrator verified the isolated checkout, feature branch, permitted
remote, clean committed candidate, connected ESP32-S3 target, and matching 32 MB
flash capacity before writing.

A clean ESP-IDF 6.0.2 build resolved managed BSP 3.0.0, LVGL 9.5.0, and CST9217
2.0.0. The normal flash wrote and verified only:

- bootloader at `0x0`;
- partition table at `0x8000`; and
- application at `0x10000`.

No erase-all, storage-partition write, network change, credential use, firmware
edit, test edit, PR, merge, or `main` update occurred.

## Tool-observed board evidence

- The connected target identified as ESP32-S3 revision 0.2 with 8 MB PSRAM and
  32 MB flash.
- All three written images passed the flasher's data-hash verification.
- The boot log reported project `offline_seal_card`, app version `e046e2c`, and
  ESP-IDF 6.0.2.
- CO5300 panel creation, CST9217 identification/466×466 resolution, touch IRQ
  registration, and LVGL task startup completed.
- No application error, panic, restart, callback-drop report, or timer/queue
  failure appeared during the bounded success and timeout observation windows.

These observations verify target identity, flash integrity, normal boot, and
driver/UI-runtime initialization. They do not by themselves verify visible
output or human touch behavior.

## User-observed success journey

During a synchronized reset and observation, the user reported seeing exactly
the instructed journey:

1. initial black presentation;
2. the offer with exactly “3 open loops today” and “Double-tap to seal” after
   approximately three seconds;
3. one deliberate physical double-tap producing “Sealed”;
4. “Sealed” remaining for approximately one second; and
5. a fully black presentation afterward, with no reported flicker, residual UI,
   restart, or unexpected behavior.

## User-observed single-tap and timeout journey

During a second synchronized reset, the user explicitly confirmed:

- one physical tap produced no visible response;
- the offer remained visible for the unresolved response window;
- the screen turned black after approximately twenty seconds;
- “Sealed” did not appear;
- no decline message or follow-up appeared; and
- no flicker, restart, residual UI, or other unexpected behavior was observed.

## Requirement assessment

| Scope | Status | Evidence boundary |
| --- | --- | --- |
| Board boot and display/touch initialization | Verified | Direct boot and driver logs from the flashed candidate. |
| `UI-001`, `UI-003`, `UI-005`, `UI-006`, `UI-007` visible behavior | Verified | Direct user observation on the target board. |
| `UI-004` ordinary valid double-tap | Verified | One deliberate physical double-tap resolved the visible offer once. |
| `TIM-004`, `TIM-007` visible outcome behavior | Verified | Offer remained visible while unresolved; both observed outcomes became black well within ten seconds. |
| `TIM-001`, `TIM-002`, `TIM-005`, `TIM-006` exact physical tolerances | Partial / Unverified | Approximate behavior was observed; no synchronized instrument or video measurement established the numerical tolerances. |
| `TIM-003` physical 50/500 ms boundaries | Partial / Unverified | Ordinary double-tap and single-tap behavior was observed; exact physical boundary stimuli were not instrumented. |
| Interruption/requeue and stale/race behavior | Implemented / Unverified | Production-source host tests pass; milestone one intentionally has no visible interruption control, and no hardware injection/stress run was performed. |

`AC-M1-04` therefore has meaningful physical presentation evidence but remains
**Partial / Unverified** at its exact timing and gesture boundaries. Compilation,
host tests, source inspection, and approximate human observation are not being
presented as instrumented measurements.

## Remaining gaps

- Measure the physical offer, timeout, confirmation, and decline-render timing
  against their numerical tolerances with a synchronized method if full
  `AC-M1-04` verification is required.
- Generate controlled physical releases at the 49/50/500/501 ms boundaries if
  target-level boundary evidence is required; current exact-boundary evidence is
  from host tests against production controller sources.
- FreeRTOS queue saturation, touch/timeout producer ordering under induced load,
  and timer stop/rearm interleavings were not hardware-stress tested.
- Visual black is not evidence of electrical panel-off or low power; those are
  later, unapproved decisions.
