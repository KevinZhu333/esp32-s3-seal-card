# Milestone-three WSS cloud-offer decision draft

**Status:** Approved and promoted

**Date:** 2026-08-12

This record contains the user's approved M3 package and the smallest complete
cloud-to-device demo. It is not an implementation prompt and grants no
network-setting, credential, deployment, flash, commit, or push authority. A
pre-promotion consistency check found one connection-loss conflict; the user
approved the `EXPIRED` correction as `DEC-031` on 2026-08-12, and the coherent
normative contract is now in `docs/spec.md`.

## Approved direction

| Decision | Status | Meaning |
| --- | --- | --- |
| DEC-022 — transport | Approved | The device/cloud application transport for M3 is WSS (`wss://`). Plain WebSocket, HTTP polling, MQTT, BLE, and USB are not the M3 card transport. |
| DEC-023 — endpoint | Approved | A new cloud endpoint must be built. The forbidden project's receiver is not reused, copied, imported, inspected for implementation, or deployed. |

ESP-IDF 6.0.2 does not contain a WebSocket client in its local framework tree.
The selected firmware dependency is therefore Espressif's official managed
`espressif/esp_websocket_client` **1.8.0**, whose manifest supports ESP-IDF
`>=5.0` and whose license is Apache-2.0. The selected endpoint runtime is
Node.js **24** with direct `ws` **8.21.0**, exactly locked; `ws` declares Node
`>=10` and uses the MIT license. The inspection environment was Node.js
24.16.0. No dependency is added by this decision record.

## Approved bounded M3 contract

The approved slice proves one end-to-end journey and nothing more:

1. The device boots and joins one operator-owned Wi-Fi network using values
   supplied only through ignored local build configuration.
2. The device establishes one server-authenticated `wss://` connection to a
   configured endpoint using the ESP certificate bundle and an application
   bearer token supplied through ignored local configuration.
3. A newly built demo endpoint sends one bounded, privacy-safe synthetic offer
   after the device connection is ready.
4. The network adapter validates the complete bounded message and emits a
   generic candidate-ready event. The state machine remains independent of
   Wi-Fi, WSS, JSON, TLS, and the cloud runtime.
5. The existing three-second offer delay, fixed card, double-tap, timeout,
   confirmation, and terminal-dark behavior remain unchanged.
6. The device sends exactly one `accepted` or `declined` result for the fixed
   offer ID while the same WSS connection is open. `ABORTED` remains a
   local timing outcome and is not a cloud decision.
7. After a result, the endpoint records only the fixed offer ID and outcome in
   process memory/log output, the connection closes, and the device remains
   terminal dark until reset or power cycle.

This is intentionally one offer per boot. It does not add a post-terminal wake
path or claim an always-connected wearable. That later product behavior would
need a separate power, reconnect, wake, and lifecycle decision.

## Approved endpoint boundary

- Keep the tiny demo endpoint in this repository under `cloud/` so one review
  covers both ends of the protocol and no second repository/workflow is needed.
- Permit the manually opened Sol Extra High implementor to own only the
  approved files under `cloud/` in addition to the assigned firmware slice.
  This requires an orchestrator governance update before implementation because
  the current role text authorizes firmware only.
- Use one small server process and one direct WebSocket library. Do not add a
  database, queue, ORM, account system, dashboard, admin UI, device registry,
  generic message bus, generated SDK, microservice split, or cloud-provider
  abstraction.
- The endpoint automatically emits one fixed synthetic offer when the device
  connects. No HTTP trigger, task integration, or producer UI is required for
  this milestone.
- Build and host are separate gates. Endpoint implementation and local tests do
  not authorize creating a cloud account, changing DNS, deploying, publishing
  secrets, or incurring cost.

## Approved protocol

Use UTF-8 JSON text frames no larger than 256 bytes. The server sends exactly:

```json
{"type":"offer","offer_id":"demo-1","open_loops":3}
```

The firmware derives the existing fixed visible copy locally. The server never
sends private task text. The device sends one of:

```json
{"type":"decision","offer_id":"demo-1","outcome":"accepted"}
```

```json
{"type":"decision","offer_id":"demo-1","outcome":"declined"}
```

Unknown types, fields with the wrong type, oversized/incomplete frames, reused
offer IDs, and text-bearing task fields are rejected without reaching LVGL or
the domain reducer. Logs contain only fixed event names, bounded opaque IDs,
outcomes, and non-secret errors; they never contain Wi-Fi credentials, bearer
tokens, endpoint secrets, or task text.

## Approved failure boundary

- Before an offer: connection failure leaves the screen dark and reports one
  bounded non-secret error. The run stops; no reconnect framework is added.
- After admission but before a decision, connection loss emits a generic
  candidate-expired event. `READY` or `OFFERED` moves to the already-defined
  terminal `EXPIRED` state, renders dark, sends no decision, and stops without
  requeue, reconnect, retry, or dialogue. It does not use the synthetic
  interruption path because `FSM-007` requires that path to requeue.
- During result send: failure is reported honestly as an unsent result. There
  is no persistence, acknowledgement protocol, retry queue, or outbox in M3.
- Network callbacks parse/bound data and enqueue events only. They never call
  LVGL or mutate domain state. LVGL/touch callbacks never perform network work.

## Approved verification boundary

- Host tests cover message validation/encoding and the unchanged state-machine
  behavior without mocking the whole ESP-IDF network stack.
- Cloud tests start the real endpoint on loopback `ws://` and verify bearer
  authorization, one offer, accepted/declined receipt, rejection of invalid
  messages, and absence of persistence/history. Public TLS/WSS remains a later
  deployment and physical-verification gate.
- A clean ESP-IDF 6.0.2 build pins the official managed WebSocket client and
  preserves the existing Waveshare/LVGL versions.
- Deployment and device networking require later action-specific approval.
  Only an authorized physical run against the deployed endpoint can verify
  Wi-Fi association, TLS trust, WSS exchange, visible presentation, and the
  returned outcome.

## Approval record

On 2026-08-12 the user approved the following as one package:

1. Endpoint code lives in this repository under `cloud/`, and the bounded M3
   implementor role expands to those files.
2. Endpoint runtime/library selection is delegated to the orchestrator after a
   smallest-supported-option inspection; no provider abstraction is allowed.
3. Deployment provider and public hostname are chosen later, with separate
   external-action approval.
4. Wi-Fi SSID/password, WSS URI, and bearer token use ignored local
   configuration only; there is no provisioning UI, tracked default, or logged
   secret.
5. Server-authenticated TLS uses the ESP certificate bundle plus one bearer
   token; mutual TLS and a device registry are out of scope.
6. The exact bounded JSON messages above are the entire M3 protocol.
7. M3 is one offer per boot, no reconnect loop, no result acknowledgement,
   persistence, retry, outbox, post-terminal wake, real task data, or backend
   integration.

The consistency correction was separately approved:

8. `DEC-031`: after offer admission and before a decision, WSS loss moves
   `READY` or `OFFERED` to terminal `EXPIRED`, renders dark, sends no decision,
   and stops without using interruption/requeue or reconnecting.

These decisions are promoted into `docs/spec.md`. Promotion authorizes the
manual implementation prompt only; endpoint deployment, local credentials,
operator network use, hardware action, commit, and push remain separate gates.
