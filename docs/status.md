# Session log

Newest first. Keep the last ~10 entries, each short: what was done (with commits), decisions, open questions, next task, numbers. The newest entry holds the full list of open questions; older entries are summarised at the bottom.

## 2026-12-08 (Planning-chat audit of 2c096d5..3f23a08)

**Done**
- Findings checked against the code; all five held:
  - B1: LoopInsideRemovalIsSkipped counted a once-per-session ensure; now only swallowed (0c480bc).
  - D1 became point 41: an action call outside a hold that removed its own creature freed state still in use. The store now never frees a creature mid-call: it logs a warning, raises an ensure naming the action, keeps it hidden and frees it at the next hold; `EcoPlanExecution.h` says to call `Tick`, `UpdatePlan` and `Abort` inside a hold (02a5d9d, 1678868, f72cb0f).
  - D2: clones made before 3f23a08 keep CRLF files. Reproduced on a temporary clone (119 files); a one-time refresh on a clean tree fixes it, leaving only the .bat files CRLF.
  - T1: removing a creature added in the same hold returns true, then false (0c480bc).
  - T2: a creature added from a removal nested in the loop appears only when the loop ends (0c480bc).
- Text fixes (cc34687): subsystem `AddAgent`, `RemoveAgent` and `FindAgent` comments; End not guaranteed at world end or after a direct store removal; "hold" wording in the store; decisions.md header and the point 37 change line; point 13 marked amended; the line-ending comments checked against the 5.8 source (`LINE_TERMINATOR` is CRLF on Windows for .ini and JSON writers) and VS Code (EditorConfig needs the extension).
- Warnings (b153433): every ensure on a path that can repeat also logs a warning; adding a creature warns about an empty action entry, an action costing 0 or less and a goal driven by a missing need; an action failing without a reason is named. Each warning has a test; StartingFactsInOneGroupAreReported no longer counts an ensure. Designer guide updated.
- Every piece test-first with hand mutations, all caught, except the warnings, written before their tests and then mutated one by one.

**Decisions** (also in decisions.md): point 41; LF line endings (3f23a08); the one-time refresh for old clones; warnings beside ensures that can repeat.

**For Samuel** (once, in a clone made before 3f23a08, in Git Bash): check `git status --porcelain` prints nothing (`reset --hard` discards local edits), then run `git rm --cached -r -q .` and `git reset --hard`.

