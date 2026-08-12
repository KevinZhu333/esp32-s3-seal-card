# Gemini Antigravity review prompt — M3 correction cycle two

You are the independent, read-only Gemini reviewer for the corrected M3
one-off WSS seal-card candidate open in Antigravity.

The Sol Ultra orchestrator remains the decision maker. The first M3 review
returned no findings, but orchestrator source adjudication identified
`O-M3-001` through `O-M3-004`. A manually opened Sol Extra High task has now
implemented a bounded correction. Review the actual current repository; do not
assume either the prior no-findings result or the correction handoff is right.

Do not edit files, run a formatter that writes, stage, commit, push, create a
PR, change requirements, alter remotes, deploy, create cloud resources, change
DNS or operator network settings, use real credentials, connect to hardware,
open a serial port, flash, erase, or resolve your own findings.

Demo simplicity is a foundational requirement under `P-005`. Prefer deletion
and direct control flow. Do not reward generalized protocol layers, connection
managers, additional tasks/queues/timers, blocking callbacks, retries,
reconnects, acknowledgements, persistence, mocks, or future-proofing. Do not
request more machinery unless a concrete current requirement cannot otherwise
be met.

## 1. Mandatory repository boundary

Run these read-only checks first:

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
git diff --check
```

Require:

- checkout and top level `/Users/starspulse/myProject4`;
- branch `codex/m3-wss-cloud-offer`;
- base/current `HEAD` `fcd3e122579a6a18066fbc009fb3e62c246c1437`;
- only `origin`
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git` for fetch and push;
- empty index; and
- no inspection or use of `/Users/starspulse/myProject3` or its forbidden
  remote.

The expected full candidate is exactly:

- modified `.gitignore`, `AGENTS.md`, `CMakeLists.txt`, `README.md`, and
  `dependencies.lock`;
- modified `docs/design.md`, `docs/idea.md`, `docs/spec.md`, and
  `docs/upstream.md`;
- modified `docs/handoffs/gemini-review-prompt.md`,
  `docs/handoffs/implementation-result.md`, and
  `docs/handoffs/implementor-prompt.md`;
- modified `docs/reviews/review-adjudication.md`;
- modified `main/CMakeLists.txt`, `main/idf_component.yml`, `main/main.c`,
  `main/seal_controller.c`, `main/seal_controller.h`, `main/seal_domain.c`, and
  `main/seal_domain.h`;
- deleted `main/seal_runtime.h`;
- modified `sdkconfig.defaults`;
- modified `tests/CMakeLists.txt` and `tests/test_seal.c`;
- untracked `cloud/package.json`, `cloud/package-lock.json`, `cloud/server.js`,
  and `cloud/server.test.js`;
- untracked `docs/handoffs/m3-decision-draft.md`; and
- untracked `main/Kconfig.projbuild`, `main/seal_protocol.c`, and
  `main/seal_protocol.h`.

Expected ignored local outputs are `build/`, `managed_components/`, generated
`sdkconfig`, and `cloud/node_modules/`; none may be tracked. Stop and report a
review limitation if checkout, branch, base, remote, index, or candidate
differs. Run `git diff --no-index --check /dev/null FILE` for each untracked
text file; exit 1 with no diagnostic is the expected clean-new-file result.
Rerun status at the end and confirm the review changed nothing.

## 2. Sources of truth and complete inspection surface

Read completely:

- `AGENTS.md` and `GEMINI.md`;
- `docs/idea.md`, `docs/spec.md`, `docs/design.md`, `docs/upstream.md`, and
  `docs/workflow.md`;
- `docs/handoffs/m3-decision-draft.md`;
- `docs/handoffs/implementor-prompt.md` and
  `docs/handoffs/implementation-result.md`;
- `docs/reviews/review-adjudication.md`, especially
  “Milestone-three implementation review — cycle one”;
- the complete diff and every untracked file;
- every current candidate file under `main/`, `tests/`, and `cloud/`;
- root/main CMake files, `sdkconfig.defaults`, `main/Kconfig.projbuild`,
  `main/idf_component.yml`, and `dependencies.lock`;
- resolved read-only `esp_websocket_client` 1.8.0 source/header/license under
  `managed_components/espressif__esp_websocket_client/`;
- the public ESP-IDF 6.0.2 `esp_transport_ws.h` used for opcode constants; and
- installed read-only `ws` 8.21.0 manifest/license and its PING auto-PONG path.

The accepted correction IDs are `O-M3-001`–`O-M3-004`. Review them against
`P-003`–`P-005`, `FSM-008`, `FSM-012`, `TIM-002`, `ARCH-001`–`ARCH-006`,
`ARCH-009`–`ARCH-011`, `NET-001`–`NET-008`, `MSG-001`–`MSG-005`,
`CLD-001`–`CLD-006`, `SEC-001`–`SEC-007`, `VER-009`–`VER-013`, and
`AC-M3-01`–`AC-M3-05`. Also verify frozen M1/M2 gesture, timeout,
interruption/requeue, LVGL ownership, privacy, and terminal-brightness behavior.

