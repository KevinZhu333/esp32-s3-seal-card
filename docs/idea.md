# Product decisions

**Decision status:** Milestone one was approved on 2026-08-11. The bounded
milestone-two electrical-dark decisions were approved on 2026-08-12 and are
promoted into `docs/spec.md`. On 2026-08-12 the user selected WSS as the
milestone-three transport, confirmed that its cloud endpoint must be built, and
approved the seven-decision bounded M3 package in
`docs/handoffs/m3-decision-draft.md` for contract promotion. Promotion is
complete after the user approved `DEC-031` on 2026-08-12. The normative M3
contract is in `docs/spec.md`; implementation status belongs in
`docs/design.md`.

The read-only product reference at
`/Users/starspulse/Downloads/demo-kickoff.en(1) (1).html` was inspected for the
one-bit, ephemeral interaction concept and its longer-term cloud/device
direction. Its accumulated architecture and identifiers are not imported into
this standalone project. The approved decisions and the promoted requirements
in `docs/spec.md` are authoritative.

## Purpose

The long-term product is a quiet wearable endpoint for cloud-detected follow-up
needs: a cloud-side system identifies one bounded interaction, delivers a
privacy-safe offer to the device, the device renders an ephemeral card, and the
user's one-bit result can return for backend handling.

M1/M2 prove the smallest presentable device interaction: the wearable surfaces
one synthetic card, accepts one deliberate double-tap, gives a brief local
confirmation, and gets dark again. M3 now adds only the synthetic WSS transport
needed to prove that same one-bit round trip; real data and backend behavior
remain unapproved.

## Approved long-term direction

| Decision | Approved direction | Boundary |
| --- | --- | --- |
| DEC-021 | The eventual product lets a cloud-side system send a bounded follow-up offer that needs user interaction; the wearable creates the ephemeral card locally and returns the one-bit outcome for backend handling. | M3 proves only one synthetic WSS round trip. Real follow-up detection, task data, fulfillment, persistence, and integrations remain unapproved. |
| DEC-022 | Milestone three uses WebSocket Secure (`wss://`) as the device/cloud application transport. | Plain WebSocket, HTTP polling, MQTT, BLE, and USB are not the M3 card transport. Local loopback tests may use `ws://`; the deployed device path must use `wss://`. |
| DEC-023 | The milestone-three cloud WSS endpoint does not already exist and must be built. | No old-project cloud receiver may be copied, imported, inspected for implementation, or deployed. |
| DEC-024 | The endpoint lives under `cloud/` in this repository, and the bounded M3 implementor may change its files as part of the same reviewed slice. | One repository and one review packet are smaller than a second project and workflow. |
| DEC-025 | The endpoint uses Node.js 24 and direct `ws` 8.21.0 with an exact lockfile; firmware uses official managed `espressif/esp_websocket_client` 1.8.0. | These are supported, inspectable direct dependencies; custom WebSocket/TLS code and a server framework are unnecessary. |
| DEC-026 | Hosting provider, public hostname, deployment, DNS, and any cost-incurring action require a later separate decision and approval. | Building and local testing do not authorize external deployment. |
| DEC-027 | Wi-Fi SSID/password, WSS URI, and bearer token exist only in ignored local configuration; there is no provisioning UI or tracked value. | Network settings remain operator-owned and secrets remain outside Git and evidence. |
| DEC-028 | The deployed device verifies server TLS with the ESP certificate bundle and authenticates with one bearer token. Mutual TLS, device registry, accounts, and token lifecycle infrastructure are excluded. | This is the smallest bounded authenticated demo path. |
| DEC-029 | The complete M3 application protocol is the fixed, privacy-safe JSON offer and accepted/declined messages in the M3 decision record, each a complete UTF-8 text frame no larger than 256 bytes. | Fixed bounded messages avoid private task text and generalized protocol machinery. |
| DEC-030 | M3 handles one offer per boot with no reconnect loop, result acknowledgement, persistence, retry, outbox, post-terminal wake, real task data, or backend integration. | The milestone proves one cloud/device round trip only. |
| DEC-031 | If WSS is lost after the offer is admitted but before a decision, the candidate becomes terminal `EXPIRED`, the device renders dark, sends no decision, and stops without requeue, reconnect, retry, or dialogue. | The frozen synthetic-interruption path must requeue under `FSM-007`; using the already-defined `EXPIRED` state is the smallest coherent terminal network-loss path. |

## Selected initial approach

Start from Waveshare's official minimal ESP-IDF LVGL 9 example pinned in
`docs/upstream.md`. Use the official managed BSP, a pure event-driven domain
state machine, a snapshot-derived LVGL presentation, and synthetic monotonic
timers. M1/M2 keep networking absent. M3 adds only one bounded Wi-Fi/WSS adapter
and one tiny synthetic endpoint; sensors beyond touch, audio, application
storage, real data, and external fulfillment remain absent.

