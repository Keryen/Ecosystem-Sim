# Session log

Newest first. Keep the last ~10 entries; older ones are summarised at the bottom.

## 2026-12-08 (M2 executor: pieces 3 and 4)

**Done**
- Piece 3a (f67ddfe): a group's parent tag is never a member of its own group; a plan naming an action index out of range fails (ensure, reason MissingAction) instead of reading past the array.
- Piece 3b-i (ec7eab5): `EcoPlanExecution::Abort` ends the running action as aborted and drops the plan, without recording a failure. Asked for during the creature's own Start, Tick or End, it waits until the call returns (`bInActionCall`, `bAbortDeferred`), the call's result is ignored and End never runs twice; a goal switch whose aborted End removes the creature leaves it with no plan. The first naive version recursed forever (End, Abort, End), which the tests caught.
- Piece 3b-ii (808cb0a, point 34): `EcoAgentUpdate::Remove` aborts the creature's action, then removes it; `RemoveAgent` uses it. A creature removed during the store's loop is flagged in its slot: no longer found, counted or visited, its state kept until the loop ends. Outside the loop, removing a creature again from the End its removal is running is left to the outer removal, so the slot is never freed mid-call.
- Piece 4a (0cd3a99, point 35): the subsystem's `AddReferencedObjects` reports, through the store, every creature's need definitions (a need curve can point to a curve asset, missed by point 15), actions and running action data, including creatures removed or added during the loop. Rule from Enrique: GC references are reported in code; UPROPERTY only for editor, Blueprint or debugging.
- Piece 4b (77c6d80, point 36): `FEcoActionContext::Simulation` is the subsystem running the creature, passed as an explicit last parameter (no default) through the update and executor functions; tests pass `nullptr`. A creature's state holds its handle (`FEcoAgentState::Handle`), written by the store; `FEcoAgentHandle` moved to `EcoAgentHandle.h` and gained a defaulted `==`. The `UpdatePlan` comment, stale since points 31 and 33, was fixed.
- `EngineAssociation` is "5.8" (5659cc3), after the launcher registered this machine's 5.8 install in `LauncherInstalled.dat`, the only place the engine resolves "5.8" from.
- Every piece test-first with hand mutations (5, 6, 6 and 6 for 3b-i to 4b, all caught); the test action gained OnStart, OnTick and OnEnd callbacks, a nested-call check and two object fields for the GC tests.

**Decisions** (also in decisions.md)
- Points 34-36 of docs/notes/m2-executor.md; the GC reporting rule; `EngineAssociation` "5.8".

**Open questions** (for planning)
- A creature that removes itself still finishes its own update that frame, so a re-score due then may install a plan that never runs (point 34); harmless, revisit only if the debugger shows it.
- No test covers the subsystem reaching the End of an action aborted by a goal switch (same `EndAction` path as the tested ones).
- CLAUDE.md and the entry below give the engine path as `C:\Program Files\Epic Games\UE_5.8`; this machine's is `C:\Unreal Engine\UE_5.8`. Both work through `UE_ROOT`; CLAUDE.md could say "the folder `UE_ROOT` names" only.
- Carried over: as in the entry below.

**Next task**
- M2 executor piece 5: the debug view shows the plan, the running action, `LastPlanFailure`, each goal's `PlanStatus` and the goals skipped for unchanged facts. Then piece 6 (programmer guide for C++ actions, including `Abort`, removal from inside an action, `Context.Simulation` and weak references to actors) and tick the executor task.

