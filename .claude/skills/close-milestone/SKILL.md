---
name: close-milestone
description: Close an EcoSim milestone once its last task is ticked in docs/plan.md, or when Enrique asks to close one. Runs the fresh-eyes review, triage, audit file, records and the milestone quiz in chat, in that order.
---

# Close a milestone

Use when the last task of a milestone (M0–M9) is ticked in `docs/plan.md`, or when Enrique says to close one. Below, "MN" is that milestone. Do the steps in order and stop at each "Wait" for Enrique.

## 1. Check the milestone is really done

- Read the milestone in `docs/plan.md`: every task ticked with a date, and its **Done when** line.
- Say whether the Done when criterion is met, with evidence (test count from `RunTests.bat`, benchmark numbers, a run Enrique saw). If it isn't met, or the evidence is missing, say what's missing and stop here.
- Wait: Enrique confirms the milestone is ready to close.

## 2. Fresh-eyes review

- Note the commit: `git rev-parse --short HEAD`. Uncommitted changes in scope must be committed first (locally; never push), so the review matches a commit.
- Run the `fresh-eyes-reviewer` subagent (`.claude/agents/fresh-eyes-reviewer.md`). Its prompt names only the scope: MN's modules or files, the tests, `RunTests.bat` and `EcoSim.uplugin` where relevant. Pass nothing else: no summary of the milestone, no decisions, no hints about known issues. The point is that it hasn't seen our reasoning.

## 3. Verify every finding

- Check each finding against the code yourself before showing it. Mark each as confirmed, partly right (say which part) or wrong (say why, with the line).
- Don't fix anything yet.

## 4. Triage with Enrique

- Show the verified findings ranked, each with its label from the reviewer (Explained / Decided, but challenged / Still looks wrong) and your suggested triage: fix now, move to a named later task, open question, or drop.
- Wait: Enrique decides each one. His decision is the triage, not your suggestion.
- Fix-now items follow the working agreement in CLAUDE.md: small reviewable pieces, a test that catches the bug (and fails without the fix where possible), Enrique understands every line before it's committed.

## 5. Write the audit file

Create `docs/audits/mN-fresh-review.md` in the format of `docs/audits/m1-fresh-review.md`:

- Title `# MN fresh-eyes review (<milestone name>)`, then one paragraph: date, commit, what the reviewer was given, how many findings were wrong when checked, who triaged and when.
- `## Findings and triage`: a table with `#`, `Finding`, `Label`, `Triage`. Fixed items give the date, what changed and the tests added. Moved items name the task or milestone they moved to.
- `## Open questions from the review`
- `## Kept as strengths`: from the reviewer's closing paragraph.

## 6. Update the records

- `docs/decisions.md`: any decision taken in the triage.
- `docs/plan.md`: findings moved to later tasks are added to those tasks, in the plan's style.
- `docs/reference-usage.md`: references applied while fixing.
- `REFERENCES.md`: when a fix-now item applies a reference not yet listed, add it in the same commit as its `docs/reference-usage.md` row.
- `README.md`'s "In development" line: per CLAUDE.md it changes when a major part starts working (closing M2 is when the creature runtime does). If it no longer says which major parts work, update it in the close commit.
- CLAUDE.md "Current status": MN closed on today's date; the next milestone is in progress only once Enrique starts it.
- `docs/open-questions.md`: questions the triage leaves open are added, and settled ones removed.
- `docs/status.md`: an entry for the close, ending with the Numbers line.
- Commit locally with one message for the close. Never push.

## 7. Milestone quiz, in chat only

- Base it on MN's **Learning goals** in `docs/plan.md` and the decisions taken during MN. Write 6–8 questions, mostly "why" and "what would happen if" rather than recall: trade-offs we chose, a bug the tests catch, how a design rule plays out in a concrete case.
- Ask one question at a time and wait for Enrique's answer.
- Review each answer honestly: what's right, what's missing or wrong, and where in the code or the docs to look. Don't soften a wrong answer.
- End with the two or three ideas that most need revisiting, each with what to re-read.
- The quiz and the answers never go into any file, including status.md.

## 8. Before the next milestone

Point to CLAUDE.md's "Before starting a milestone" rule: the next milestone's essential reading and its "To consider in EcoSim" items. Don't start its first task in the same step.
