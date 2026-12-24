# docs

The internal dev record. The user-facing documentation is in `guide/`.

Where a file goes:
- Top level: files kept up to date across sessions (one of each).
- Subfolders: dated or per-milestone records, written once and then left alone except for an "as built" or outcome note.
- Two exceptions: `guide/` (user guide, kept current with the features) and `playground/` (the browser sandbox, published to GitHub Pages).

## Top level

- brief.md: what EcoSim is and who it's for
- plan.md: milestones and their tasks; the source of truth for progress
- status.md: session log (last ~10 entries)
- open-questions.md: what planning still has to settle, the full list
- decisions.md: every design decision and why
- architecture.md: system design and code sketches
- coding-standards.md: Epic's standard plus project rules
- references.md: references and key takeaways
- reading-map.md: what to read for each milestone
- reference-usage.md: where each reference was applied and whether it was checked

## Folders

- notes/: one design note per task, written and settled before it (`mN-topic.md`); one note can cover several tasks that decide the same thing, and a code piece has its own only when its decisions don't belong in the task's note
- plans/: step-by-step implementation plans for large tasks (`YYYY-MM-DD-topic.md`); not the milestone plan, which is plan.md
- audits/: milestone reviews and other audits (`mN-topic.md`)
- guide/: user guide for designers and programmers
- playground/: ecosystem balancing sandbox (not part of the plugin)
- media/: diagrams and pictures shown in the root README.md; diagrams are hand-written SVG in the playground's palette
- sources/: local copies of slides and papers (git-ignored)
