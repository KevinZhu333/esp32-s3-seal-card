# Project governance

This repository is the standalone firmware project for the
ESP32-S3-Touch-AMOLED-1.75C. It is isolated from
`/Users/starspulse/myProject3` and from
`https://github.com/KevinZhu333/Demo_UD_ESP32_S3_Touch_AMOLED_1.75C.git`.
That project may be inspected read-only only when the orchestrator explicitly
needs its governance pattern. Never copy its code, BSP, identifiers,
architecture, configuration, secrets, generated data, or evidence.

## Authority and change flow

Authority is ordered as follows:

1. `docs/idea.md` stages and approves product decisions.
2. `docs/spec.md` is the stable, testable product contract.
3. `docs/design.md` describes architecture and actual implementation status.
4. Implementation must satisfy the current spec.
5. This file controls how work is performed but cannot redefine requirements.

If `docs/idea.md` and `docs/spec.md` disagree, pause implementation and report
the conflict to the orchestrator. Changed behavior is approved in
`docs/idea.md`, promoted into `docs/spec.md`, designed in `docs/design.md`, and
only then implemented. Assign stable IDs to normative requirements and
acceptance conditions. Trace every behavioral change and test to the applicable
IDs.

Work on one concrete vertical slice at a time. Support only the
ESP32-S3-Touch-AMOLED-1.75C. Make the smallest direct change that satisfies the
approved slice, and preserve unrelated work.

Demo simplicity is a foundational invariant. Prefer deleting or reducing code
over adding abstraction, indirection, generalized infrastructure, or speculative
extensibility. Every nontrivial layer, queue, timer mechanism, or reusable
framework must be necessary for a current requirement and simpler than the
direct alternative. Avoidable complexity is a contract defect, not a style
preference.

## Roles

- The Sol Ultra orchestrator owns product interpretation, requirements,
  milestone boundaries, handoff prompts, review adjudication, verification
  claims, and approved Git operations. It may edit governance and documentation
  but must not implement feature firmware or tests.
- The manually opened Sol Extra High implementor owns only the assigned firmware
  slice, its build configuration, tests, truthful implementation-specific
  updates to `docs/design.md`, and its result handoff. For M3 only, when the
  orchestrator's prompt explicitly authorizes it, that same bounded slice may
  include the synthetic endpoint files under `cloud/` and their local tests.
  This is not authority to deploy, host, create cloud resources, change DNS, or
  incur cost. The implementor must not edit this file, `docs/idea.md`, or
  `docs/spec.md`; broaden or weaken the contract; commit; push; create a pull
  request; alter remotes; or flash/erase hardware. A specification problem is
  reported to the orchestrator, not repaired by changing the contract.
- Gemini in Antigravity is a manually invoked, independent, read-only reviewer.
  Its repository rules are in `GEMINI.md`. It does not decide whether a finding
  is accepted.

No role may imply that a manual handoff happened merely because a prompt was
prepared.

## Architecture and safety invariants

- Keep all LVGL calls inside the owning UI context. Hardware, timer, input, and
  network callbacks emit events rather than directly changing UI state.
- Never perform network work in an LVGL or touch callback.
- Network, host, router, SSID, DHCP/static-IP, and access-point settings are
  operator-owned. Never change them without action-specific approval.
- Building and loopback-testing endpoint code never authorizes deployment,
  public hosting, DNS changes, cloud-account changes, or publication of a
  credential or private endpoint.
- Never flash, erase, repartition, or perform another destructive device action
  without explicit approval.
- Keep credentials, tokens, private endpoints, generated `sdkconfig` values,
  and authentication state out of tracked files, logs, screenshots, tests, and
  review packets.
- Use only the official upstream recorded in `docs/upstream.md` as the firmware
  foundation. Do not import from the forbidden project.

## Evidence and reporting

Distinguish inspection, compilation, simulation, and physical-board evidence.
A successful build does not verify display, touch, IMU, audio, networking,
timing, or physical interaction.

Every implementation handoff reports requirement IDs, files changed, checks
run, checks not run, and remaining gaps. Use only these honest status labels:

- **Required** — approved work not yet implemented.
- **Partial / Unverified** — incomplete implementation or incomplete evidence.
- **Implemented / Unverified** — implementation and non-hardware checks exist,
  but required physical evidence does not.
- **Verified** — the applicable acceptance evidence was actually observed.
- **Blocked** — work cannot proceed without a decision, authority, dependency,
  or environment change.

## Source control

Implementors and reviewers may not commit or push. Only the orchestrator may
propose a commit or push, and only after explicit user approval, except for the
single bootstrap commit separately authorized at project creation. Never
force-push.

Every push must target only `KevinZhu333/esp32-s3-seal-card`. The only permitted
`origin` is:

`https://github.com/KevinZhu333/esp32-s3-seal-card.git`
