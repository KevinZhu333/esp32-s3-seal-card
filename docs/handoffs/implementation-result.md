# M3 transport-boundary correction result

## Outcome

**Implemented / Unverified.** The bounded correction for `O-M3-001` through
`O-M3-004` is implemented. It affects `P-003`, `P-005`, `FSM-008`, `FSM-012`,
`TIM-002`, `ARCH-002`, `NET-005`, `NET-006`, `MSG-003`, `VER-012`, `VER-013`,
and `AC-M3-05`. Strict and sanitizer host suites, the unchanged Node.js 24
loopback suite, and a fresh ESP-IDF 6.0.2 build pass. Platform behavior has
source-inspection and compilation evidence only; `AC-M3-05` remains
**Required**.

## Correction

- `O-M3-001`: `main/main.c` now classifies public WebSocket control opcodes
  before application admission. PING and PONG return without an application,
  domain, UI, result, or terminal side effect. CLOSE enters the existing
  connection-loss path; the terminal gate prevents duplicate expiry/outcome.
  Keepalive and endpoint auto-pong settings are unchanged.
- `O-M3-002`: pre-admission malformed, binary, fragmented/incomplete,
  oversized, or unequal application data stops the run terminal and dark via
  an owner wake, without reducer or LVGL input. After the exact offer is
  admitted, every later application frame, including a repeated exact offer,
  is ignored at the boundary. A real later disconnect still expires only an
  admitted unresolved `READY` or `OFFERED` candidate.
- `O-M3-003`: a failed sole `NETWORK_READY` enqueue releases its start-signal
  reservation and marks the run terminal. Callback and owner expiry sends
  reserve the current generation around the zero-wait send and release that
  reservation on failure. The existing owner retries while draining the same
  queue. While terminal expiry is pending for an admitted `READY`/`OFFERED`
  candidate, the owner discards non-current-expiry work, preventing a full-
  queue disconnect from proceeding to offer, decline, or result send. A failed
  candidate-ready enqueue remains dark and terminal. No queue, task, timer,
  retry layer, connection manager, or blocking callback send was added.
- `O-M3-004`: `docs/design.md` now reflects the deleted production synthetic-
  interruption seam while preserving the frozen controller behavior/tests,
  removes the duplicated test-matrix statement, and separates host execution
  of reducer/controller/protocol from source/build evidence for `main/main.c`.

## Keepalive reproduction and corrected boundary

Exact resolved source inspection reproduced the defect before correction:

- `managed_components/espressif__esp_websocket_client/esp_websocket_client.c`
  defines the ten-second default at line 36, maps a zero configured interval
  to that default at lines 462-465, dispatches DATA before control handling at
  lines 1099-1108, clears the pong-wait state after dispatch at lines
  1148-1149, and sends connected-state PING at lines 1282-1312.
- `cloud/node_modules/ws/lib/websocket-server.js` lines 69-71 default
  `autoPong` to true; `cloud/node_modules/ws/lib/websocket.js` lines 1248-1252
  reply to PING with PONG.
- The pre-correction application passed every DATA opcode through exact offer
  admission, so the valid PONG was rejected and could queue candidate expiry
  about ten seconds after connection, roughly seven seconds after the offer
  appeared and before its twenty-second deadline.

The corrected `main/main.c` lines 206-231 classify PING/PONG/CLOSE first and
gate later application data. Lines 251-269 retain allocation-free exact
admission and make admission-enqueue failure terminal without a visible
candidate. Lines 111-147 and 695-721 roll back failed expiry reservations;
lines 803-818 prioritize terminal expiry over already queued non-expiry work.
The public `esp_transport_ws.h` opcodes are used; no managed/private header or
local heartbeat mechanism was added.

## Exact correction files and line delta

Production/test correction delta:

| File | Added | Deleted |
| --- | ---: | ---: |
| `main/main.c` | 91 | 23 |
| Production total | **91** | **23** |
| Tests | **0** | **0** |

Documentation correction delta:

| File | Added | Deleted |
| --- | ---: | ---: |
| `docs/design.md` | 44 | 27 |
| `docs/handoffs/implementation-result.md` | 117 | 128 |

No endpoint, dependency, manifest, lockfile, Kconfig, partition, generated
configuration default, domain/controller/protocol behavior, visible card,
gesture/timing behavior, M2 behavior, or test source changed in this correction.

## Verification

- Strict production-source host suite: fresh
  `/private/tmp/seal-card-m3-fix-host.lddrQC`; configure, clean build, and
  CTest passed 1/1. It compiles/runs production reducer, controller, and
  protocol only, not `main/main.c`.