For milestone one, “dark” means a solid-black AMOLED presentation with no
visible follow-up UI. Panel sleep and power-consumption claims are deferred.

## Milestone-one and milestone-two scope boundary

### In scope

- One offline synthetic candidate on only the ESP32-S3-Touch-AMOLED-1.75C.
- One ephemeral card with fixed, non-private copy.
- The complete domain state vocabulary and the milestone-one transitions.
- A deliberate double-tap recognizer, timeout, interruption/requeue behavior,
  local fulfillment, and dark-screen timing.
- A pure state-machine seam, event boundary, LVGL owner, and meaningful tests.
- ESP-IDF compilation with the selected official component versions.

### Out of scope

- WebSocket, HTTP, backend/cloud writes, a response outbox, or any network work.
- Real task data, Notion, Wi-Fi provisioning, credentials, authentication, OTA,
  or operator network configuration.
- Continuous or always-on audio, transcription, extraction, or real microphone
  input.
- Real IMU idle detection; call, DND, driving, or message inputs.
- Bluetooth, A2DP, launchers, feeds, badges, settings, history, navigation, or
  multi-turn dialogue.
- Hardware flashing, erasing, repartitioning, panel-power optimization, and
  physical-board verification during implementation.

## Approved decision table

| Decision | Approved choice | Rationale |
| --- | --- | --- |
| DEC-001 | The card is ephemeral; there is no home surface around it. | The prototype must leave quickly and cannot become a launcher or feed. |
| DEC-002 | A synthetic candidate goes `DRAFT → READY`, then becomes `OFFERED` three seconds after UI startup. | Provides a deterministic, repeatable presentation path. |
| DEC-003 | The only card copy is “3 open loops today” and “Double-tap to seal”. | Fixed text avoids private data and makes visual acceptance stable. |
| DEC-004 | `OFFERED` accepts only two distinct tap releases 50–500 ms apart; single, bounced, stale, and out-of-state taps do nothing. | Makes “valid double-tap” measurable and protects one-decision semantics. |
| DEC-005 | Acceptance passes through `ACCEPTED`, completes locally as `FULFILLED`, shows “Sealed” for 0.8–1.2 seconds, then goes dark. | Demonstrates the one-bit success path without implying external fulfillment. |
| DEC-006 | Twenty seconds without acceptance produces `DECLINED` and a dark screen with no dialogue. | Ignore is the only negative response. |
| DEC-007 | A synthetic interruption passes through `ABORTED`, returns the same candidate to `READY`, clears gesture/timer state, and rearms the three-second offer. | Interruption changes timing, not candidate disposition. |
| DEC-008 | While `OFFERED`, the presentation carries a keep-awake invariant and no ordinary auto-dark may win. | The full response window must remain visible. |
| DEC-009 | The domain reducer has no LVGL, BSP, FreeRTOS, Wi-Fi, or concrete timer dependency; callbacks only enqueue events. | Makes behavior testable and keeps UI/concurrency ownership explicit. |
| DEC-010 | Monotonic timestamps plus an offer-generation token resolve timing races and stale events. | Prevents old taps/timers from deciding a later offer. |
| DEC-011 | “Dark” is visually black in milestone one, not a claim that the AMOLED is electrically off. | Keeps power management outside this slice and evidence honest. |
| DEC-012 | Build and host/test evidence may reach `Implemented / Unverified`; only separately approved physical observation can reach `Verified`. | Compilation cannot prove device behavior. |
| DEC-013 | Prefer deleting or reducing code over abstractions, indirection, generalized machinery, or speculative flexibility. Retain complexity only when a current requirement cannot be met more directly. | This is a demo; smaller code is easier to inspect, test, and trust. |

## Implementation invariants

- The visible UI is a projection of a state snapshot, never a second source of
  truth.
- Only the serialized domain owner decides candidate transitions.
- A callback may emit an event but may not mutate the domain or LVGL directly.
- An offer generation can resolve at most once.
- Taps outside the currently visible `OFFERED` generation are discarded and
  cannot prime a later offer.
- `FULFILLED` means only that the device-local synthetic interaction completed;
  it never proves result delivery, acknowledgement, or backend fulfillment.
- Fixed synthetic copy is the only task-like text that may be shown or logged.
- No milestone-one code path performs network or destructive device work.
- Simplicity starts from deletion. Every layer, queue, timer mechanism, or
  reusable abstraction must earn its place against a current requirement and a
  smaller direct alternative.

## Unresolved later-milestone decisions

These are deliberately unapproved and must not be inferred during an earlier
milestone or M3 implementation:

- broader power, battery, charging, sleep, and wake policy beyond the approved
  milestone-two terminal brightness-off experiment;
