# Sol XHigh correction prompt — M3 transport boundary, keepalive, and queue delivery

You are the manually opened Sol Extra High implementor for one bounded
correction cycle in the standalone ESP32-S3-Touch-AMOLED-1.75C seal-card
repository. Use model `gpt-5.6-sol` with reasoning shown as **Extra High**.

The Sol Ultra orchestrator remains the decision maker. The user manually
carried this prompt to you. Implement only the accepted corrections below and
stop with a structured handoff. Do not commit, push, create a PR, deploy,
connect to hardware, select or open a serial port, flash, erase, repartition,
change operator network settings, use real credentials, or invoke Gemini.

Demo simplicity is a foundational contract rule under `P-005`. Prefer deleting
or reducing code. Do not add a framework, generalized protocol, connection
manager, task, queue, timer, retry, reconnect, acknowledgement, persistence,
mock platform, or speculative abstraction.

## 1. Verify the exact repository boundary before writing

Run and inspect:

```sh
pwd -P
git rev-parse --show-toplevel
git branch --show-current
git rev-parse HEAD
git remote -v
git status --short --branch
git diff --cached --name-status
git diff --name-status
git diff --stat
git diff
git ls-files --others --exclude-standard
git status --short --ignored
```

Require all of the following:

- path and top level `/Users/starspulse/myProject4`;
- branch `codex/m3-wss-cloud-offer`;
- `HEAD` `fcd3e122579a6a18066fbc009fb3e62c246c1437`;
- the only `origin` is
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git` for fetch and push;
- empty index; and
- no use of `/Users/starspulse/myProject3` or its forbidden remote.

The expected candidate before this correction contains these tracked changes:

- `.gitignore`, `AGENTS.md`, `CMakeLists.txt`, `README.md`, and
  `dependencies.lock`;
- `docs/idea.md`, `docs/spec.md`, `docs/design.md`, and `docs/upstream.md`;
- `docs/handoffs/gemini-review-prompt.md`,
  `docs/handoffs/implementation-result.md`, and this implementor prompt;
- `docs/reviews/review-adjudication.md`;
- `main/CMakeLists.txt`, `main/idf_component.yml`, `main/main.c`,
  `main/seal_controller.c`, `main/seal_controller.h`, `main/seal_domain.c`, and
  `main/seal_domain.h`;
- deleted `main/seal_runtime.h`;
- `sdkconfig.defaults`; and
- `tests/CMakeLists.txt` and `tests/test_seal.c`.

The expected untracked files are:

- `cloud/package.json`, `cloud/package-lock.json`, `cloud/server.js`, and
  `cloud/server.test.js`;
- `docs/handoffs/m3-decision-draft.md`; and
- `main/Kconfig.projbuild`, `main/seal_protocol.c`, and
  `main/seal_protocol.h`.

Expected ignored local outputs are `build/`, `managed_components/`, generated
`sdkconfig`, and `cloud/node_modules/`. None may be newly tracked. Stop and
report a boundary problem before writing if path, branch, base, remote, index,
or candidate differs. Preserve every unrelated change.

## 2. Read the active contract and adjudication completely

Read completely before editing:

- `AGENTS.md` and `GEMINI.md`;
- `docs/idea.md`, `docs/spec.md`, `docs/design.md`, `docs/upstream.md`, and
  `docs/workflow.md`;
- `docs/handoffs/m3-decision-draft.md`;
- `docs/handoffs/implementation-result.md`;
- `docs/reviews/review-adjudication.md`, especially
  “Milestone-three implementation review — cycle one”;
- every current file under `main/`, `tests/`, and `cloud/`; and
- the exact selected managed WebSocket client source and public header under
  `managed_components/espressif__esp_websocket_client/`.

The accepted correction surface is `O-M3-001`–`O-M3-004`, affecting `P-003`,
`P-005`, `FSM-008`, `FSM-012`, `TIM-002`, `ARCH-002`, `NET-005`, `NET-006`,
`MSG-003`, `VER-012`, `VER-013`, and `AC-M3-05`. Requirements and decisions are
already approved; do not edit `AGENTS.md`, `docs/idea.md`, `docs/spec.md`,
`docs/upstream.md`, `docs/workflow.md`, either decision draft,
`docs/reviews/review-adjudication.md`, or the Gemini prompt. If the contract is
internally inconsistent or a correction needs broader behavior, stop and
report it instead of changing the contract.

## 3. Reproduce the source-level keepalive defect before correcting it

Confirm from the exact resolved sources, without modifying managed or installed
files:

1. `esp_websocket_client` 1.8.0 converts a zero `ping_interval_sec` to its
   ten-second default and sends PING while connected.
2. `ws` 8.21.0 defaults `autoPong` to true and replies to that PING.
3. The managed client dispatches the received PONG as
   `WEBSOCKET_EVENT_DATA` before its own PONG handling clears the wait state.
4. The current application sends the PONG opcode through offer admission, then
   treats rejection as terminal and can expire an unresolved admitted offer.

Record concise file/line evidence in the handoff. Do not change keepalive
settings or endpoint auto-pong behavior to hide the defect.

## 4. Implement only the four accepted corrections

### 4.1 O-M3-001 — separate control frames from application frames

Make the smallest direct change in the existing WebSocket callback:

- classify WebSocket control opcodes before exact offer admission;
- PING and PONG must not enter offer admission, emit an application/domain
  event, terminate transport, change UI state, or change a result;
- allow the managed client to perform its built-in control-frame handling;
- a CLOSE frame must rely on or join the existing clean connection-loss path
  without a second outcome or duplicate expiry; and
- do not disable PING/PONG, stretch the interval, add a heartbeat layer, or
  include a private managed-component header merely to obtain constants. Use
  existing public definitions if actually public; otherwise use the smallest
  clear local named constants.

### 4.2 O-M3-002 — reject application data without inventing disconnect

Preserve exact, one-off offer admission while separating rejection from actual
connection loss:

- before admission, malformed, binary, fragmented/incomplete, oversized, or
  unequal application data terminates the M3 run dark with the existing single
  bounded non-secret diagnostic;
- that pre-admission input must not invoke the domain reducer or LVGL. A small
  existing-owner wake signal is allowed if needed to stop transport, but do not
  add another task, queue, or generalized event system;
- after the exact offer is admitted, every later application frame—including a
  repeated exact offer—is rejected/ignored at the boundary. It must not admit a
  second candidate, become `CANDIDATE_EXPIRED`, mutate UI/domain state, or
  alter/send a result;
- a later real disconnect still follows `NET-006` and expires only an admitted,
  unresolved `READY` or `OFFERED` candidate; and
- keep the fixed allocation-free byte comparison. Do not add JSON parsing or a
  protocol state machine.

### 4.3 O-M3-003 — do not lose the only critical network signals

Keep callbacks zero-wait and use the existing queue/serialized owner:

- if the sole `NETWORK_READY` enqueue fails, terminate the pre-admission M3 run
  through the existing bounded terminal path rather than leaving
  `websocket_start_signaled` latched in a silent `DRAFT`;
- an expiry generation may suppress duplicates only after its expiry event has
  actually been accepted by the queue. If a callback or owner enqueue fails,
  roll back/release that reservation so the existing owner reconciliation can
  try again as queue space is drained;
- preserve at most one successfully queued expiry per generation and harmless
  stale-generation behavior;
- verify the candidate-ready enqueue-failure path stops dark without admitting
  a visible candidate, and that a full-queue disconnect from `READY` or
  `OFFERED` cannot continue to offer/decline/send; and
- do not use a blocking callback send, allocate another queue, add a task/timer,
  or build reliable-delivery infrastructure.

Prefer simplifying or accurately renaming the existing post-event expiry helper
over adding another helper/flag. Reuse `terminal`, the existing generation
marker, and the existing controller-owner loop.

### 4.4 O-M3-004 — make architecture and evidence internally truthful

Update only `docs/design.md` and
`docs/handoffs/implementation-result.md` for implementation truth:

- reconcile the stale top-level statement/diagram claiming the production
  synthetic interruption seam is retained with the actual M3 deletion. Preserve
  the frozen controller interruption behavior and tests; do not restore the
  runtime seam;
- delete the duplicated single-tap test-matrix bullet;
- state that host tests exercise the production reducer/controller/protocol,
  while platform callback, queue, WSS, and result-send behavior is supported by
  source inspection plus ESP-IDF compilation—not host execution; and
- describe the correction, exact line delta, checks, and remaining deployment/
  physical gaps without upgrading M3 above `Implemented / Unverified`.

Do not edit product decisions or acceptance requirements. Do not change the
Node endpoint, dependencies, manifests, lockfiles, Kconfig, partitions,
`sdkconfig.defaults`, domain behavior, visible card, gesture/timing behavior,
M2 brightness behavior, or cloud feature set unless you stop first and prove a
direct accepted finding cannot otherwise be corrected.

## 5. Focused verification

Use only installed dependencies and toolchains. Do not install anything.

1. Inspect the correction diff and reduce it. Report production/test line delta
   specifically for this correction. No platform mock or extracted framework is
   authorized merely to obtain host coverage.
2. Preserve and run the strict production-source host suite from a fresh
   temporary directory:

   ```sh
   m3_fix_host="$(mktemp -d /private/tmp/seal-card-m3-fix-host.XXXXXX)"
   cmake -S tests -B "$m3_fix_host" -DCMAKE_BUILD_TYPE=Debug
   cmake --build "$m3_fix_host" --clean-first --parallel
   ctest --test-dir "$m3_fix_host" --output-on-failure
   ```

3. Run the same suite under ASan/UBSan from another fresh directory:

   ```sh
   m3_fix_san="$(mktemp -d /private/tmp/seal-card-m3-fix-san.XXXXXX)"
   cmake -S tests -B "$m3_fix_san" -DCMAKE_BUILD_TYPE=Debug \
     '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
     '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
   cmake --build "$m3_fix_san" --clean-first --parallel
   ctest --test-dir "$m3_fix_san" --output-on-failure
   ```

4. Rerun the unchanged endpoint suite with the exact installed Node.js 24
   runtime:

   ```sh
   cd /Users/starspulse/myProject4/cloud
   env PATH=/Users/starspulse/.nvm/versions/node/v24.16.0/bin:/usr/bin:/bin node --version
   env PATH=/Users/starspulse/.nvm/versions/node/v24.16.0/bin:/usr/bin:/bin npm test
   ```

   Bind loopback only. Do not contact or deploy a public endpoint.
5. Run a fresh clean out-of-tree ESP-IDF 6.0.2 build with all four M3 generated
   configuration values empty. Confirm exact BSP 3.0.0, LVGL 9.5.0, managed
   WebSocket client 1.8.0, Wi-Fi, certificate-bundle, and corrected application
   linkage. Do not print generated configuration values. Compilation is not
   transport or hardware proof.
6. Inspect the final callback path against the resolved managed client and
   `ws` sources. Demonstrate by control-flow reasoning that the default PONG is
   ignored by application admission, a post-admission repeat cannot expire the
   candidate, and a failed expiry enqueue remains eligible for owner retry.
7. Run `git diff --check`. For every untracked text file run
   `git diff --no-index --check /dev/null FILE`; exit 1 with no diagnostic is
   the expected clean-new-file result.
8. Inspect complete tracked, untracked, and ignored state for credentials,
   private endpoints, generated `sdkconfig`, certificates/keys, build products,
   `node_modules`, forbidden-project material, dependency drift, and excluded
   deployment/retry/persistence mechanisms. Report categories and paths only;
   never print secret-like values.
9. Recheck path, branch, `HEAD`, origin, empty index, complete status, and diff.
   Do not stage anything.

## 6. Structured return

Replace `docs/handoffs/implementation-result.md` with a concise correction
handoff containing:

- **Implemented / Unverified** outcome;
- `O-M3-001`–`O-M3-004` and applicable contract IDs;
- exact files and correction-only line delta, including deletions;
- the keepalive reproduction and corrected control/data behavior;
- exact queue-failure/reservation semantics;
- tests/build/source inspection/hygiene results;
- checks not run and deployment/physical gaps, with `AC-M3-05` still Required;
- final path, branch, base, permitted origin, empty-index status, and complete
  dirty-tree list; and
- confirmation that nothing was staged, committed, pushed, deployed, flashed,
  or run against hardware.

Do not imply that this manual handoff has already occurred. Stop with the
structured handoff for the user to carry back to the Sol Ultra orchestrator.
