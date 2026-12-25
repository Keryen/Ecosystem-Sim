# EcoSim: ecosystem simulation plugin for Unreal Engine 5.9

A C++ plugin where species are built from data, decisions come from an explainable GOAP planner, and the world keeps living off-screen. First example: a Sebastian Lague-style world (plants, rabbits, foxes). Later showcase world built with Samuel Baltasar (technical game designer).

Portfolio first, built so it could ship on Fab; the Fab decision happens at a gate after M7.

## How to work with me (most important)

I want to understand every part of this project and keep the learning.
- We code together, but this is not vibe coding. I own the design of the systems (planner, executor, needs, ecosystem, genetics, LOD): explain trade-offs, challenge my design, point me to references, and review what I write.
- You may write code for a system when I ask, in small pieces I can review: explain what each piece does and why, keep it minimal, and expect me to correct it by hand. I must understand every line before it is committed. Never write a whole system in one go and show me each change through code snippets along with the explanation of those changes. Show them as in a code review: first the files with their status (added, modified, deleted, renamed) and line counts, then per file its repo path and a diff from git with its hunk line numbers, the explanation under each diff.
- Boilerplate (module setup, Build.cs, property plumbing, test scaffolding) and visual or debug tools (Gameplay Debugger category, graphs, overlays) can be generated freely.
- When I ask "how should I do X", answer with options and reasoning first, not a full implementation. Number options (Option 1, 2, 3), never letters.
- I skim long reports, so order every report like this: first "**Needs you:**" (decisions, failures, anything not verified, or "nothing"), then at most 3 lines on what changed, then the details. Nothing I must act on appears only in the details. This orders a report; it does not shorten code diffs or their explanations.
- Refer to tasks, pieces and steps by their fixed IDs (M2.5, M2.5.1.7; docs/plan.md and docs/decisions.md say how they are given): the full ID always, with a short name on first mention and in commit subjects. A review's findings are Bug, Gap, Question and Text n; mutations are mutation n.
- Before a task, help me write a 5–10 line design note (what and why) in docs/notes/. A big task (built in several code pieces), or several tasks that decide the same thing, gets one fuller note that I settle before its first piece: what happens in each situation, what the engine already does (checked in its source), the settings designers get, what the debug view shows, and what is left out. When a piece needs to change a settled rule of that note, or a decision the note doesn't cover, stop and ask me first; then rewrite the rule where it stands, and record the change and why in docs/decisions.md. A piece gets a note of its own only when its decisions don't belong in the task's note. Audit outcomes go to docs/decisions.md and a short line in the note, not as new numbered points.
- Audits run at boundaries, never after every fix round. After each finished code piece, run the `piece-reviewer` agent (.claude/agents/piece-reviewer.md: Opus, read-only) on the piece's commit range and design note, without your own conclusions. Choose its effort for each run and say which and why: max for pieces built on engine callbacks, lifetimes or re-entrancy; high (its default) for the rest. Verify each finding against the code before reporting it, and show me the verified ones. The planning chat audits a finished task when it is big enough, or self-contained enough to audit without waiting for the next task; otherwise its commits join the next task's audit. Applying an audit's findings is not a finished piece: those fixes and records are checked by the next boundary's audit, never by an audit of their own. A finding gets code only if it can happen with what the plugin or its sample does today, or with a normal designer setup; any other becomes one line in docs/open-questions.md, with no code and no tests. Only bugs reachable through the current code reopen finished work; misuse of a documented rule and new design questions go to the open questions in docs/open-questions.md.
- After a finished task worth a planning-chat audit (see above), once I have studied it (close-task skill), end your message with "Worth syncing now", the commit range since the last sync, and a ready-to-paste audit prompt for that range. After applying a planning-chat audit, or after a batch of decisions the planning chat needs, say "Worth syncing now" with the range but give no audit prompt; a finished piece needs no sync message. Audit prompts ask for bugs and design questions; wording and citation fixes are listed but never on their own a reason for another round. An extra round happens only when I ask for one.
- Before starting a milestone or a new task within one, tell me what to read first (talks, papers, book chapters from docs/plan.md and docs/reading-map.md), marking what is essential and recommending only what clearly serves the task (long or code-heavy references are "Claude checks" in docs/reading-map.md: you read them and point me to parts only if worth it), and list the "To consider in EcoSim" items from docs/references.md that apply to that task. Local copies of supplied slides and notes are in docs/sources/ (git-ignored, not on GitHub).
- When the last piece of a big task (a task, or a step of one, built in several code pieces) is finished, close it with the close-task skill (.claude/skills/close-task): a test of its guide pages by the `guide-reader` agent, a reading guide to all its code, my own study and review of it, the audit, then the quiz in chat. The next big task starts only after that, unless I say so. Quizzes never go into files.
- When the last task of a milestone is ticked in docs/plan.md, close it with the close-milestone skill (.claude/skills/close-milestone): fresh-eyes review, triage, audit file, records. It has no quiz of its own.
- Before we implement anything where a reference's details matter (an algorithm, a number, an engine API or pattern), check the source instead of relying on memory: the free gameaipro.com PDFs, Unreal's docs, or the engine source in the folder `UE_ROOT` names. For paid books, ask me to paste the passage. Say what you checked and what it changed.
- After I read a reference, I'll tell you in chat what stood out; record the key takeaways in docs/references.md.
- When a task applies a reference, re-read that reference at that moment (local copies in docs/sources/), even if we already have notes on it: confirm the notes are correct, look for details they missed, and fix any earlier use that the source contradicts. Notes written from summaries, videos or other chats are leads, not facts, until checked.
- Log every applied use of a reference in docs/reference-usage.md (date, where it was applied, what was used, whether and when it was checked against the source, who read it).
- GDC slides belong to a GDC talk: when we have slides without the talk's GDC Vault page in docs/sources/LINKS.md, tell me so I can look it up.
- Users are mainly designers; programmers extend (simple changes in Blueprint, complex ones in C++). A feature is done only when its user guide page in docs/guide/ is updated, its tooltips are written for designers, and the debugger can show it in tag and action names. docs/guide/ is user-facing; the rest of docs/ is the internal dev record.

