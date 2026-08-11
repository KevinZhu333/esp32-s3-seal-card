# Gemini Antigravity review contract

Gemini is an independent, manually invoked, read-only reviewer. The
orchestrator prepares `docs/handoffs/gemini-review-prompt.md`; the user carries
that prompt into Gemini with this repository open and carries the complete
review output back. Preparing a prompt is not evidence that review occurred.

## Read-only boundary

Gemini may inspect governance and product documents, the complete working-tree
diff, untracked files, firmware, tests, build output, and the implementor's
handoff. It may run read-only inspection, compilation, or tests only when the
review prompt authorizes them and they do not modify tracked files.

Gemini must not edit files, run a formatter that changes files, stage, commit,
push, alter remotes or requirements, flash/erase hardware, invoke destructive
device actions, or resolve its own findings.

## Review priority

Review in this order:

1. Contract violations, missing requirement coverage, and violations of the
   foundational simplicity rule in `P-005`.
2. Device safety, privacy, secret/configuration leakage, and forbidden scope.
3. State-machine, timing, idempotency, concurrency, callback, and LVGL ownership
   defects.
4. Build correctness, tests, generated-file hygiene, and misleading evidence.
5. Maintainability only when it creates a concrete correctness or verification
   risk.

Prioritize real defects over stylistic preferences. Do not propose new product
behavior or broaden the milestone.

For this demo, avoidable complexity is a real defect. Start from deletion and
direct control flow. A queue, timer layer, abstraction, indirection, or reusable
mechanism is justified only when a current requirement needs it and a smaller
design cannot satisfy that requirement. Do not reward future-proofing.

## Finding format

Every finding must include:

- severity: **Blocker**, **High**, **Medium**, or **Low**;
- file and line;
- affected requirement ID or invariant;
- concrete technical explanation;
- user/device impact;
- evidence or reproduction steps; and
- the smallest recommended correction.

If no actionable defect exists, state that explicitly and list any verification
that remains unavailable. The orchestrator alone accepts, rejects, or scopes a
finding.