The correction handoff reports a production-only delta of `+91/-23` in
`main/main.c`, zero test-source changes, and documentation-only changes in
`docs/design.md` and the result handoff. No endpoint, dependency, manifest,
lock, Kconfig, partition, defaults, domain/controller/protocol, card, gesture,
or M2 behavior was intended to change during this correction.

## 3. Independent non-hardware verification

You may run these commands without modifying the checkout. Do not install or
update anything.

### Strict host suite

```sh
m3_c2_host="$(mktemp -d /private/tmp/seal-card-m3-c2-gemini-host.XXXXXX)"
cmake -S tests -B "$m3_c2_host" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$m3_c2_host" --clean-first --parallel
ctest --test-dir "$m3_c2_host" --output-on-failure
"$m3_c2_host/seal_card_tests"
```

### ASan/UBSan host suite

```sh
m3_c2_san="$(mktemp -d /private/tmp/seal-card-m3-c2-gemini-san.XXXXXX)"
cmake -S tests -B "$m3_c2_san" -DCMAKE_BUILD_TYPE=Debug \
  '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
  '-DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined'
cmake --build "$m3_c2_san" --clean-first --parallel
ctest --test-dir "$m3_c2_san" --output-on-failure
```

These suites execute production reducer/controller/protocol code but do not
compile or execute `main/main.c`. Do not infer platform queue/callback behavior
from their result and do not add a mock platform.

### Unchanged Node.js 24 loopback endpoint

```sh
cd /Users/starspulse/myProject4/cloud
env PATH=/Users/starspulse/.nvm/versions/node/v24.16.0/bin:/usr/bin:/bin node --version
env PATH=/Users/starspulse/.nvm/versions/node/v24.16.0/bin:/usr/bin:/bin npm test
```

The test may bind only `127.0.0.1`. Do not run `npm install`, expose a public
port, use a real token, or contact a deployed endpoint.

### Existing current ESP-IDF evidence

The correction's fresh ESP-IDF 6.0.2 output is under
`/private/tmp/seal-card-m3-fix-idf.zTpXZt` if still available. Inspect it
read-only and optionally run its current Ninja target. Do not print generated
configuration values. If absent, report the limitation rather than treating it
as a code defect or changing the checkout.

The Sol Ultra orchestrator independently observed:

- strict host CTest pass and all eight named tests passing;
- ASan/UBSan CTest pass with no diagnostic;
- Node.js 24.16.0 loopback pass, 6/6 tests, after granting loopback bind
  permission (an initial sandbox-only attempt failed with `EPERM`);
- current ESP-IDF artifact check with `seal_card.bin` size `0x15a2a0`, 83% of
  the smallest app partition free, and linked callback, protocol, Wi-Fi, WSS
  send, and certificate-bundle paths;
- all four generated M3 configuration names empty, Wi-Fi NVS disabled, and the
  ESP certificate bundle enabled;
- artifact SHA-256 values:
  - ELF `7ca74729435b12650ac33cec6ab8a344d8f796e03ba9aa267f6f69eb704cde46`;
  - BIN `4a3c8d2b25727a32f743ff26670262b794bfbfde8d2e789482b027a66459f3fe`;
  - MAP `3aa8870af5697fe155983ee0e10433e71ce33515f31812a424b6ecd4e71d18ee`;
- clean tracked/untracked whitespace checks; and
- no tracked generated output, candidate private-key file, implementation
  reference to the forbidden project, or nonempty M3 value in build evidence.

These are compile/test/inspection facts only. They do not prove callback
interleavings, queue saturation behavior, Wi-Fi association, TLS, public WSS,
display/touch, or a returned physical outcome.

## 4. Required correction review questions

Prioritize concrete defects over style. Review at least the following:

1. **Default keepalive path (`O-M3-001`):** Reconfirm from exact resolved
   sources that the managed client sends its default ten-second PING, `ws`
   auto-replies PONG, and the client dispatches control DATA before internal
   handling. Prove that PING and PONG now return without application admission,
   terminal signaling, domain/UI mutation, or result mutation, while built-in
   handling still continues after the callback.
2. **CLOSE semantics:** Trace CLOSE DATA followed by the managed client's clean
   close/CLOSED/DISCONNECTED sequence. Verify exactly one effective admitted,
   pre-decision expiry; no duplicate outcome; no incorrect post-decision state
   replacement; and no need for application reconnect or private API use.
3. **Application-frame boundary (`O-M3-002`):** For null/negative metadata,
   binary, continuation, fragmented, oversized, unequal, and repeated frames,
   distinguish pre-admission from post-admission behavior. Verify a
   pre-admission failure wakes the serialized owner and stops dark without
   invoking the reducer/LVGL, while every post-admission application frame is
   ignored without candidate expiry, a second offer, or result mutation.
