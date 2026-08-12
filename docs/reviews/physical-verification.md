# Physical verification record

**Milestone-one date:** 2026-08-12

**Milestone-one candidate:** `e046e2cf96c6419623f373768f3ef1d548a23cc8`

**Milestone-one status:** **Partial / Unverified**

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

## Milestone-two terminal-output physical verification

**Date:** 2026-08-12

**Candidate checkout:** `codex/m2-electrical-dark` at
`20a699b50304de48b4730f92c603cf9e387f3ab8`, with the reviewed dirty
milestone-two candidate and an empty index

**Application:** `offline_seal_card`, version `20a699b-dirty`, application
binary SHA-256
`01373385bb3ca0a1851158dfa09ad4621594833049fe2c26eb13af3e7bbfe159`

**Milestone-two status:** **Implemented / Unverified**

This section records only the later, explicitly approved physical actions and
observations. It does not include a full serial log, unique device identifier,
credential, endpoint, private data, or generated configuration.

### Authorization and controlled boundary

Before device access, the orchestrator reconfirmed the isolated checkout,
feature branch, permitted remote, empty index, complete candidate diff,
connected target, port, 32 MB image configuration, and local application hash.
The connected target identified as an ESP32-S3 revision 0.2 with 8 MB PSRAM and
32 MB flash. Unique device-address output was filtered and is not recorded.

The installed application first booted as exact milestone-one version
`e046e2c`, so the approved plan reused it as the black-only baseline without a
baseline flash. With the battery disconnected and one USB power source, the
user observed initial black, the offer, and timeout back to black with no
unexpected behavior.

The orchestrator then application-flashed only the reviewed 658,272-byte
milestone-two image at `0x10000`. The flasher performed the necessary sector
erase only within the application image range and verified the written data
hash. It did not erase the device, rewrite the bootloader or partition table,
write NVS or storage, change networking, or flash another image.

### Tool-observed milestone-two evidence

- The boot log reported project `offline_seal_card`, app version
  `20a699b-dirty`, application ELF SHA-256 beginning `473169ea6`, and ESP-IDF
  6.0.2.
- CO5300 2.1.0 panel creation, CST9217 touch initialization, and LVGL task
  startup completed.
- Every bounded monitored resolved run emitted exactly one managed-BSP
  `Backlight off` information event. The monitored terminal-touch interval
  emitted no second event.
- No application error, panic, unexpected restart, callback-drop report,
  timer/queue failure, or brightness-off failure appeared during the bounded
  runs.

These logs prove application identity, initialization, and invocation count at
the public BSP boundary. They do not prove electrical power reduction, panel
sleep, rail state, or physical presentation.

### User-observed timeout journey

During a synchronized monitored reset, the user reported:

1. initial black;
2. the offer appearing after approximately three seconds;
3. the complete offer remaining visible until timeout;
4. the display becoming completely dark at the terminal outcome; and
5. no visible truncation, flash, residual frame, flicker, dialogue, restart, or
   other unexpected behavior.

### User-observed success and terminal-touch journey

During a separate synchronized monitored reset, the user reported:

1. the offer appearing normally;
2. one single tap leaving it unchanged;
3. a subsequent deliberate double-tap showing `Sealed`;
4. `Sealed` remaining for approximately one second before complete darkness;
5. three touches on the terminal-dark screen producing no visible response;
   and
6. no visible truncation, flash, residual frame, flicker, or other unexpected
   behavior.

The monitored run contained exactly one `Backlight off` event, including after
the terminal touches.

### Reset and power-cycle restoration

Starting from terminal dark, a synchronized reset restored initial black and a
normally visible offer after approximately three seconds. The offer later timed
out to terminal dark, with one `Backlight off` event and no application error.

Starting again from terminal dark with the battery disconnected, the user
removed the only USB power source for five seconds and reconnected the same
cable. Initial black and a normally visible offer returned, with no unexpected
behavior. This is qualitative evidence that the existing BSP startup restores
brightness after reset and full power removal; it is not an application wake
path.

### Black-frame evidence boundary

Source inspection proves that the LVGL-owned renderer requests black before it
calls the managed brightness-off API. The timeout and success observations add
qualitative evidence that no truncation, residual frame, flash, or flicker was
visible. They do not instrument or prove that a completed physical black-frame
flush always precedes the controller command under every timing condition.

### Unavailable electrical measurement

The user clarified that no inline USB power meter was available; the board was
powered directly by USB. No voltage, current, energy, 30-second sample, mean,
percentage reduction, or instrument-accuracy value was collected for either
firmware. Therefore:

- `AC-M2-04` remains **Required** and unverified;
- no comparison passed or failed, so `VER-008` does not make the milestone
  `Blocked`;
- no electrical-dark, lower-power, panel-off, sleep, or rail-off claim is made;
  and
- milestone two remains **Implemented / Unverified** under `AC-M2-05`.

### Milestone-two requirement assessment

| Scope | Status | Evidence boundary |
| --- | --- | --- |
| Application-only flash and boot | Verified | Exact local image hash, application-range write, flasher hash verification, and matching boot identity. |
| `AC-M2-03` physical presentation | Verified | User observed initial dark, full unresolved offer, single-tap no-op, success/confirmation, timeout, terminal dark, and no visible anomaly. |
| `PWR-003` exactly-once public action | Verified for bounded runs | Each monitored resolved run emitted one BSP event; terminal touches emitted no duplicate event. This is not an exhaustive scheduling proof. |
| `PWR-004` physical failure behavior | Partial / Unverified | No error occurred, so the failure path was not physically exercised; source and build evidence remain unchanged. |
| `PWR-005` restart behavior | Verified | Reset and five-second full power removal each restored a normally visible offer without an application wake path. |
| `AC-M2-04` comparative input power | Required | No suitable meter or raw readings were available. |
| Overall milestone two | Implemented / Unverified | Qualitative presentation passed; the required electrical comparison remains unavailable. |
