---
name: close-task
description: Close a big EcoSim task once its last code piece is finished and reviewed, or when Enrique asks to close, study or be quizzed on one. Gives a reading guide to all of the task's code, waits while Enrique studies and reviews it, applies what comes out, prepares the audit, then runs the quiz in chat.
---

# Close a big task

A big task is a task in `docs/plan.md`, or a step of one, that was built in several code pieces (M2.5.2 is one). A smaller task has no close of its own: it joins the next big task's. Do the steps in order, stop at each "Wait" for Enrique, and don't start the next big task before step 5 is done unless Enrique says so.

## 1. Check the task is really done

- Every piece is committed and reviewed by the `piece-reviewer`, the tests pass, and the guide pages, tooltips and debugger cover the feature.
- List the smaller tasks finished since the last close: they join this one.
- Run the `guide-reader` agent (`.claude/agents/guide-reader.md`) on the guide pages the task changed. Its prompt names the pages and what a reader should be able to do with them, nothing else. Check each finding against the pages and the code, show Enrique the real ones, and fix the pages before the study.
- If something is missing, say what and stop here.

## 2. Reading guide, in chat only

Its purpose is a broad view of the code as it stands now, not a replay of the commits.

- The commit range and the size of the change (files and lines). Name the commits in the range that belong to other work.
- What the task added, in one paragraph, and how a call or a piece of data travels through it from start to end.
- A reading order: files and functions, linked with line numbers, starting from the types and ending with the tests. For each stop, what it is responsible for and which note or decision explains why. Say which files are plumbing and can be skimmed.
- The command that shows the whole change at once: `git diff <start>..<end> -- <paths>`.
- The places where the design had a real alternative, with the note that records it, so Enrique can challenge them.
- Don't list the quiz's questions or hint at them.

## 3. Enrique studies and reviews the code

- Wait: Enrique reads at their own pace, asks questions, and says when they are done.
- Answer from the code and the notes. When a question shows that the code is unclear, suggest the change to the code or its comments, not only the answer.
- Check each remark against the code before agreeing with it. Changes follow the working agreement in CLAUDE.md: small pieces, a test first for a bug, shown as a code review. Enrique's own edits are committed only when Enrique asks.

## 4. Records and audit

- Tick the task in `docs/plan.md`; update `docs/status.md`, `docs/decisions.md` and `docs/open-questions.md` with what the study changed.
- If the task is worth a planning-chat audit (CLAUDE.md), give the sync message and the audit prompt now, so the audit sees the code after Enrique's review.
- Wait: the audit's findings are triaged and applied, or Enrique says to go on without it.

## 5. Quiz, in chat only

- Base it on the task's code and decisions, and on the milestone's **Learning goals** in `docs/plan.md` that the task touches. Write 4–8 questions, as many as the task needs, mostly "why" and "what would happen if" rather than recall: trade-offs we chose, a bug the tests catch, how a design rule plays out in a concrete case.
- Ask one question at a time and wait for Enrique's answer.
- Review each answer honestly: what's right, what's missing or wrong, and where in the code or the docs to look. Don't soften a wrong answer.
- End with the two or three ideas that most need revisiting, each with what to re-read.
- The quiz and the answers never go into any file. `docs/status.md` says only that the task was studied and its quiz done, with the date.

## 6. Before the next task

- While `docs/plan.md` lists earlier tasks whose study and quiz are still due, do the first one now (steps 2, 3 and 5; an audit only if its code changed enough to need one), then remove it from the list.
- Point to CLAUDE.md's "Before starting a milestone or a new task" rule: the next task's essential reading and its "To consider in EcoSim" items. Don't start it in the same step.