4. **Synthetic owner wake:** The terminal helper uses the existing
   `NETWORK_READY` input when no expiry is required. Trace the controller-task
   handling and prove this cannot start WSS after terminal, call the reducer,
   loop, or create another behavior. Assess whether this reuse is the smallest
   direct mechanism, not merely whether it compiles.
5. **Network-ready queue failure (`O-M3-003`):** Exhaust the interleavings around
   `websocket_start_signaled`, its zero-wait send, rollback, a concurrent
   GOT_IP/disconnect, and the owner. Verify the sole failed signal cannot leave
   silent `DRAFT`, later start WSS, or create two starts.
6. **Expiry reservation and rollback:** Exhaust callback success/failure,
   owner success/failure, callback-versus-owner overlap, generation advance,
   stale expiry, and repeated close/error events. Verify the generation marker
   is retained only for a successfully queued current event, released after a
   failed send, and cannot cause duplicate or permanently suppressed expiry.
7. **Full-queue terminal priority:** Analyze the new pre-handle
   `enqueue_pending_expiry` and discard loop with a queue already containing
   offer-due, tap, timeout, interruption, requeue, local-complete, stale, and
   network-ready events. Verify eventual current expiry without reoffer,
   decline, acceptance, send, timer rearm, or starvation. Check whether
   discarding an event can leave controller/timer/gesture state inconsistent
   before expiry is processed.
8. **Disconnect-versus-controller linearization:** Specifically inspect the
   window after `expiry_pending` is read false and before/during
   `seal_controller_handle()`, `record_controller_state()`, effects, and
   `attempt_decision_once()`. A network callback can set terminal concurrently.
   Determine whether an offer-due, pre-decision tap, timeout, or interruption
   can still resolve/requeue/send after a connection loss that occurred before
   `ACCEPTED`/`DECLINED`, contrary to `NET-006`. State the defensible
   linearization point; do not accept an assertion without synchronization or a
   concrete ordering argument.
9. **Terminal-versus-WSS-start race:** Trace GOT_IP/queued NETWORK_READY,
   `start_websocket_once()` setting `websocket_started` before initialization,
   and a concurrent Wi-Fi disconnect or other terminal signal. Also trace a
   later `WEBSOCKET_EVENT_CONNECTED` while `terminal` is already true, given
   that the callback does not mark `websocket_connected` and terminal cleanup
   stops only a marked-connected handle. Determine whether a WSS client can be
   started or remain active after the M3 run is terminal.
10. **Decision/result ordering:** Verify accepted only after local
    `FULFILLED`, declined only after `DECLINED`, effects precede the one send
    attempt, loss before a decision produces expiry/no send, loss after a
    decision cannot replace it, and send failure stays honestly unsent. Include
    close/error callbacks racing the send.
11. **Scope and simplicity:** Scrutinize the correction's `+91/-23` platform
    delta, especially two reservation paths, the fake owner wake, and event
    discard gate. Flag only concrete unnecessary duplication, state, or paths
    for which a smaller direct correction satisfies all current requirements.
    Do not propose a framework or test seam.
12. **Evidence and documentation truth (`O-M3-004`):** Verify the deleted
    production interruption seam is stated consistently while its frozen
    controller path/tests remain; the duplicate test bullet is gone; host
    execution is not conflated with platform source/build inspection; the
    correction-only line delta is credible; and M3 remains
    `Implemented / Unverified` with `AC-M3-05` Required.
13. **M1/M2 preservation:** Confirm card copy, three-second admission-anchored
    offer, twenty-second deadline, gesture boundaries, interruption/requeue,
    one-second confirmation, LVGL ownership, initial/ready brightness, and M2
    resolved brightness-off behavior are unchanged.
14. **Security, dependencies, endpoint, and hygiene:** Confirm exact selected
    versions and licenses, WSS/certificate/bearer rules, empty tracked values,
    one connection/offer/result, unchanged endpoint behavior, no secrets,
    private endpoint, generated configuration, forbidden-project material,
    deployment artifact, or excluded retry/reconnect/persistence mechanism.

Do not treat missing deployment or physical evidence as an implementation
finding when honestly disclosed. Do not request deployment, reconnect,
acknowledgement, retry, persistence, provisioning, mTLS, device registry, a
second offer, real task data, broader wake/power behavior, or a platform mock;
those require new product authority or violate `P-005`.

## 5. Required output

Return exactly these sections:

1. **Review scope and evidence inspected** — commands and files actually read,
   including any limitation.
2. **Findings**, ordered by severity. Every finding must include:
   - severity: **Blocker**, **High**, **Medium**, or **Low**;
   - file and line;
   - requirement or invariant affected;
   - concrete technical explanation;
   - user/device or evidence-integrity impact;
   - evidence or reproduction steps; and
   - smallest recommended correction.
3. **Residual verification gaps** that are correctly disclosed and are not
   findings.
4. **Final result** — either **No actionable findings** or a severity count.

Reject style-only or speculative findings. If no concrete defect exists, say
**No actionable findings**; do not invent one. Do not edit, stage, deploy, or
invoke hardware. At the end, rerun repository status and state that the review
changed nothing.
