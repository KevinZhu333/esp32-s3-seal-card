# Manual implementation and review workflow

This repository uses three roles connected only by the user. The Sol Ultra
orchestrator remains the decision-making center. It does not create, message,
or control another Codex task, and it does not invoke Gemini or Antigravity.

The loop is:

1. The orchestrator approves one bounded slice.
2. The orchestrator writes `docs/handoffs/implementor-prompt.md`.
3. The orchestrator stops and gives the user that prompt.
4. The user manually runs it in a separate Sol Extra High task using model
   `gpt-5.6-sol`, reasoning `xhigh` (shown as Extra High), this same saved local
   project, and the same checkout rather than a separate worktree.
5. The user returns to the orchestrator and reports that implementation
   finished.
6. The orchestrator inspects the actual working tree and evidence rather than
   relying on the implementor summary.
7. The orchestrator writes `docs/handoffs/gemini-review-prompt.md`.
8. The user manually runs it in Gemini in Antigravity with this repository open.
9. The user pastes Gemini's complete output back to the orchestrator.
10. The orchestrator records adjudication in
    `docs/reviews/review-adjudication.md`.
11. If corrections are needed, the orchestrator replaces the implementation
    prompt with a bounded fix prompt.
12. The user manually returns that prompt to the same Sol Extra High task.
13. The cycle repeats.
14. When review and verification are satisfactory, the orchestrator asks the
    user before committing or pushing.

Every slice, implementation prompt, review prompt, and adjudication enforces the
foundational demo rule: prefer deleting or reducing code over abstractions,
indirection, generalized machinery, or future-proofing. Avoidable complexity is
a contract finding under `P-005`.

At each stopping point, the orchestrator returns exactly one clearly labeled,
copyable block with one of these labels:

- `NEXT: SOL XHIGH IMPLEMENTATION PROMPT`
- `NEXT: GEMINI ANTIGRAVITY REVIEW PROMPT`
- `NEXT: USER APPROVAL REQUIRED`

Writing a prompt never means that the user ran it. Implementation and review
remain pending until the user explicitly returns with their results.