- real QMI8658 interruption/idle semantics;
- real ES7210 audio capture and privacy controls;
- real task sources, persistence, fulfillment, or integrations;
- production Wi-Fi provisioning, endpoint hosting/deployment, DNS, device
  identity beyond the bounded bearer token, credential rotation, and OTA;
- reconnect, multiple offers per boot, result acknowledgement, persistence,
  retry, outbox, post-terminal wake, and real backend/task integration;
- how `DRAFT` or `EXPIRED` are driven beyond the bounded M3 connection-loss
  rule;
- production gesture tuning, accessibility, localization, and visual polish.

## Approved milestone-two electrical-dark decisions

These decisions were explicitly approved on 2026-08-12. Their normative form
is in `docs/spec.md`; `docs/handoffs/m2-decision-draft.md` retains the approval
record.

| Decision | Approved choice | Reason |
| --- | --- | --- |
| DEC-014 | Preserve the milestone-one journey and state machine exactly; milestone two changes only the terminal display-output action. | Power behavior does not belong in the domain model. |
| DEC-015 | Operationally, “electrical dark” means zero visible output plus a repeatable reduction in externally measured board-input power relative to milestone-one black-only operation. | A command name or black pixels cannot prove lower power. |
| DEC-016 | After a resolved outcome has rendered black, make one call to the managed BSP 3.0.0 public `bsp_display_backlight_off()` function. | It is the smallest supported experiment and avoids owning the panel stack. |
| DEC-017 | Do not import AXP2101 donor code, write PMU rails or charger registers, capture private handles, replace the managed BSP, rebuild display initialization, or add LVGL-adapter/MCU sleep machinery. | The display shares a board rail, and each alternative broadens risk and complexity beyond this demo slice. |
| DEC-018 | The device does not wake within the application after terminal electrical dark; reset or power cycle starts a new run. | A wake policy would create a separate milestone. |
| DEC-019 | Accept the slice only if an external meter shows the proposed repeatable reduction. If it does not, report `Blocked` and return for a new product decision without adding fallback mechanisms. | Failure of the minimal hypothesis is evidence, not permission to overengineer. |
| DEC-020 | Keep failure behavior direct: remain visually black, emit at most one non-private diagnostic, and do not retry. | A manager, retry loop, or recovery state has no current user value. |

## Milestone sequence

1. **Bootstrap — governance:** isolate the repository, freeze milestone-one
   decisions, record upstream, and prepare the manual handoff.
2. **Milestone one — offline seal card:** import the minimal official baseline,
   implement and test the synthetic vertical slice, build it, and independently
   review it. Its qualitative board journey has been exercised; exact physical
   timing and gesture boundaries remain uninstrumented.
3. **Milestone two — terminal electrical dark:** test one public managed-BSP
   brightness-off action after resolution and require external power evidence.
   This is the only authorized implementation slice after milestone one.
4. **Milestone three — one WSS cloud offer:** build a new tiny endpoint and
   connect the wearable over WSS for one bounded synthetic offer/result journey.
   The contract is approved; implementation, deployment, and physical network
   verification remain separate gates.
5. **Later milestones — unapproved:** broader power/battery, motion, audio,
   real data/integrations, always-on wake, production provisioning, and OTA may
   be proposed one bounded decision set at a time.

## Acceptance conditions

Milestone one is ready for implementation review when:

- the exact visible journey and timing meet `UI-*`, `FSM-*`, and `TIM-*` in the
  spec;
- pure domain tests cover the successful, timeout, interruption, invalid-tap,
  duplicate-event, and stale-generation paths;
- ESP-IDF 6.0.2 builds using the selected managed versions;
- no forbidden scope, private material, generated local configuration, or
  firmware artifacts enter the review diff; and
- status remains honest about the absence of flash and physical-board evidence.

Milestone two is ready for independent review when:

- every milestone-one behavior and existing host test remains intact;
- the only behavioral delta is the direct terminal brightness-off request in
  the existing UI-owned render path;
- a clean ESP-IDF build and repository inspection show no excluded power,
  sleep, wake, PMU, BSP, or measurement machinery; and
- status remains `Implemented / Unverified` until separately approved physical
  presentation and external power measurements are actually observed.

Milestone three is ready for independent review when:

- one exact authenticated WSS offer replaces the automatic startup candidate,
  then the existing card, gesture, timeout, confirmation, and terminal behavior
  remain intact;
- accepted or declined is attempted exactly once on the same connection, while
  admitted-offer disconnect becomes terminal `EXPIRED` without a decision;
- the endpoint and firmware use only the exact bounded protocol and direct
  dependencies approved in DEC-022–DEC-031;
- host, endpoint, and clean ESP-IDF checks pass with no credentials, private
  endpoints, generated local configuration, deployment, or avoidable mechanism;
  and
- status remains `Implemented / Unverified` until deployment and a separately
  approved physical WSS run are actually observed.