- ASan/UBSan suite: fresh `/private/tmp/seal-card-m3-fix-san.6NjcQn`;
  configure, clean build, and CTest passed 1/1 with no sanitizer diagnostic.
- Unchanged endpoint suite: exact Node.js `v24.16.0`; six loopback-only tests
  passed 6/6. The sandbox initially denied loopback listen with `EPERM`; the
  identical command passed with loopback permission. No public endpoint was
  contacted.
- Clean out-of-tree ESP-IDF build: fresh
  `/private/tmp/seal-card-m3-fix-idf.zTpXZt`; ESP-IDF 6.0.2 completed 1819/1819
  steps. The image is `0x15a2a0` bytes with 83% of the smallest app partition
  free. A first sandbox-only attempt was blocked by `psutil` system inspection;
  the fresh permitted rerun passed.
- Non-disclosing configuration inspection confirmed all four M3 generated
  values empty, Wi-Fi NVS storage disabled, and the certificate bundle enabled.
  Build/lock evidence resolves BSP 3.0.0, LVGL 9.5.0, managed WebSocket client
  1.8.0, and `ws` 8.21.0; the linked map contains the corrected callback,
  protocol admission, result send, Wi-Fi, and certificate-bundle paths.
- Final source reasoning confirms a default PONG returns before application
  admission, a post-admission repeat returns before expiry, and any failed
  expiry enqueue releases the marker for owner retry.
- `git diff --check` passed. Each of the eight untracked text files produced
  the expected `git diff --no-index --check` exit 1 with no diagnostic.
- Tracked, untracked, and ignored state was inspected non-disclosingly for
  credentials/private endpoints, generated configuration, certificates/keys,
  build products, `node_modules`, forbidden-project material, dependency drift,
  and excluded deployment/retry/persistence mechanisms. No candidate problem
  was found. Ignored outputs are only `build/`, `managed_components/`,
  `sdkconfig`, and `cloud/node_modules/`.

## Checks not run and remaining gaps

No deployment, public hostname, cloud-account action, TLS hosting, DNS,
firewall/router/access-point or operator-network change, real credential,
device connection, serial-port selection, flash, erase, repartition, monitor,
hardware gesture/timing observation, or physical WSS journey occurred. No
Gemini/Antigravity review occurred.

Therefore M3 remains **Implemented / Unverified**. Platform queue scheduling,
Wi-Fi association, certificate validation, deployed WSS exchange, display,
touch, exact physical timing, and returned hardware outcome are not inferred
from host tests, loopback tests, source inspection, or compilation.
`AC-M3-05` remains **Required**.

## Final repository state

- Path/top level: `/Users/starspulse/myProject4`
- Branch: `codex/m3-wss-cloud-offer`
- Base/HEAD: `fcd3e122579a6a18066fbc009fb3e62c246c1437`
- Only origin, fetch and push:
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git`
- Index: empty; nothing staged
- Complete dirty tree:
  - modified `.gitignore`
  - modified `AGENTS.md`
  - modified `CMakeLists.txt`
  - modified `README.md`
  - modified `dependencies.lock`
  - modified `docs/design.md`
  - modified `docs/handoffs/gemini-review-prompt.md`
  - modified `docs/handoffs/implementation-result.md`
  - modified `docs/handoffs/implementor-prompt.md`
  - modified `docs/idea.md`
  - modified `docs/reviews/review-adjudication.md`
  - modified `docs/spec.md`
  - modified `docs/upstream.md`
  - modified `main/CMakeLists.txt`
  - modified `main/idf_component.yml`
  - modified `main/main.c`
  - modified `main/seal_controller.c`
  - modified `main/seal_controller.h`
  - modified `main/seal_domain.c`
  - modified `main/seal_domain.h`
  - deleted `main/seal_runtime.h`
  - modified `sdkconfig.defaults`
  - modified `tests/CMakeLists.txt`
  - modified `tests/test_seal.c`
  - untracked `cloud/package-lock.json`
  - untracked `cloud/package.json`
  - untracked `cloud/server.js`
  - untracked `cloud/server.test.js`
  - untracked `docs/handoffs/m3-decision-draft.md`
  - untracked `main/Kconfig.projbuild`
  - untracked `main/seal_protocol.c`
  - untracked `main/seal_protocol.h`

Nothing was staged, committed, pushed, deployed, flashed, or run against
hardware. No manual handoff is implied; this correction result is ready for the
user to carry back to the Sol Ultra orchestrator.