**Numbers**: 182 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 49 agents (13 store, 19 planning, 8 update, 2 subsystem, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 33 actions (28 execution, 5 action). Benchmark not re-run (planner unchanged): 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-08

**Done**
- Planning-chat audit of f30929e..9663244: no bugs. Fixes (764d39e): `EcoAgentUpdate.h` states that a plan chosen at a re-score starts its first action on the next frame; DrinksAgainWhenThirstReturns asserts that start frame and counts re-scores; a new frame-update test shows an action that fails as it starts is retried at most once per interval; goals.md says a failed goal waits one re-score interval; the previous entry names the carried-over entry.
- Point 30 (Enrique took Claude's lean): a goal that failed less than Discouragement Seconds ago can take over a free creature but cannot interrupt a running plan, and is not searched while a plan runs (`FEcoGoalMemory::IsDiscouraged`). Fixes the audit's starvation case: a Hunt whose Chase fails at every start restarted a 2-second Drink at each re-score, so the fox never drank. Test-first, mutation-checked; GoalWithoutPlanDoesNotInterrupt now turns failures off so it still pins point 27. Goals guide, the two discouragement tooltips, architecture.md and point 29's cost updated.
- Point 22's warning repeats per retry and per creature: logged once per action and need in M4, when actions are shared (note, decisions and the M4 species task in plan.md).
- Planning-chat audit of 9663244..0e90b52: no bugs; three design questions and a text fix, settled with Claude's leans (m2-executor.md points 31-33):
  - Point 31 (f4a83f0): a goal without a plan is not discouraged; `FEcoGoalMemory` remembers the facts its search started from (`RecordNoPlan`, `FindNoPlan`) and `UpdatePlan` skips it until they change, then a plan found can interrupt. Fixes a rabbit walking past food it saw while drinking. Test-first, mutation-checked (restoring the discouragement fails four tests).
  - Point 32: an emergency goal held back after one failure (Flee failing at Start) is accepted for M2; revisit with alertness (M5) or fleeing (M6).
  - Point 33 (8c64c75): a running plan is dropped only when its goal is met or a better goal has a plan, so a Drink that brings thirst to 0 before it ends still succeeds. Test written first and seen failing for the right reason (the Drink was aborted).
  - Point 4 (6b7f455): the Discouragement Seconds tooltip, goals.md and `IsDiscouraged` say failures do not hold a goal back when Failure Discouragement is 1.
- `GenerateProjectFiles.bat`, `RunTests.bat` and the project-file hook read the engine folder from `UE_ROOT` (this machine: `C:\Program Files\Epic Games\UE_5.8`); README's build section and CLAUDE.md's engine-source path follow. The fix branch was merged with master locally; the hook had been failing silently since the old path does not exist here.

**Decisions** (also in decisions.md)
- Point 30, and the NeedNotRelieved warning becoming once per action and need in M4.
- Points 31-33; the build scripts read the engine from `UE_ROOT`.

**Open questions** (for planning)
- When locomotion brings an open-ended fallback (a wander), a goal that failed once waits the full Discouragement Seconds before it can interrupt it (point 30); revisit then.
- Once the world check is wired, a goal's no-plan record must expire (after Discouragement Seconds), since a search then depends on more than facts (point 31).
- The debug view does not show `PlanStatus` yet; a goal skipped because its facts are unchanged shows the remembered NoPlan (M3, or the M2 debug-view piece).
- Carried over: as in the 2026-12-07 entry labelled "M2 executor: points 22-29 and the subsystem wiring".

**Next task**
- M2 executor piece 3: removal and re-entry (End called once when a creature is removed, an abort or goal change from inside an action, the IsValidIndex ensure, a parent tag left out of its own group), with point 30's hold-back kept in mind for aborts from inside an action. Then pieces 4-6 as in the previous entry.

**Numbers**: 166 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 40 agents (11 store, 18 planning, 4 update, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 26 actions (21 execution, 5 action). Benchmark unchanged: 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-07 (M2 executor: points 22-29 and the subsystem wiring)

**Done**
- Decisions before the wiring settled with Enrique and built test-first, each change mutation-checked by hand (m2-executor.md points 22-29):
  - Point 24 (742396a): each need's satisfied-fact id is cached at Build; `UpdateSatisfiedFacts` ensures the needs, their definitions and the ids line up.
  - Point 22 (16c2c1e): an action that succeeds but leaves its need at or above the threshold counts as failed (reason NeedNotRelieved, a warning in the new `LogEcoSim` category); tooltip and Actions guide updated.
  - Points 23, 25, 26 (3d6d1a3): `EcoPlanExecution::UpdatePlan` walks the goal ranking (goals scoring above 0 only), discourages each goal without a plan, treats running out of budget like no plan, and keeps each tried goal's search status in `FEcoGoalScore::PlanStatus` for the debugger.
  - Point 27 (f30929e): at a re-score the running plan is kept unless a goal ranked above it has a plan; a switch or a drop ends the running action with `End(Aborted)`, without discouraging its goal.
- Planning-chat audit of 69b2f12..f30929e: no bugs. Fixes (163f602): the mismatch test no longer counts a once-per-session ensure, the relief test renamed, the hysteresis gap in the Actions guide, architecture.md and points 25 and 27 brought up to date. Then:
  - Point 26 amended (cd7545e): the last plan failure is a record with goal, action, reason and time, `FEcoGoalMemory::LastPlanFailure`.
  - Point 28 (af4a55b): a failed goal is not planned again until one re-score interval later (`FEcoGoalMemory::IsWaitingToRetry`), so an action that fails as it starts cannot be retried every frame. At Enrique's challenge, no designer setting: it reuses Evaluation Seconds.
  - Point 29 (af4a55b): the cost of searching failed goals again at every re-score is an M8 profiling item, with a memo of the facts at the last failed search as the candidate fix.
- Piece 2c, the subsystem wiring (b079012): `EcoAgentUpdate::Tick` runs one creature per frame without a world (satisfied facts, then the running action, then goals and plan when the re-score is due); the subsystem owns one `FEcoPlanScratch` and calls it for every creature. The test action can now relieve a need. Tests: a creature drinks, drops the goal in the same frame, and drinks again the frame thirst crosses back; an idle fallback re-scores only on its timer. Goals guide updated now that planning is live.
- The project-file hook regenerated the project files for the new `EcoAgentUpdate` files.

**Decisions** (also in decisions.md)
- Points 22-29 of docs/notes/m2-executor.md, under 2026-12-07.

**Open questions** (for planning)
- The previous entries' questions (a), (b), 4a and 4b are decided (points 22-24 and the hook's cost).
- `.claude/settings.json` lacks `"sessionUrl": false`, so commits from web sessions get a Claude-Session trailer; add it if that is unwanted.
- Carried over: as in the unlabelled 2026-12-07 entry (the third one below this entry).

**Next task**
- M2 executor piece 3: removal and re-entry (End called once when a creature is removed, an abort or goal change from inside an action, the IsValidIndex ensure, a parent tag left out of its own group). Then piece 4 (AddReferencedObjects, the handle and subsystem in the action context), piece 5 (the debug view shows the plan, the running action, `LastPlanFailure` and each goal's `PlanStatus`), piece 6 (programmer guide for C++ actions), then tick the executor task.

**Numbers**: 162 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 38 agents (11 store, 18 planning, 2 update, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 24 actions (19 execution, 5 action). Benchmark unchanged since the re-run after the M1 search fixes: 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-07 (playground: Impeccable audit and fixes)

**Done**
- Impeccable installed at user level (v4.13.2, telemetry off). Node v26.14.0 is installed. The install also added three design-detector hooks to `~/.claude/settings.json` (session start, after edits, session end, in every project). They were removed at Enrique's request, by deleting their entries from that file rather than with `/impeccable hooks off`, which works per project and writes `.impeccable/config.json` into the repo. The skill stays installed for audits on request; `/impeccable hooks on` brings the hooks back.
- Audit and critique of the playground at 1280 and 390 px, light and dark: two independent Impeccable reviews plus headless-Chrome screenshots and accessibility probes. Scores: audit 15/20, critique 26/40. The detector found nothing.
- Fixed in `docs/playground/`, all checked in headless Chrome afterwards, with the detector still finding nothing:
  - **Settings:** experiments, Back to defaults, loading a preset or a pasted setup, and watching a batch seed now offer "Restore my settings"; the old "undo" note was wrong. Saving over a preset and deleting one ask first. Settings show explanations inline (a "Show what each setting means" option), a changed count on each card, and "N changes wait for a new world". Rules spans the full width in three columns.
  - **Seeing and inspecting:** population tiles stay in view while scrolling on wide screens. "Pick a creature" reaches the inspector from the keyboard, and a map click picks the same creature hover describes.
  - **Charts and colours:** chart lines reach 3:1 contrast. Browse is olive rather than a second green, and the plant lines are dashed differently. The food web has visible arrows. The phase-plot axis label is no longer clipped.
  - **Data fixes:** carcass counts are per species (core.js). Tile percentages agree with the status words. The plant tooltip shows percent.
  - **Accessibility:** screen-reader announcements, distinct names for the six "In this world" checkboxes, chart labels, focus rings.
  - **Smaller things:** "No deaths yet" before any death, phones start the map at 2×, the world starts paused under reduced motion, and a slightly shorter header.
  - **Framing:** core.js's header comment no longer calls the rule a stand-in for the planner. Two rules say they are fixed rules, not the animal's choice.
- Not done (judged not worth it for a showcase page): keyboard shortcuts, keeping focus during batch runs, moving Settings beside the map.
- Showcase additions, tested in headless Chrome:
  - **Link previews:** `og:` and `twitter:` tags with a 1200×630 `preview.png`. The image shows the title, the framing note and live tiles.
  - **Shareable links:** `#setup=<code>` and `#exp=<id>` open a setup or experiment, through "Copy link to these settings" and the note's "Copy link". A bad link explains itself. The link part is removed from the address after use.
  - **Animation:** `media/remove-the-wolves.png` is a 2.1 MB animated PNG for the playground README, recorded from the page.
- Deployed: both commits are pushed, and the live page serves the new `index.html`, `ui.js` and `preview.png` (checked against https://keryen.github.io/Ecosystem-Sim/). GitHub Pages is free while the repository stays public.
- No plugin code changed.

**Open questions** (for planning)
- None from this session.

**Next task**
- Unchanged: M2 executor piece 2, after (a), (b), 4a and 4b below are decided.

**Numbers**: unchanged (147 tests).

## 2026-12-07 (planning chats: tracker, audits, playground polish)

**Done**
- Tracker changed by the planning chat: the Playground tab now links the GitHub Pages build (https://keryen.github.io/Ecosystem-Sim/), and `playground.js` was removed from the artifact; an architecture diagram and Samuel's onboarding link were added.
- CLAUDE.md "Current status" now says `docs/playground/` is the only copy and the tracker tab only links to it; the 2026-12-04 tab decision moved to Superseded in decisions.md.
- Audit of d29fb81..a5e1cc2: no bugs found; the tests cover the threshold, the single report, the fact staying false when the need drops, met goals, partly met goals and the fallback.
- Close-milestone skill (4d88180): `.claude/skills/close-milestone` runs a milestone close in order (Done when check, fresh-eyes review, verified findings, triage, audit file, records, quiz in chat); CLAUDE.md points to it instead of listing the steps. Its "Update the records" step also checks README's "In development" line and REFERENCES.md, after the audit of a5e1cc2..69b2f12.
- Unreal MCP (the editor's experimental MCP server) considered and deferred (4d88180): docs/notes/tooling-unreal-mcp.md says where it would help (graybox maps, filling species assets, tests with the editor open) and where it must not be used (framework code); the M6 graybox task asks to decide on it before starting.
- Playground polish from a planning chat, reviewed and committed (f464531): a credit drawn into the map's corner so screenshots carry it, and fixes for everything Impeccable's detector (v4.13.2) found at 1280 and 390 px (line length, an overflowing heading, heading levels, placeholder contrast, text wrapping, the experiment note's stripe). Checked in headless Edge: the page mounts and the section titles are h2.
- Impeccable not set up yet: Node.js is not installed on this machine (no `node`, `npm` or `npx`), and its live mode needs Node 22.18 or newer; the audit of the running page waits for it. Enrique to install Node.
- No plugin code changed.

**Decisions** (also in decisions.md)
- The 2026-12-04 decision (playground as a tracker tab in its own file) is superseded by the 2026-12-07 Pages decision.

**Open questions** (for planning)
- Before piece 2, for Enrique to decide: (a) what happens when an action makes a satisfied fact true while its need is still at or above the threshold (the next update turns it false and the creature re-plans in a loop); (b) whether falling through the ranking on NoPlan stops at goals scoring 0. Each comes with a test.
- Also before piece 2: (4a) cache each need's satisfied-fact id when planning is built, instead of a registry lookup per need every frame, and check once that the needs and their definitions line up; (4b) the project-file hook costs about 0.5 s per Write, Edit or shell call, 345 ms of it PowerShell starting: accept it as a known cost, or add `if` filters so PowerShell only starts for likely matches.
- Carried over: as in the entry below.

**Next task**
- Unchanged: M2 executor piece 2, after (a), (b), 4a and 4b are decided.

**Numbers**: unchanged from the entry below (147 tests).

## 2026-12-07

**Done**
- M2 executor, piece 1 (bf9be83): `FEcoAgentState::UpdateSatisfiedFacts` sets a need's satisfied fact false once the value reaches its threshold and reports the change once; a goal whose required facts all hold scores 0 (`bIsMet`), shown in the debugger as "met"; a fallback with no required facts is never met and idles. 7 tests, mutations caught. Designer guide: new Actions page (facts, the 64-fact limit, starting facts, exclusive groups), satisfied facts on Needs, met goals and Required Facts on Goals.
- Planning-chat audit of b506625..d29fb81 settled with Enrique: fallback goals and the threshold edges (m2-executor.md points 20-21, in decisions.md under 2026-12-06), tooltip examples, the guide pages above, and a benchmark re-run after the M1 search fixes, with no regression.
- Project settings and the project-file hook (52dc992): `.claude/settings.json` denies `git push` and turns off attribution; `regenerate-project-files.ps1` tested by hand (eight silent cases, three regenerating, one failing build) and seen firing live in the session.
- Ecosystem playground added to `docs/playground/` (767b46b): a self-contained browser page from the planning chat (woodland food web, simple decision rule, batch tests across seeds). Reviewed before committing: no network access or `eval` of input, preset names escaped, pasted setup codes reduced to known numeric settings; the page mounts in headless Edge. The README's Node check was not run (Node is not installed here).
- GitHub Pages workflow (4fa2f51): `.github/workflows/playground-pages.yml` uploads only `docs/playground`, on pushes to master touching it or by hand. Action majors checked against their GitHub releases: checkout v7, configure-pages v6, upload-pages-artifact v5, deploy-pages v5.
- No plugin code changed by the playground or the workflow.

**Decisions** (also in decisions.md)
- Project settings block `git push` and attribution; a hook regenerates the project files.
- The playground is published on GitHub Pages through its own workflow, so only `docs/playground` is public as a web page; the rest of `docs/` stays repository-only.

**Open questions** (for planning)
- Settled the same day: README.md links the playground (a line under the opening paragraph and a row in the repository layout), so visitors find it from the repo.
- Settled the same day: `docs/playground/ui.js` no longer mentions artifact links; it says links to the page don't carry settings and to share the setup code.
- Carried over: as in the entry below.

**Next task**
- M2 executor, piece 2: subsystem wiring (threshold check, `EcoPlanExecution::Tick`, `UpdateIfDue`, planning on goal change, an empty plan counting as the goal met) with audit points 3 and 4.

**Numbers**: 147 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 34 agents (11 store, 16 planning, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 13 actions (8 execution, 5 action). Benchmark re-run after the M1 search fixes: 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-06 (session spanning 2026-12-04 to 2026-12-06)

**Done**
- `EcoPlanExecution::Tick` committed (f9ef029), no longer in review: starts or ticks the running action, chains finished actions in the same frame, applies effects on success, discourages the goal on failure and requests a re-score when a plan ends; `EcoGoals::RequestEvaluation`; `FEcoActionResult::Failed` ensures a reason. 8 execution tests and 1 action test, mutations caught.
- Planning-chat audit of 48d04e7..b31a819, items 2-6, settled with Enrique (m2-executor.md points 14-18). Built so far:
  - Unknown ids: a fact past the 64-fact limit stays in its action or goal as `INDEX_NONE`, making it unusable instead of easier (632a147, 1 test).
  - Exclusive groups as parent tags on the component; `Build` registers every fact, then the groups, then expands false effects (b506625, 3 tests, two mutations caught).
  - Starting facts on the component, and each need's `SatisfiedFact` and `SatisfiedThreshold` on its definition, set when a creature is added; facts no action or goal mentions are ignored; two starting facts in one exclusive group fire an ensure, which is audit point 4c (d66c7ea, 5 tests, five mutations caught).
- Still to build from those items: End(Aborted) on removal with the re-entry guard; `AddReferencedObjects` for action definitions and instance data; the creature's handle and the subsystem in the action context.
- Planning-chat audit of 48d04e7..b506625: point 1 (goal facts never become false again) decided with Enrique, below; point 2 is this entry; points 3 (one End when an action removes its own creature, abort or goal change from inside an action, clear `FailureReason` when a plan starts) and the rest of 4 (`IsValidIndex` in the executor's ensure, a parent tag left out of its own group) go into the subsystem wiring.
- Coding standards: a blank line after each `for`, `while` or `if` block followed by more code, applied across the plugin (ee85c54).
- Fresh-eyes reviewer: a project agent (`.claude/agents/fresh-eyes-reviewer.md`) that reads the code, README and guide before the decisions and notes. Its first run reviewed M1 (docs/audits/m1-fresh-review.md): ten findings, all confirmed against the code and triaged by Enrique. Fixed so far:
  - RunTests.bat reported success when the editor crashed; it now checks the exit code, the final log line and found versus passed counts. Its old "no tests matched" check could never fire, since this engine version does not write the line it searched for (20e4829).
  - A negative planning budget crashed the editor in `TArray::Reserve`; `Plan` now reads it as 0 with an ensure (1 test). Two stale comments and the M1 search note corrected (e85b6cc).
  - A depth cut counted actions whose child needs a fact both ways, so an impossible plan read as BudgetExhausted; now NoPlan (5e2f118, 1 test).
  - The trace records two rejections it missed: an action that undoes a needed fact, and a child needing a fact both ways (2 tests, two mutations caught).
  - Every finding triaged "now" is fixed; findings 3, 4, 5, 6 and 8 are scheduled (audit record).
- Tracker playground tab and its population finding: see the planning-chat entry below.

**Decisions** (also in decisions.md)
- Goal facts become false again through needs: a need names a satisfied fact and a threshold given as a need value; the subsystem sets the fact false at the threshold and only actions set it true; a goal already met scores 0; an empty plan counts as the goal met, with no re-score request; the crossing is checked during each creature's update, and Graham's min-heap waits for M8's profiling (m2-executor.md point 19).
- Each milestone closes with a fresh-eyes review before the quiz; Claude checks every finding against the code, and the triage goes in docs/audits/.
- Blank line after each `for`, `while` or `if` block (docs/coding-standards.md).

**Open questions** (for planning)
- From the M1 review, scheduled: a species-like benchmark and dominance pruning, and what the world check receives (context-costs task); float equality in cost ties (context-costs task); a compiled planning domain with private search internals (M4); freezing the registry once groups exist.
- Carried over: what stabilises the ecosystem (M5/M7, from the playground finding); goal selection mode (M6); context costs and plan candidates (context-costs task); fact budget per species; brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2 executor: the threshold check during each creature's update and the 0 score for a goal already met, then the subsystem wiring with audit points 3 and 4.

**Numbers**: 140 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 31 agents (11 store, 13 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 13 actions (8 execution, 5 action). Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-04 (planning chat: tracker playground)

**Done**
- Playground tab added to the tracker artifact: a browser sandbox of the plants, rabbits and foxes world with a deliberately naive placeholder brain (flee if a fox is in sight, otherwise the most urgent need wins), for balancing needs and population dynamics. Its code is the artifact's own `playground.js`, loaded the first time the tab opens by a `renderPlayground`/`ensurePlayground` loader in `index.html`.
- CLAUDE.md, under "Current status": tracker syncs keep the loader and never rewrite or remove `playground.js`.
- No planner or runtime code changed.

**Decisions** (also in decisions.md)
- The balancing playground is a tab in the tracker artifact, in its own file, not a separate artifact.

**Open questions** (for planning)
- Finding, not a decision: in the naive sandbox, populations kept collapsing (foxes overshot and ate every rabbit) until two mechanics were added: rabbit refuges (burrows foxes cannot see into) and a mating urge that grows more slowly when hungry. With both, the default seed cycles for over an hour of simulated time. Question for M5/M7: what will stabilise EcoSim's ecosystem, given that population control is only a safety net?
- Carried over: as in the entry below.

**Next task**
- Unchanged: see the entry below.

**Numbers**: 119 tests passing at b31a819: 66 planner (8 registry, 5 world state, 34 search, 4 regression, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 23 agents (11 store, 5 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 4 actions; 128 with the executor piece in review. Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-04

**Done**
- Plan executor, in reviewed pieces:
  - `FEcoAction` contract and the Wait action (stateless USTRUCT: Start, Tick and End with a context and a result carrying a reason; per-creature instance data): 4 tests.
  - `FEcoAgentPlanning`: a creature's actions and goals turned into planner data when it is added, every tag becoming a fact; actions on the component as `TArray<TInstancedStruct<FEcoAction>>`, copied into `FEcoAgentDefinitions`: 5 tests.
  - Store fix: a creature added during the subsystem's tick crashed `AddAgent` (Find returns nothing until the loop ends); the store now staggers the first re-score when it creates the creature. 1 test, mutation caught.
  - `FEcoRunningPlan` (goal, cursor, started flag, instance data, failure reason) on each creature, and a test-only action that reports its lifecycle calls.
  - In review, not yet committed: `EcoPlanExecution::Tick` (start or tick the current action; on finish End, then effects and the next action in the same frame, or failure with discouragement; a re-score request when a plan ends) and `EcoGoals::RequestEvaluation`: 8 tests, five mutations caught. `FEcoActionResult::Failed` ensures a reason is given (1 test).
- Rename: `FEcoActionDef` → `FEcoPlanAction`, `FEcoGoal` → `FEcoPlanGoal`, `FEcoActionMasks` → `FEcoPlanActionMasks`, `EEcoPlanStatus` → `EEcoPlanSearchStatus`.
- README reordered with the user guide linked and an "In development" line; REFERENCES.md lists every reference applied so far and nothing ahead of use (YouTube links added for Jacopin's analytics talk and Subnautica 2); design-note headers name the decisions and sources only.
- Remote Control: `remoteControlAtStartup` set in the user settings; it works for terminal sessions (`claude --remote-control`), not the Visual Studio integration.
- Planning-chat audit of 48d04e7..b31a819: items 1 and 7 fixed; items 2-6 (removal and End(Aborted), garbage collection of action data, facts past the limit, exclusive groups, starting facts and the action context) answered with options, decisions pending.

**Decisions** (also in decisions.md)
- Naming: `FEcoPlan…` is what the planner reads, `…Definition` is what designers author; one-file helpers in anonymous namespaces.
- REFERENCES.md holds every applied reference, linked where possible, added in the commit that applies it.
- The README's one "In development" line changes only when a major part starts working.
- Executor: free functions in `EcoPlanExecution` with the state in `FEcoRunningPlan`; an action that finishes starts the next one in the same frame.

**Open questions** (for planning)
- Audit items 2-6, to decide before the subsystem wiring piece.
- Carried over: goal selection mode (M6); context costs and plan candidates (context-costs task); fact budget per species; brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2: the plan executor, next piece: wire `EcoPlanExecution::Tick` into the subsystem before goal re-scoring, plan when the chosen goal changes (shared scratch, NoPlan falling through the ranking) and abort the running action with End(Aborted), after deciding audit items 2-6.

**Numbers**: 119 tests passing at b31a819: 66 planner (8 registry, 5 world state, 34 search, 4 regression, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 23 agents (11 store, 5 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 4 actions; 128 with the executor piece in review. Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-03

**Done**
- Needs design note (docs/notes/m2-needs.md), settled with Enrique: subsystem-owned need state with a handle in the agent component, a deficit from 0 to 1, evaluated when read from value, rate and time, one Unreal urgency curve.
- Needs code, in reviewed pieces:
  - `FEcoNeedState`: GetValue, Reduce, SetRate and GetSecondsUntil, no tick. 7 tests, six mutations caught.
  - `FEcoNeedDefinition` (USTRUCT): Need.* tag, seconds to desperate, starting value, urgency curve (linear 0-1 by default), designer tooltips. 5 tests, five mutations caught. EcoSim's CoreUObject, Engine and GameplayTags dependencies became public; project files regenerated after that Build.cs change and after each new source file (Build.bat -projectfiles).
  - `FEcoAgentStore` with generational `FEcoAgentHandle`s and `FEcoAgentState` (a creature's needs by tag): 4 tests, six mutations caught.
  - `UEcoSimSubsystem` (world subsystem owning the store; time is world time through `GetTimeSeconds`) and `UEcoAgentComponent` (adds the creature on BeginPlay, removes it on EndPlay, holds the handle; needs set on the component until the species asset exists): 2 world tests on `EcoSimTests::FTestWorld`, a test world modelled on CQTest's `FActorTestSpawner`; four mutations caught.
  - After the planning-chat audit: `Reduce` clamps to 0-1 (new test), const parameters in headers, "simulation time" wording, time to desperate in seconds (`SecondsToDesperate`, default 180 s).
  - RunTests.bat's default filter is now EcoSim.Planner+EcoSim.Needs+EcoSim.Agents (the fast tests).
- Goal selection, in reviewed pieces: `FEcoGoalDefinition` (tag, required facts, driving need, tiered weight); `EcoGoals` scoring (urgency × weight × inertia × discouragement, ties by goal order, buffer reused), choosing, staggered re-scoring; `FEcoGoalMemory` with one failure time per goal; definitions copied per creature; the subsystem became a tickable world subsystem re-scoring due creatures; the component gained Goals and GoalSelection. 16 new tests, mutations checked.
- Design note docs/notes/m2-goal-selection.md; highest score in M2, dual utility the first candidate in M6.
- User guide skeleton in docs/guide/ (designer, programmer, debugging indexes) and the designer Needs page.
- Designer Goals page.
- Minimal debug view, part one: the "EcoSim" Gameplay Debugger category shows the selected creature's needs and goal scores by tag name (`EcoDebug::DescribeAgent`, 3 tests); debugging guide page. Plan and running action come with the executor. A Rewind Debugger evaluation added to M3. Needs and goal-selection tasks ticked; Enrique will check the view in the editor once there is something to watch.
- Debug view goal lines coloured as in Subnautica 2's debugger: green for the current goal, orange for scored but not chosen, red for a score of 0.
- Plan executor design note settled (docs/notes/m2-executor.md): stateless `FEcoAction` with Start, Tick (a result with a reason) and an End that always runs; one instance-data struct per running action; the plan cursor in EcoPlanner; planning on goal change and when a plan ends, NoPlan through the goal ranking; effects applied on success; graceful abort; actions order adapters and poll handles.
- `FEcoPlanCursor` in EcoPlanner (Running, Completed, Failed; finished plans ignore later calls): 4 tests, five mutations caught.
- References:
  - Enrique read Graham's An Introduction to Utility Theory and Lewis's Choosing Effective Utility-Based Considerations; Claude re-checked the sections the needs note uses.
  - Graham's Efficient, Event-Based Simulations re-read by Claude for the needs note.
  - Ghallab, Nau and Traverso, Acting, Planning, and Learning: read by Claude (sections 1.1-1.2, 2.6, 3.3, 3.5, 24.2-24.3). The M2 search matches the book's definition of backward search; per-step regressed goals noted as an executor idea.
  - Jacopin's AI Planning Analytics talk watched by Enrique (a general survey); a few practical metrics noted from the transcript. Its pointers were checked: Epic's HTN debugger category (M2), Maisak's HTN plugin and GTPyhop (M3), Ridder's GDC 2021 talk (M7) added to the reading map.
  - New reading-map grade "Claude checks" for long code, book and plugin references.
  - For the executor, read by Claude: Côté (Enrique had read it), Anguelov and Ramsey (Enrique reads them offline), the Subnautica 2 talk from Enrique's transcript, and Brewer's 2013 trick segment from the planning chat's slide scrape. The Sims 3 talk moved to M3's reading; the GDC 2024 discouragements segment became optional.
- Docs-vs-docs audit from the planning chat: needs wording in plan.md and brief.md, KCD2 entries, usage rows for the utility chapters.

**Decisions** (also in decisions.md)
- The five needs decisions from m2-needs.md.
- Mutation checks stay manual; tests that confirm invalid setups are rejected keep being added.
- `Reduce` clamps to 0-1; the clock is world time behind one subsystem function; no default constructor on `FEcoNeedState` yet; time to desperate in seconds; no REFERENCES.md change for the needs design yet.
- An action's cost has an editor minimum of 0.01, the same floor as computed costs.
- Tasks are referred to by name, never by number.
- Goal selection: highest score after an inertia multiplier, staggered re-scoring, a fading discouragement; goal logic in plain functions; definitions copied per creature until M4; the evaluation reuses its buffer, no inline allocators until M8 measures.
- The minimal debug view is a Gameplay Debugger category; a Rewind Debugger track is evaluated against the Visual Logger in M3.
- The plan executor's design (see the note); the Gameplay Ability System is not used as the execution layer.

**Open questions** (for planning)
- Goal selection mode: highest score in M2; revisit weighted random or dual utility in M6 if behaviour looks mechanical. Also decide then whether creatures get a per-creature spread (starting-value range, jitter on rates).
- Context costs: lean is costs computed by the caller before the search from the current position. Also decide whether `IEcoWorldCheck` is still needed once one path query gives both cost and reachability.
- Plan candidates: decisions.md and architecture.md say one candidate per nearby resource, plan.md says candidates are roots of one search (Conway). Decide in the context-costs task, then align the docs.
- An exclusive group declared before its facts are registered silently drops them; fine while EcoSim registers all tags first.
- Fact budget: 64 facts per species; each exclusive group value costs one. Set each M2 species' budget in its first design note.
- Carried over: brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2: the plan executor, next piece: the `FEcoAction` base struct (planning data, Start, Tick and End with a result and reason, the instance-data hook) with a test action. The minimal debug view task stays open until the executor shows the plan and the running action.

**Numbers**: 104 tests passing: 66 planner (8 registry, 5 world state, 38 search, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 12 agents (5 store, 4 component, 3 debug) and 13 goals (4 definition, 9 selection). Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## Earlier sessions (summary)

2026-12-01 to 2026-12-02: M2 started with the action contract (design note docs/notes/m2-action-contract.md). Built test-first in reviewed pieces: `FEcoActionDef` with true and false preconditions and effects, cost and a world-check flag; search nodes holding facts still needed true and still needed false (fixing the rabbit resting at the food), with nodes needing a fact both ways pruned; exclusive groups in the fact registry; the nullable `IEcoWorldCheck`, asked only for flagged actions; costs of 0 or less unusable, with a development ensure tested through Core's `FEnsureScope`; a third oracle run and eight search mutations. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Decisions: false preconditions and effects with exclusive groups instead of enum facts; `IEcoWorldCheck` answers valid or not, uncached; `FEcoActionDef` stays an aggregate. Its open questions (context costs, plan candidates, groups declared before their facts, the 64-fact budget) were settled in later notes or carried into later entries. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-30: M1 quiz done and reviewed (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). A docs-vs-code audit from the planning chat fixed wording in plan.md, brief.md, decisions.md (two entries superseded), the M1 notes and references.md; no decisions or code changed. Its open questions (plan candidates as search roots, a floor for runtime costs, the procedural-check hook, negative effects or enum facts, the fact budget, when to review module dependencies) were settled in M2's notes or carried into later entries.

2026-11-26 to 2026-11-27: M1 finished. Regressive A* written (design note docs/notes/m1-regressive-search.md; node = unsatisfied goal facts as a uint64 mask, best cost keyed by state and depth after an audit found a deeper path hiding a plan). The M1 finishing plan built in reviewed pieces: audit regressions, determinism, reusable caller-owned scratch, a development-only search trace, the benchmark (`RunTests.bat EcoSim.Benchmark`) and a 200-domain oracle test; a retrospective added cost-scaled heuristics, unknown ids as unreachable and fewer-action tie-breaks. Product direction: designers are the main users, a user guide in docs/guide/ from M2, a minimal live debug view in M2. Decisions: no plan cache in M1 (revisit in M8), EcoPlanner in `Source/`, unity builds stay on with test data inside each test. The AI and Games 2025 programme was graded into the reading map. Open questions (non-goals, genes, M7 reproducibility, M5 alertness, M9 attention, M2 graybox test style) were carried into later entries. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-17 to 2026-11-25: M1 tasks 1-3 done (RunTests.bat and FEcoFactRegistry, FEcoWorldState, the action and plan type headers; 10 tests); README rewritten for plugin users in the style of urosidoki/htn_planner, with references moved to a curated REFERENCES.md; CLAUDE.md gained pair coding in small reviewed pieces, commit locally and never push, re-reading references when a task applies them, docs/reference-usage.md, the milestone quiz and the Numbers line; many talks and papers reviewed (Orkin checked against the paper, Sturtevant, Evans, Sunshine-Hill, Kogelnig on determinism, two CAPCOM RE:2026 talks, eleven GDC talks) with takeaways in docs/references.md and refinements folded into the plan and reading map (graded Essential, Recommended, Optional). No new decisions; its open questions (Blueprint wrapper in M4, non-goals, genes, M7 reproducibility, M5 alertness, M9 attention) were carried into later entries or settled since.

2026-11-15 to 2026-11-16: M1 started with the design note docs/notes/m1-planner-tests.md and the plan docs/plans/2026-11-15-m1-planner-tests.md (registry, world state, types, regressive A* with the five rabbit cases plus three edge cases); sources checked first (AutomationTest.h flags in 5.8, the engine's GameplayTagQueryTests.cpp pattern, CQTest, Skarupke's chapter, the automation command line); RunTests.bat and the first five registry tests written, red as expected; Jacopin's chapter read (measure-first method, bitset states, fixed-size plans, scaling and competition tests). Decision: planner tests use the classic automation macros inside EcoPlanner, CQTest from M2 for tests that need a world. Its open questions were carried into later entries.

2026-11-14: M1 reading begun (Orkin and Red Blob read); Kogelnig's Stepping off the shortest path (AI and Games 2026) watched in person, with notes merged into docs/references.md, docs/reading-map.md and the plan's Reading lists (Fray's context steering became core M6 reading). Pitfall noted: a claude.ai chat working from an older synced copy would have deleted notes, so only its new section was appended; sync the Project before asking claude.ai for whole files. No new decisions.

2026-11-13: course lectures 20 and 32 watched (2026-11-05), takeaways in docs/references.md: release claims when an action ends or aborts, reservations against contention, facts derived from one owner, needs change only while an action relieves them, runtime resources do not carve the NavMesh; resources created by deaths or failures (carcasses, droppings) kept as an idea for after M5. CLAUDE.md gained the rules to check references before implementing and to record reading takeaways. M0 quiz done in chat and M0 closed. No new decisions.

2026-11-04: docs/brief.md written (goals, non-goals, glossary) and design notes started in docs/notes/; teach-backs replaced by milestone quizzes in chat and reading lists before tasks; genetics joined the core plan (traits M4, genes M5, drift in the M7 recorder, distributions across tiers in M8); C++ core with Blueprint actions through a thin, stateless-by-default wrapper (an M4 task); debug tools use Unreal's systems only; no fixed agent-count target. Open then: brief non-goals (save/load, multiplayer) and blending or picking genes (M5), both carried into later entries.

2026-10-28 to 2026-10-30: plugin skeleton and groundwork. Plugin metadata (Category AI, 0.1.0, CanContainContent false); the EcoPlanner (Runtime) and EcoSimEditor (Editor) modules added, every module on `FDefaultModuleImpl` with no module class; a stale engine rules assembly fixed so project files generate; GenerateProjectFiles.bat; Git with LFS pushed to the private repo Keryen/Ecosystem-Sim, Co-Authored-By lines removed from history and a no-attribution rule added. The M0 audit and the first Game AI Pro 360 reading were done. Decisions from that session (in decisions.md): dependencies unrestricted except for concrete reasons, start Public, editor code in EcoSimEditor, sample content only in EcoSample, plan.md as the source of truth for progress. Its open question on course lectures 20 and 32 was not carried into later entries.