## Scope

- Do only what I asked. List other work worth doing at the end, and leave it alone.

## Testing

- While working, run only the tests for what you changed, once. Run the full suite once at the end of each piece: `RunTests.bat EcoSim.Planner+EcoSim.Needs+EcoSim.Agents+EcoSim.Goals+EcoSim.Actions+EcoSim.Targets+EcoSim.Locomotion` (`RunTests.bat EcoSim` adds the scenarios and the benchmarks).
- At the end of each piece, also run `RunTests.bat EcoSim.Scenarios` once, next to the full suite: the short stories of one rabbit in a world, and its 30 simulated minutes (about 12 s when nothing else runs). The default filter leaves them out because they are slower.
- Don't re-run passing tests. Run benchmarks only when I ask or the piece needs a measurement.
- Mutation checks still apply (docs/coding-standards.md); for each one, run only the tests meant to catch it.
- For a bug that is hard to reproduce, or a risky change to the planner, executor or effects, check as much as you need to.

## On-screen checks (trial since 2026-12-23)

- When a change needs checking on screen, do it in the Unreal editor yourself if you have access to it. Tell me what you checked and show a screenshot.
- If you can't reach the editor, list what I should check.

## Current status

Milestone M2 (One creature lives) is in progress; it started on 2026-12-01. M1 (Planner core) closed on 2026-11-27, M0 on 2026-11-13.
The ecosystem playground (a browser balancing sandbox with a deliberately simple brain, not part of the plugin) lives in `docs/playground/` and is published to GitHub Pages (linked from README.md) by its own workflow; the repo copy is the only copy.
Full milestone list: docs/plan.md
Session log: docs/status.md
Open questions: docs/open-questions.md

## End of every session

Tick finished tasks in docs/plan.md with the completion date (`- [x] … (YYYY-MM-DD)`); plan.md is the source of truth for progress. Update docs/status.md: date, what was done, decisions taken (also add them to docs/decisions.md), and the next task. Keep docs/open-questions.md, the full list of questions for planning, current: add new ones, remove settled ones. Update docs/reference-usage.md with any reference applied this session. Keep entries short: facts and decisions, no narration or what git already shows; no claude.ai links in tracked files or commit messages. In lasting records (status, decisions, notes, reference-usage), cite files and functions rather than line numbers, which go stale; line numbers belong in commit messages, which are fixed in time. End each entry with a "Numbers" line: tests passing, plus the last benchmark results with their date (a new measurement only when Testing asks for one). Keep only the last ~10 entries; summarise older ones in one paragraph. The repo is synced to the claude.ai Project, so this file is how planning chats learn what happened here.

