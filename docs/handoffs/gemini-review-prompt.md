# Gemini Antigravity review prompt — M2 physical-evidence documentation

You are the independent, read-only Gemini reviewer for the standalone
ESP32-S3-Touch-AMOLED-1.75C seal-card repository open in Antigravity.

The Sol Ultra orchestrator remains the decision maker. Do not edit files, run a
formatter that writes, stage, commit, push, create a PR, change requirements,
alter remotes, connect to or reset hardware, open a serial port, flash, erase,
or resolve your own findings. The user will manually carry your complete output
back to the orchestrator. Preparing this prompt does not mean this review has
already occurred.

Demo simplicity is foundational under `P-005`. Do not demand additional
firmware, tests, mocks, logging, or infrastructure for this evidence-only
documentation review unless a concrete current contract defect requires it.

## 1. Repository boundary

Run these read-only checks before review:

```sh
pwd -P
git rev-parse --show-toplevel
git branch --show-current
git rev-parse HEAD
git remote -v
git status --short --branch
git diff --cached --name-status
git diff --stat
git diff
git ls-files --others --exclude-standard
git diff --check
```

Require:

- checkout `/Users/starspulse/myProject4`;
- branch `codex/m2-electrical-dark`;
- `HEAD` `20a699b50304de48b4730f92c603cf9e387f3ab8`;
- only `origin`
  `https://github.com/KevinZhu333/esp32-s3-seal-card.git` for fetch and push;
- empty index; and
- no inspection or use of `/Users/starspulse/myProject3` or its forbidden
  remote.

The expected candidate is:

- modified `docs/design.md`;
- modified `docs/handoffs/gemini-review-prompt.md`;
- modified `docs/handoffs/implementation-result.md`;
- modified `docs/handoffs/implementor-prompt.md`;
- modified `docs/idea.md`;
- modified `docs/reviews/physical-verification.md`;
- modified `docs/reviews/review-adjudication.md`;
- modified `docs/spec.md`;
- modified `docs/upstream.md`;
- modified `main/main.c`; and
- untracked `docs/handoffs/m2-decision-draft.md`.

Stop and report a review limitation if the boundary, remote, branch, index, or
candidate differs. For the untracked text file, `git diff --no-index --check
/dev/null docs/handoffs/m2-decision-draft.md` should exit 1 with no output.
Rerun status at the end and confirm that review changed nothing.

## 2. Review scope and sources

This is the second M2 review. The first independent implementation review found
no actionable findings. This pass reviews the post-review adjudication and
physical-evidence truth only. It must not reopen adjudicated style preferences
or require a firmware correction without a new concrete defect.

Read completely:

- `AGENTS.md` and `GEMINI.md`;
- `docs/idea.md`, `docs/spec.md`, `docs/design.md`, `docs/upstream.md`, and
  `docs/workflow.md`;
- `docs/reviews/review-adjudication.md`;
- `docs/reviews/physical-verification.md`;
- `docs/handoffs/m2-decision-draft.md`;
- `docs/handoffs/implementor-prompt.md` and
  `docs/handoffs/implementation-result.md`;
- the complete diff and every untracked file;
- `main/main.c` and the relevant domain/controller headers only as needed to
  validate documentation claims;
- `dependencies.lock` and `main/idf_component.yml`; and
- the resolved managed BSP brightness functions only as needed to validate the
  public-API and logging claims.

Confirm that `main/main.c` still has only the previously reviewed five added
production lines and that no firmware, test, dependency, configuration, or
build-structure correction was made after the first review. Do not invoke the
board. Rebuilding is unnecessary for this documentation-only pass; if you run
host checks, use a fresh temporary directory and do not modify the checkout.

## 3. Supplied evidence boundary

Treat the following as manually returned evidence to check for attribution,
internal consistency, contract alignment, and overclaiming. You cannot
independently reproduce the physical observations in this read-only review.

### Pre-action and image facts

- The orchestrator reconfirmed the isolated checkout, correct branch and
  remote, empty index, complete diff, one USB serial port, ESP32-S3 revision
  0.2, 8 MB PSRAM, and 32 MB flash.
- The reviewed M2 application binary is 658,272 bytes, identifies as ESP32-S3
  with a 32 MB image setting, embeds project `offline_seal_card`, version
  `20a699b-dirty`, and ESP-IDF 6.0.2, and has SHA-256
  `01373385bb3ca0a1851158dfa09ad4621594833049fe2c26eb13af3e7bbfe159`.
- The installed app first booted as exact M1 version `e046e2c`; the plan
  therefore reused it without a baseline flash.
- The user observed the M1 timeout journey with the battery disconnected and
  one USB power source: initial black, offer, timeout back to black, and no
  unexpected behavior.