**Open questions** (for planning; the full list)
- M2 executor: a creature that removes itself still finishes its update that frame, so a plan chosen then never runs, after one planner search (point 34). A goal that failed once waits the full Discouragement Seconds before interrupting an open-ended fallback such as a wander (point 30, revisit with locomotion); the same holds back an emergency goal such as Flee (point 32, revisit with M5 alertness and M6 fleeing). Once the world check is wired, a goal's no-plan record must expire (point 31). Any future caller that runs actions outside the loop (debug abort, M8 catch-up) must hold store changes (point 37; point 41 turns a miss into a warning and a delayed free).
- Tests: an unexpected warning does not fail a test, so a warning that fires too often goes unnoticed. Turn log warnings into test errors, so every test must expect its warnings?
- Context-costs task: costs computed by the caller before the search (lean), whether `IEcoWorldCheck` is still needed, plan candidates (architecture.md conflicts with plan.md's two sentences: one candidate per resource, candidates as roots of one search), float equality in cost ties, a species-like benchmark with dominance pruning, what the world check receives.
- Facts: budget of 64 per species, set in each species' first design note; freezing the registry once groups exist; an exclusive group declared before its facts silently drops them.
- Later milestones: what stabilises the ecosystem, given the playground needed refuges and hunger-slowed mating (M5/M7); goal selection mode and a per-creature spread (M6); a compiled planning domain with private search internals (M4); genes blend or pick (M5); M5 alertness stored or derived; M7 reproducibility scope; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps; brief non-goals (save/load, multiplayer).
- Closed: point 41 (D1) and the old-clone line endings (D2).

**Next task**
- M2 executor piece 5: the debug view shows the plan, the running action, `LastPlanFailure`, each goal's `PlanStatus` and goals skipped for unchanged facts. Then piece 6, the programmer guide for C++ actions: `Abort`, removal from inside an action, `Context.Simulation`, End does not run when the world ends, keep handles rather than `FindAgent` pointers between calls (a pointer dies at the next Add or when the loop or removal ends), weak references to actors, executor calls only inside a hold, and what each log warning means. Then tick the executor task.

**Numbers**: 196 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 61 agents (14 store, 21 planning, 16 update, 3 subsystem, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 35 actions (30 execution, 5 action). Benchmark not re-run (planner unchanged): 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-08 (Planning-chat audit of b90be0b..2c096d5)

**Done**
- Findings checked against the code; all four held:
  - B1 became point 37: store changes are held until the outermost loop or removal ends (`FEcoAgentStore::HoldChanges`, `HoldDepth`), so an End adding a creature outside the loop can't move the slots under the executor.
  - D3 is fixed by the same change: the self-removal guard is gone, and `ForEach` inside a hold is skipped with an ensure (bb7983d).
  - B2 became point 38: `EcoAgentUpdate::Remove` returns true if the creature was alive when it began. It landed in P3, since removing the guard broke RemovingAgainFromAbortedEnd without it (bb7983d).
  - B3 became point 39: a pending add is cancelled only by a handle with its generation (f1d3f44).
- Decision 4 became point 40. The 5.8 source shows the world ends play for actors before deinitializing subsystems. On the late `BeginDestroy` path the world can be null too, so `EndPlay` now checks it (283f10d).
- Decision 5: the M4 species task stops reporting per-creature definitions to GC once they are shared.
- P2 (c2be7e3): tests for paths already correct (self-removal ends as aborted with no effect, an abort from the End of a failed action, nested removals, a goal switch giving End its subsystem).
- P6 (d842482): comments on the hold rule; CLAUDE.md names only the folder `UE_ROOT` points to.
- Every piece test-first with hand mutations, all caught. T4's outside-the-loop case has no clean mutation of its own; T1 pins that path.

**Decisions** (also in decisions.md): points 37-40, with the API `HoldChanges(Body)` and the private `AreChangesHeld()`.

**Numbers**: 189 tests passing.

## 2026-12-08 (M2 executor: pieces 3 and 4; docs trim)

**Done**
- Piece 3a (f67ddfe): a group's parent tag is never a member of its own group; a plan naming an out-of-range action fails (MissingAction).
- Piece 3b-i (ec7eab5): `EcoPlanExecution::Abort` ends the running action as aborted and drops the plan without a failure; asked for during the creature's own Start, Tick or End, it waits until the call returns, and End never runs twice.
- Piece 3b-ii (808cb0a, point 34): `EcoAgentUpdate::Remove` aborts, then removes; a creature removed mid-loop is no longer found, counted or visited.
- Piece 4a (0cd3a99, point 35): `AddReferencedObjects` reports every creature's need definitions, actions and running action data.
- Piece 4b (77c6d80, point 36): `FEcoActionContext::Simulation` is the subsystem running the creature; `FEcoAgentState::Handle` holds the creature's handle.
- `EngineAssociation` is "5.8" (5659cc3).
- Every piece test-first, with hand mutations all caught.
- Docs: no claude.ai links in tracked files or commit messages; status.md and decisions.md trimmed.

**Decisions** (also in decisions.md)
- Points 34-36; GC references reported in code, not through UPROPERTY; `EngineAssociation` "5.8"; no claude.ai links and short dev-record entries.

**Numbers**: 182 tests passing.

## 2026-12-08 (audits and points 30-33)

**Done**
- Planning-chat audit of f30929e..9663244: no bugs; comments, a test and goals.md clarified (764d39e).
- Point 30: a recently failed goal can take a free creature but not interrupt a running plan (`FEcoGoalMemory::IsDiscouraged`); fixes a fox that never drank.
- Planning-chat audit of 9663244..0e90b52: no bugs. Point 31 (f4a83f0): a goal without a plan is remembered with its facts and skipped until they change. Point 32: an emergency goal held back after one failure is accepted for M2. Point 33 (8c64c75): a running plan is dropped only when its goal is met or a better goal has a plan. Tooltip fix (6b7f455).
- Build scripts and the project-file hook read the engine folder from `UE_ROOT`.

**Decisions**: points 30-33; NeedNotRelieved warning once per action and need in M4; `UE_ROOT`.

**Numbers**: 166 tests passing.

## 2026-12-07 (M2 executor: points 22-29 and the subsystem wiring)

**Done**
- Points 22-27, test-first: satisfied-fact ids cached at Build (742396a); NeedNotRelieved failure (16c2c1e); NoPlan falls through goals scoring above 0, budget exhaustion treated as NoPlan, `PlanStatus` per goal (3d6d1a3); a running plan kept unless a higher goal has a plan (f30929e).
- Planning-chat audit of 69b2f12..f30929e: no bugs; fixes (163f602). Point 26 amended: `LastPlanFailure` record (cd7545e). Point 28: a failed goal waits one re-score interval (af4a55b). Point 29: re-search cost measured in M8.
- Piece 2c, subsystem wiring (b079012): `EcoAgentUpdate::Tick` runs one creature per frame; one shared `FEcoPlanScratch`.

**Decisions**: points 22-29.

**Numbers**: 162 tests passing.

## 2026-12-07 (playground and tooling)

**Done**
- Piece 1 (bf9be83): satisfied facts turn false at their threshold; a met goal scores 0. New Actions guide page.
- Planning-chat audit of b506625..d29fb81 settled (points 20-21); benchmark re-run, no regression.
- Project settings deny `git push` and attribution; the project-file hook (52dc992).
- Playground added to `docs/playground/` (767b46b) and published on GitHub Pages by its own workflow (4fa2f51); README links it.
- Close-milestone skill (4d88180). Unreal MCP considered and deferred to the M6 graybox task (docs/notes/tooling-unreal-mcp.md).
- Playground polish and an Impeccable audit (audit 15/20, critique 26/40): settings restore, accessibility, chart contrast, carcass counts per species, link previews and shareable setup links. Impeccable's hooks removed from user settings. No plugin code changed.

**Decisions**: push and attribution blocked by settings; the playground on GitHub Pages (supersedes the 2026-12-04 tracker-tab decision); README links the playground; the hook's cost accepted.

**Numbers**: 147 tests passing.

## Earlier sessions (summary)

2026-12-04 to 2026-12-06: the plan executor built in reviewed pieces: the `FEcoAction` contract and Wait action, `FEcoAgentPlanning` turning a creature's actions and goals into planner data, `FEcoRunningPlan`, and `EcoPlanExecution::Tick` (f9ef029). A planning-chat audit settled points 14-19 (unknown ids, exclusive groups as parent tags, starting facts, satisfied facts with a threshold so goal facts become false again). The first fresh-eyes review (M1, docs/audits/m1-fresh-review.md) found two real bugs, fixed: RunTests.bat reporting success on a crash, and a negative budget crashing the editor. Renames to the `FEcoPlan…`/`…Definition` naming rule; README gained the "In development" line; REFERENCES.md lists only applied references. A naive playground first lived as a tracker tab and showed populations collapse without refuges. Last numbers: 140 tests; 20 actions 1.20e+06 plans per second.

2026-12-03: M2 needs, goal selection and the minimal debug view. Needs are subsystem-owned deficits from 0 to 1, evaluated when read, with one urgency curve (docs/notes/m2-needs.md). Goals score urgency × weight with inertia and fading discouragement, re-scored on a staggered timer (docs/notes/m2-goal-selection.md). The "EcoSim" Gameplay Debugger category shows needs and goal scores. The executor design note (docs/notes/m2-executor.md) and `FEcoPlanCursor`. User guide skeleton with Needs and Goals pages. References read for needs and the executor: Graham, Lewis, Ghallab et al., Jacopin's analytics talk, Côté, Anguelov, Ramsey, Subnautica 2. Last numbers: 104 tests.

2026-12-01 to 2026-12-02: M2 started with the action contract (docs/notes/m2-action-contract.md): true and false preconditions and effects, exclusive groups, the nullable `IEcoWorldCheck` asked only for flagged actions, costs of 0 or less unusable. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-26 to 2026-11-30: M1 finished and closed with its quiz (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). Regressive A* (docs/notes/m1-regressive-search.md), reusable scratch, a development-only trace, the benchmark and a 200-domain oracle test. Designers became the main users, with a user guide from M2. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-13 to 2026-11-25: M0 closed; M1 tasks 1-3 (RunTests.bat, fact registry, world state, type headers); README rewritten for plugin users with references in REFERENCES.md; CLAUDE.md gained the working agreement (small reviewed pieces, never push, re-read references when applied, the quiz, the Numbers line). Many talks and papers reviewed, takeaways in docs/references.md and the reading map. Lesson: sync the claude.ai Project before asking a planning chat for whole files, or it works from an old copy.

2026-10-28 to 2026-11-04: plugin skeleton (EcoSim, EcoPlanner, EcoSimEditor on `FDefaultModuleImpl`), Git with LFS, the M0 audit, docs/brief.md and design notes; genetics joined the core plan; C++ core with a thin Blueprint wrapper; Unreal's debug tools only.