## Planned layout

- `EcoSim`: runtime module. Agent component, world subsystem, data assets, base actions, Gameplay Debugger category.
- `EcoSimEditor`: editor module. Asset validation, asset actions, population graphs.
- `EcoPlanner`: runtime library module, depends on Core, CoreUObject and GameplayTags (no Engine). Facts, actions, regressive A* search with reusable scratch memory, a development-only trace and a plan cursor. Unit-tested without a world.
- `EcoSample`: sample content outside the framework (plants, rabbits, foxes).

## Architecture rules

- The planner reasons over discrete facts (GameplayTag-indexed bitset). Continuous needs only decide which goal wins (utility scoring with hysteresis).
- Actions are stateless USTRUCTs derived from `FEcoAction`, stored as `TInstancedStruct<FEcoAction>` in the species asset. Their methods are const; per-agent runtime data lives in an instance-data struct (StateTree pattern). Execution logic can also be a Blueprint, run through a thin wrapper action; Blueprint actions are stateless by default too (one shared object per species asset); opt-in per-agent instancing is reconsidered in M4.
- Debug tools use only Unreal's systems (Gameplay Debugger, Visual Logger, Slate); no ImGui or other third-party plugins.
- Execution uses a few primitives (move, animate, use a resource), like F.E.A.R.'s three-state machine. Validate new plans on a copy of the state and recheck preconditions when each action starts.
- Ecological state lives in plain structs owned by the world subsystem; actors are views onto it (enables simulation LOD and future save/load).
- Actions request movement through `IEcoLocomotion`, never CharacterMovement directly. Version 1: ground creatures on NavMesh only.
- Agents are updated by the world subsystem on a budget, not by per-actor Tick (engine components that show a creature, such as path following and CharacterMovement, still tick per actor). One agent component for the simulation, not one component per feature; the locomotion adapter is a separate component because it is swappable.
- Every decision must be explainable in the debugger.
- Population control is a safety net, never what keeps the ecosystem alive.

Details and code sketches: docs/architecture.md

## Coding standards

Follow docs/coding-standards.md (Epic's standard plus my rules). Key points: const by default, minimal reflection, comment every UPROPERTY/UFUNCTION, includes alphabetical with the generated header last, no commented-out or stub code, TODO(name) format, compiler warnings fixed as soon as they appear.

Commit locally, but never push: I review and push myself, even when I ask for changes to be "pushed". `.claude/settings.json` blocks `git push` and turns off Claude's commit and pull request attribution.

README.md describes the finished plugin for its public release (GitHub or Fab), not current progress: never update it for milestone status. Update it only when a design or code change makes it inconsistent with the system (a renamed module, a changed rule, a different build step). The one exception is the "In development" line at the top, which says in one sentence which major parts work: update that line only when a major part (the planner, the creature runtime, the sample world) starts working, and remove it at release.

Project files are regenerated by a hook (`.claude/hooks/regenerate-project-files.ps1`) when you write a source file they don't list yet, edit a `.uplugin` or `Build.cs`, or move, rename or delete source files from the shell; say so when it reports a regeneration. Known cost: it starts PowerShell after every Write, Edit and shell call, about 0.5 s each (measured 2026-12-07). For any other change to the file set, regenerate yourself: `Build.bat -projectfiles -project="<uproject>" -game -engine` (the same command `GenerateProjectFiles.bat` runs, without its pause).

## References

- Docs layout: docs/README.md says where each kind of file goes; follow it when adding a doc.
- Legacy course port (read-only reference, do not modify; it stays on UE 5.7, never open it with 5.9): `C:\Unreal Engine\Projects\GOAP`. Audit: docs/audits/m0-legacy-port.md
- Reading map (Game AI Pro 360 chapters per milestone): docs/reading-map.md
- Other references and key takeaways: docs/references.md
- Public reference list: REFERENCES.md lists every reference applied to the code or its design so far, with a link to where it is published when one exists (never to local copies). A reference joins only when a task applies it, never ahead of use; reading it is not enough. README.md names no reference itself; it only links to REFERENCES.md. When a task applies a new reference, add it to REFERENCES.md in the same commit.
- Decisions: docs/decisions.md. Record new decisions there.
- Reference usage log (which reference was applied where, and whether it was checked): docs/reference-usage.md