### Authorized M2 device action

- The orchestrator application-flashed only the reviewed M2 image at
  `0x10000`.
- The flasher necessarily erased sectors only in the application image range,
  wrote 658,272 bytes, and verified the written-data hash.
- There was no erase-all, bootloader write, partition-table write, NVS/storage
  write, network change, firmware edit, staging, commit, push, PR, or merge.
- M2 boot reported the matching application identity, ESP-IDF 6.0.2, CO5300
  2.1.0, and successful CST9217/LVGL initialization.

### Tool-observed bounded runs

- Every monitored resolved M2 run emitted exactly one managed-BSP `Backlight
  off` information event.
- The success run's terminal-touch interval emitted no second event.
- No application error, panic, unexpected restart, callback-drop report,
  timer/queue failure, or brightness-off failure appeared in the bounded
  windows.

Raw serial logs and unique device identifiers are intentionally excluded from
the repository. Do not require their inclusion merely for review convenience.
Check that the record identifies these statements as tool observations rather
than independent Gemini evidence.

### User-observed M2 behavior

The user reported:

- timeout run: initial black; offer after about three seconds; the full offer
  visible until timeout; complete terminal darkness; no truncation, flash,
  residual frame, flicker, dialogue, restart, or unexpected behavior;
- success run: normal offer; one single tap did nothing; a later double-tap
  showed `Sealed` for about one second; complete terminal darkness; three
  touches on the terminal-dark screen did nothing; no visual anomaly or other
  unexpected behavior;
- reset from terminal dark: initial black, a normally visible offer, later
  timeout back to dark, and no unexpected behavior; and
- full power removal from terminal dark: battery disconnected, only USB power
  removed for five seconds, then the same cable reconnected; initial black and
  a normally visible offer returned with no unexpected behavior.

These observations may support qualitative `AC-M2-03` and restart behavior.
They must not be presented as instrumented timing proof or as a universal proof
that a completed panel flush always precedes the brightness command.

### Electrical-measurement limitation

The user clarified that no inline USB power meter existed. No voltage, current,
energy, 30-second samples, instrument model/accuracy, mean, or percentage
reduction was collected for M1 or M2.

Under `VER-007`, `VER-008`, `AC-M2-04`, and `AC-M2-05`:

- no electrical comparison was performed;
- `AC-M2-04` remains Required and unverified;
- this is unavailable evidence, not a performed comparison below threshold, so
  M2 is not `Blocked` on that basis;
- overall M2 remains `Implemented / Unverified`; and
- brightness zero must not be called electrical dark, panel-off, sleep,
  rail-off, or proven lower power.

## 4. Review questions

Prioritize real defects over wording taste. Determine whether:

1. the adjudication truthfully accepts zero first-review findings and preserves
   the five-line simplicity boundary;
2. the physical record cleanly distinguishes tool evidence, user observation,
   source/build facts, and unperformed measurement;
3. the application-only flash scope is accurate and does not imply that no
   app-range sector erase occurred;
4. `AC-M2-03` is supported at its qualitative boundary without upgrading M1's
   uninstrumented timing/gesture gaps;
5. the LVGL black-before-brightness ordering is described as a source-level
   request order plus successful observation, not guaranteed physical flush
   completion;
6. exactly-once BSP logs, terminal-touch no-op, and reset/full-power restoration
   are attributed no more strongly than the bounded evidence allows;
7. `AC-M2-04` remains unverified with no fabricated arithmetic, uncertainty,
   or electrical claim, and overall M2 status remains
   `Implemented / Unverified` rather than `Verified` or `Blocked`;
8. CO5300 2.1.0 remains consistent with the dependency lock and managed
   manifest;
9. post-review changes are documentation-only and no new firmware/test/config
   correction slipped in; and
10. no secret, credential, endpoint, unique device identifier, generated
    `sdkconfig`, build product, or forbidden-project material entered the
    candidate.

Do not treat the missing power meter as a firmware defect. Do not suggest a
second power mechanism; a later product decision would be required if
measurement eventually disproves the current hypothesis.

## 5. Required output

Return:

1. **Review scope and evidence inspected** — commands and files actually read.
2. **Findings**, ordered by severity. Every finding must include:
   - severity: Blocker, High, Medium, or Low;
   - file and line;
   - requirement or invariant affected;
   - concrete technical explanation;
   - user/device or evidence-integrity impact;
   - evidence or reproduction steps; and
   - smallest recommended correction.
3. **Residual verification gaps** that are correctly disclosed and are not
   findings.
4. **Final result** — either `No actionable findings` or a severity count.

If no concrete defect exists, say **No actionable findings**. Do not invent a
finding to fill the format. Do not edit or stage anything.
