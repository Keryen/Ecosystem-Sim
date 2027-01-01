# Session log

Newest first. Keep the last ~10 entries, each short: what was done (with commits), decisions, open questions added or settled, next task, numbers. The full list of open questions is open-questions.md; older entries are summarised at the bottom.

## 2027-01-01 (A second reference for the showcase's art style)

**Done** (docs only)
- references.md has the reels of shanef3d ("Pixel art scenes in 3D"), next to the pixel art plant: dark scenes in big pixels with a few glowing things. Inspiration only, not applied yet.

**Decisions**: none; the art style stays open until the decision gate. **Open questions**: none added; the art style one extended (does the look hold in daylight as well as at dusk or night). **Next task**: unchanged, Enrique's review of M2's code with its quizzes, then closing M2.

**Numbers**: tests and benchmarks not run, as no code changed; last results in the entry of 2026-12-29.

## 2027-01-01 (README: what works today)

**Done**
- The README says that EcoSim is a C++ plugin, lists what works today and what is planned, and has the benchmark and test figures of 2026-12-29 (Enrique, for outside readers).
- The hardware of that benchmark, which no record had: Intel Core i9-9900K, Windows 10, Development build of the UE 5.9 editor.

**README clip**: postponed until there is a proper demo (Enrique, 2027-01-01). A test recording of the graybox level did not show the project well enough.

**Next task**: unchanged, Enrique's review of M2's code with its quizzes, then closing M2.

**Numbers**: tests and benchmarks not run, as no code changed; last results in the entry of 2026-12-29.

## 2027-01-01 (Redesign of the playground)

**Done** (playground only, no plugin code)
- Page: the map first with the populations beside it; Charts, Settings and Seed tests in tabs; the experiments behind one button. Every setting, preset, link, batch and sweep works as before. The title bar is now drawn by `ui.js`.
- Map: pixel-art animals that walk, turn and eat, and plants drawn by how ripe they are. The art is text in `art.js`. Chart colours follow the animals' colours and can be told apart with colour blindness, which two neighbouring ones could not before.
- A banner with the season's landscape above the map, and under the map one large graph with deaths by cause and key moments; both are also in Charts, above the small graphs. Below them on the Map page: a kill record with totals and slow-motion replays. The map follows a picked animal, and marks over the animals show what each is doing. Two more experiments.
- The banner's drought landscape is redrawn: bare trees, a cracked lake bed and a pale sky without clouds. Before, it had nearly autumn's colours.
- `core.js` notes kills, deaths by cause and pond water for the page. 8 seeds of 20 minutes gave identical results before and after. README pictures and the link preview retaken.

**Decisions**: three in decisions.md. **Open questions**: none added. **Next task**: unchanged, Enrique's review of M2's code with its quizzes, then closing M2.

**Numbers**: plugin tests and benchmarks not run, as no plugin code changed; last results in the entry of 2026-12-29.

## 2027-01-01 (Outside audit of the playground and the repo)

**Done** (playground only, no plugin code)
- An outside audit of f223c89, each finding checked by running the page or reading the code. Its points about the plugin were already tested, planned or deliberate.
- Page: a link that was cut short no longer stops it; a batch only reports runs that finished, and a comparison only the seeds both setups finished; Use on a swept litter size gives the setup that was tested; an experiment link respects reduced motion; the map key keeps the keyboard focus; the Food value slider moves in steps of 0.01.
- After it, Bug 12: a new batch no longer shows the previous one's result while it waits for its first run.
- Bug 13: a sweep names the highest value only once every value has run all its seeds.
- The two checks by hand left from 2026-12-10 are settled: in the 5.9 source the class dropdown leaves out `Hidden` classes, which every test class is, and `PickersOfferOnlyRealActions` covers the Actions picker. No test for the classes (Enrique).
- This log is back to its last entries; older ones are summarised at the bottom.

**Decisions**: none. **Open questions**: one added (a batch whose worker fails late). **Next task**: unchanged, Enrique's review of M2's code with its quizzes, then closing M2.

**Numbers**: plugin tests and benchmarks not run, as no plugin code changed; last results in the entry of 2026-12-29.

## 2026-12-31 (Review of the playground)

**Done** (playground only, no plugin code)
- Page: Restore my settings gives back the user's own settings after several experiments; settings from a link, a preset or pasted text stay within their sliders' ranges; a finished batch or sweep says when the settings have changed; axis labels are whole on phones; the event log's text can be selected.
- Batches and sweeps show the likely range of each percentage, and the territories rule's text says what it does.
- Simulation: a search only looks at the species it is after, about twice as fast. 13 worlds gave the same summaries before and after.

**Decisions**: one in decisions.md. **Open questions**: one added, for M6 (which predators prey reacts to). **Next task**: unchanged, Enrique's review of M2's code with its quizzes, then closing M2.

**Numbers**: plugin tests and benchmarks not run, as no plugin code changed; last results in the entry of 2026-12-29.

## 2026-12-31 (The planning chat's audit of the last changes of M2)

**Done**
- Audit of ea55d6a to 077611c: no bug and no gap. Each finding checked against the code; its runs and its figures were not repeated.
- Its Texts 2 and 3 applied: what `FEcoRunningPlan::TargetChanges` counts, and that a goal which failed earlier waits again when the next one fails (`EEcoGoalSkip::WaitingToRetry`, debug-view.md).
- Its Question 1 (Enrique took Option 1, text only) and Text 1: a goal that keeps failing also shuts out the goals below a slower, lighter one. The Goals page gives the limit and has a row for it in its table of settings.

**Open questions**: none added; two extended (first slow species, and the balance of Discouragement Seconds).

**Next task**: as in the entry below.

**Numbers**: tests not run, as only comments and docs changed; last results in the entry below.

## 2026-12-29 (Second check before M3, benchmarks and on screen)

**Done**
- The five concerns again, by three fresh readers (code; tests; guide and comments), each finding checked against the code: no bug and no design change (audits/m2-fresh-review.md).
- Code, with no change in what an agent does: one reason per action says why a search left it out (`EEcoLeftOutReason`) instead of three lists, and an agent is always updated with a target list.
- Tests: seven that others cover are gone and two are new, one of them the guide's first agent. 18 mutations, each caught.
- Texts: one false line in the guide (first-agent.md), two in architecture.md, about 20 comments, tooltips and test messages.
- On screen, in a copy of the project: `Rabbit`, `RabbitBlockedPlant`, `CheaperPlan`, `DebugView`, `FailedTargets` and `RabbitsFalling`. A walk stopped from outside is replaced within 0.1 s; after a blocked plant the agent goes to the next one at once; the debug view says "target failed recently"; both warnings about goals that cannot work appear. Goals failing one after another were not looked at, only tested.
- After it (Enrique): the debug view's text has a shadow, as its grey could not be read over light ground (checked on screen in `CheaperPlan` and `RabbitBlockedPlant`); EcoPlanExecutionTests.cpp is split into running a plan, choosing a goal, and targets with their costs, with every test unchanged.

- Decided (Enrique): one rabbit in one world is enough proof for M2; Enrique's review of the code and the quizzes still due go together, part by part; M2.12 has no study or quiz (plan.md).
- Triage of the fresh review finished (Enrique): findings 4, 10 and 11 to M4, 9 and 13 dropped, 15 done: the Goals page has tables from what an agent does wrong to the setting to change.

**Open questions**: four added or extended. **Next task**: that review with its quizzes, then closing M2.

**Numbers**: 453 tests passing, scenarios included (458 before). `LivesForThirtyMinutes` failed in two runs, each time only because the editor's home screen logged a web request that timed out; with the home screen off, three runs passed, so `RunTests.bat` now turns it off (Enrique). Benchmarks, 2026-12-29: 20 actions 1.18e+06 plans per second, 50 actions 7.50e+05, 100 actions 5.52e+05; species-like, three needs 4.99e+04, with far targets 3.72e+04. TargetSelection: 14.7 µs with 2 sets and 20 targets, 311 µs with 4 sets and 1000. CheaperPlan: the comparison adds 1.9 µs with 10 actions, 4.2 to 4.5 with 50, 14 in a wide search (1.6, 3.6 and 13.3 for ea55d6a on the same day).

## 2026-12-29 (The planning chat's audit before M3)

**Done**
- Its one bug is fixed: goals that fail one after another are held back together, so a lower goal gets its turn however long each try takes (`FEcoGoalMemory::RenewFailures`). One test extended; five mutations, each caught.
- Before Enrique's review of the code: three checks that nothing reaches are gone, and `UpdatePlan` and `ChangeToCheaperPlan` are split into named steps (`FindWhySkipped`, `SearchForGoal`, `MeasureRestOfPlan`), with no change in what an agent does. 25 mutations of the moved code; one showed a case that no test checked, a goal that failed earlier than the ones failing now, which has its test.
- Its six text fixes: Go Home returns `Interrupted` where the guide asks for it, and the public headers no longer name private functions.

**Decisions**: one in decisions.md. **Open questions**: four added, among them a heavier failing goal that keeps a slow lighter one from finishing.

**Next task**: the studies and quizzes still due and Enrique's review of all the code, then closing M2.

**Numbers**: 458 tests passing, scenarios included. Benchmarks not run; last results in the entry of 2026-12-25. Nothing was looked at on screen.

## 2026-12-28 (Audit before M3, second part)

**Done**
- The five questions of the audit, all built as Claude leaned: a failed plan is handled once, inside `UpdatePlan`; a walk that something else stops is planned again instead of failed; no memory of searches without a plan; the functions that run plans are private to the module; two warnings for goals that cannot work (7279ded, 71ad338, 8d45456, b6e62fb, 5257819).
- 19 mutations of the new rules: 17 caught at once. One showed a check in `UpdatePlan` that nothing could reach, now removed; the other a missing case, a goal that fails again while held back, now in `FailedGoalWaitsOneIntervalBeforeRetry`.
- Every reference applied so far checked against its source: nothing to change in M2's code; nine credits in REFERENCES.md and several records said more than the source and are corrected.
- What the engine already offers: five suggestions, nothing changed (audits/m2-fresh-review.md).

**Decisions**: five in decisions.md. **Open questions**: the five settled; six added for M3, M5, M6, M7 and M8.

**Next task**: the planning chat's audit, the studies and quizzes still due and Enrique's review of all the code, then closing M2.

**Numbers**: 458 tests passing, scenarios included (469 before). Lines without comments: 5,327 of code (5,460 before) and 13,004 of tests (13,268 before). Benchmarks not run; last results in the entry of 2026-12-25. Nothing was looked at on screen.

## 2026-12-27 (Audit before M3)

**Done**
- Audit of all of M2 on Enrique's five concerns, with the fresh-eyes review (audits/m2-fresh-review.md). Cases that are not real, tests and convoluted code hold in part, mostly around what happens when a plan fails; the design matches the references read again.
- Fixed without changing behaviour: `FEcoNeedState::GetSecondsUntil`, `EcoGoals::ChooseGoal` and four arguments of `Evaluate` are gone, and the architecture page and the store's header say what the code does. Seven tests removed and six made two; 257 deliberate bugs show that nothing they caught is lost.

**Decisions**: two in decisions.md. Five questions wait for Enrique (open-questions.md); trials of the first and the third pass the tests that do not check the removed rules.

**Next task**: Enrique's answers, then the planning chat's audit, the studies and quizzes still due and his review of all the code, then closing M2.

**Numbers**: 469 tests passing, scenarios included (480 before). Lines without comments: 5,460 of code (5,487 before) and 13,268 of tests (13,451 before). Benchmarks not run; last results in the entry of 2026-12-25.

## 2026-12-27 (Wording: agent and creature)

**Done**
- Warnings, the debug view and code names say "agent", as the tooltips do (decisions.md). So does the guide, whose examples name the animal; two pages are renamed (first-agent.md, reading-agents.md). Test names and helpers keep "creature".
- The three longest comments of EcoPlanExecution.h keep what a caller needs; the other rules are next to the code that applies them (EcoPlanExecution.cpp). Three TODOs no longer name a milestone; M4's species task in plan.md now says to search for them before closing it.

**Open questions**: none added.

**Next task**: as in the entry below.

**Numbers**: 480 tests passing, scenarios included. Benchmarks not run; last results in the entry of 2026-12-25. The debug view's new texts were not looked at on screen.

## 2026-12-27 (M2.18 Failed actions, stopped plans)

**Done**
- A plan that stops, because its target is gone or a fact changed, no longer lets the agent forget what failed (Enrique took Option 1, for both causes; `FEcoAgentState::ForgetOldFailures`; notes/m2-failed-actions.md, rule 4). One test added, one rewritten. Two mutations (313 and 314), each caught; 314 only with the added test. The 30-minute run, which failed once in a trial copy because of the engine's own internet check, passes.
- M2.18's quiz is done (2026-12-27); its study is part of Enrique's review of all the code.

**Open questions**: what a plan stopped for a lost target forgets, settled.

**Next task**: every task of M2 is ticked. The studies and quizzes still due (plan.md), then closing M2 (close-milestone).

**Numbers**: 480 tests passing, scenarios included. Benchmarks not run; last results in the entry of 2026-12-25.

## 2026-12-27 (Comment review of all the code)

**Done**
- Every comment of EcoPlanner, EcoSim and their tests reviewed for a reader who sees the code for the first time (Enrique): shorter, the same wording for the same thing in every file, nothing that needs our chats to make sense, no examples outside the tests. 107 files and 160 fewer comment lines; no code, log text or test name changed. EcoSimEditor has no comments besides the copyright line. The rule is in coding-standards.md.

**Open questions**: none added.

**Next task**: M2.18's quiz.

**Numbers**: 479 tests passing, scenarios included. Benchmarks not run; last results in the entry of 2026-12-25.

## 2026-12-27 (M2.18 Failed actions, Bug 1 and Question 1 of its audit)

**Done**
- Bug 1 of the audit of M2.17 and M2.18 (Enrique took Option 1): a goal held back after a failure also stays out of the update in which another plan fails (`UpdatePlan`; notes/m2-executor.md, point 30), so two goals that keep failing leave a lower one its turn. With water and food behind hidden pillars, the rabbit spends 60% of 10 minutes wandering instead of 0%. The audit's test failed without the change and passes with it.
- Question 1 of the same audit (Enrique took Option 1): nothing that failed is forgotten on the way to a goal that can use it, targets included (`FEcoAgentState::ForgetOldFailures`), and a goal is held back only when nothing is left to try, with no limit of time except while the locomotion cannot tell (`ForgiveFailedPlan`; notes/m2-failed-actions.md, rules 3 and 4). An agent whose tries take 20 s now reaches a free plant behind four blocked ones. `FEcoRunningPlan::FailedActions` and `FEcoGoalMemory::LiftRetryWait` are gone. Four tests added, two removed with the rule they checked, six rewritten. Eleven mutations (302 to 312), each caught; 305 and 308 only after two tests were made stricter. Seen on screen: a rabbit still grazing 85 s after two failures lists both, with a memory of 60 s.

**Open questions**: Bug 1 and Question 1 of the audit settled, and with them whether a failed target stays marked on the way (Question 2 of the review of M2.18.2). The one about a search that reaches the node limit now says that nothing ends its retries. One added, for M5: what a plan stopped for a lost target forgets.

**Next task**: M2.18's quiz.

**Numbers**: 479 tests passing, scenarios included. Benchmarks not run; last results in the entry of 2026-12-25.

## 2026-12-26 (M2.18 Failed actions, its four pieces)

**Done**
- M2.18.1 Failed actions, the memory: an action that fails without blaming a target is remembered (`FEcoAgentState::FailedActions`), and every goal tries its other ways first, in the same update (`SearchBestFirst` in EcoPlanExecution.cpp). A failure holds its goal back only when there is no other way. Tied goals compare what their plans use that failed before their cost, and the debug view says why each one lost. Failed Target Seconds is now `Failure Memory Seconds`, without a redirect, as no asset holds the old name (Enrique; decisions.md).
- M2.18.2 On the way: a plan is left for any other of a better class, whatever they cost, and keeps the actions that had failed when it was made (`FEcoRunningPlan::FailedActions`), so a walk longer than the memory is finished. A plan on its way to a failed target with nothing better now reads "still the cheapest way" instead of "no other way".
- 28 mutations (260 to 287), each caught; 273 and 278 only after two tests were made stricter. Reviewed (high): no bug. Gaps 1 and 2 (tests) and Texts 1 and 2 fixed; its Question 2 is in open-questions.md. Its Question 1 (Enrique took Option 2): a goal interrupted by a more urgent one has not been failing meanwhile. Two mutations (288 and 289), each caught.
- M2.18.3 Debug view: a Failed actions list under Failed targets (action, reason, how long ago), and Other actions says "failed recently" for one left out of the plan only for that (`FEcoRunningPlan::LeftOutForFailing`), no longer "no target". Two mutations (290 and 291), each caught. Checked on screen on two throwaway maps: the three reasons side by side, both lists, and a tie lost for a failed action; the texts of a change of plan for a failed action only in tests. Reviewed (high): no bug; Texts 1 and 2 (two comments) fixed. Its Questions 1 and 2 (Enrique took Option 1 on both): a goal that loses to another as its plan fails, with a way left, has not been failing meanwhile; and success on the way clears an action's mark. Five mutations (292 to 296), each caught.
- M2.18.4 Guides: a section in Actions, When an action fails, holds the rule (what is remembered, the three ranks of a way, when the goal is held back), and Goals, Targets, Making a creature move and C++ actions link to it. The debug view page has the Failed actions list, the new texts of ties and changes of plan, and `Failure Memory Seconds` replaces the old name everywhere. Tested by the `guide-reader`: nothing false; thirteen findings and some small ones fixed, most of them about when a failed way is tried again and what another memory time changes. The setting's tooltip now says that a hold-back starts its time again. A failed target stays remembered after a visit, as settled in notes/m2-switching.md.
- Planning-chat audit of M2.17 and M2.18 (8b370dd to 23cea67), each finding checked in Unreal: no bug in what the two tasks added. Bug 1, older: two goals that keep failing leave no turn to a lower one (0% of 10 minutes wandering in a throwaway scenario with water and food behind hidden pillars). Gaps 1 to 3 closed with the audit's tests; three mutations (297 to 299), each caught. Texts 1 and 2 fixed. Bug 1 and its Questions 1 and 2 wait for Enrique (open-questions.md).

**Open questions**: three added: failed targets on the way, and Bug 1 and Questions 1 and 2 of the audit.

**Next task**: Enrique's decisions on that audit, then M2.18's quiz. Both are ticked; M2.17's quiz is done (2026-12-26), and Enrique reviews the code of both in their own review of all the code (plan.md).

**Numbers**: 476 tests passing, scenarios included. Benchmarks not run; last results in the entry below.

## Earlier sessions (summary)

Entries up to 2026-12-25 are summarised here; their full text is in git, in this file at 283731d.

2026-12-25: M2.11 closed (studied, quiz done) and M2.12, M2.5 and M2.16 ticked. M2.16: the planner knows an agent is at its target from Target Kinds, so the Arrival Fact tag is gone. M2.17: among goals that score almost the same, the cheapest plan wins (`Near Tie Margin`). M2.18's note settled. The test audit (audits/m2-test-audit.md) fixed 16 gaps and removed or merged the tests that others cover, 536 to 458. Two planning-chat audits: one bug, an agent held back for one blocked target while it used up others. Measured: a Static Mesh added to a creature cuts the NavMesh under it, so it never moves, unless it doesn't affect navigation. Numbers: TargetSelection, a re-score that looks for every set takes 12 µs with 2 sets and 20 targets, 350 µs with 4 sets and 1000.

2026-12-24: M2.5.4 and M2.5.5 finished: a move ordered during a movement lock fails with `MovementLocked` and blames no target. M2.8, which closes M2.6 and M2.7: a plan that can no longer be done ends before its next action, without counting as a failure; no code for movement locks, as nothing locks movement. M2.11: `Relieve Need`, the scenarios and the 30 minutes (28 drinks, 14 meals, 7 rests, no need above 0.52, the same path in eight runs); another target is taken in the same update. M2.15: goals are scored first, then targets are looked for, so an agent with its needs met re-scores in about 0.5 µs instead of 14.7 to 370. Agreed: one fuller note per big task, and a finding gets code only if it can happen today.

2026-12-22 to 2026-12-23: M2.5.2 costs (one cost per action, distance costs, dominance pruning, lost targets, `IEcoLocomotion::IsAt`), M2.5.3 target priority, switching and failed targets, M2.5.4.1 the change to a cheaper plan, M2.5.5.1 and M2.5.5.2 blocked targets, M2.13 action effects (the gait is gone) and M2.14 UE 5.9. Enrique's audit of all the code found that no drink or meal ever finished, so a running plan now holds its goal's urgency. An audit of 9faecf3..7b4d80e found five bugs and opened M2.5.5. Comments say "agent". New: the close-task skill, the `guide-reader` agent, open-questions.md, and high as the piece-reviewer's default effort. Numbers, 2026-12-22: 20 actions 1.16e+06 plans per second, 50 actions 7.31e+05, 100 actions 5.33e+05.

2026-12-14 to 2026-12-21: Wander finished (the debug view's Move line, its world test, guides) and the locomotion task ticked, its unbuilt steps moved to M4, M6 and M8. The context-costs and targets notes settled, and M2.5.1 Targets built: the component, list and handles, `CanReach`, one selection per set of Target Kinds, each plan keeping its own targets, and the debug view's Targets section. Enrique removed the target's `Value` and every check for deleted tags. Fixed IDs for tasks and pieces. Two planning-chat audits, no bugs.

2026-12-09 to 2026-12-13: the executor task finished (debug view, C++ actions guide). Locomotion built: `IEcoLocomotion`, move ids, the NavMesh adapter with its world tests, and Wander's action. A followed target walking out of reach had read Arrived at the end of a partial path; it is `NoPath` now. Every unexpected warning fails a test, and test types are hidden from the editor's pickers. New: the `piece-reviewer` agent and README's hand-written diagrams.

2026-12-08 to 2026-12-09: planning-chat audits of 2c096d5..3f23a08, 3f23a08..8a567e3 and 8a567e3..e3896fa (no bugs; text fixes). Executor points 41-43: the store never frees or moves a creature mid-call (an apply that keeps one also keeps every add); a fact past the limit is reported once per build. LF line endings, with a one-time refresh for clones made before 3f23a08. Every ensure on a repeatable path also warns. Mutation restores use `cp`, since `Copy-Item` kept old timestamps. Last numbers: 202 tests passing.

2026-12-08: Executor pieces 3 and 4 (an out-of-range plan action fails; `Abort` ends the running action without a failure and waits when asked during the creature's own call; removal aborts first; GC references reported in code; the action context carries the subsystem and handle). Audits settled points 30-33 (a recently failed goal can take a free creature but not interrupt a running plan; a goal without a plan is skipped until its facts change; a running plan is dropped only when its goal is met or a better goal has a plan). The audit of b90be0b..2c096d5 brought points 37-40: store changes held until the outermost loop or removal ends (`FEcoAgentStore::HoldChanges`), `EcoAgentUpdate::Remove` returning whether the creature was alive, a pending add cancelled only by a handle with its generation, and `EndPlay` checking for a null world. Build scripts read `UE_ROOT`; `EngineAssociation` is "5.8". Last numbers: 189 tests.

2026-12-07: Executor piece 1 (satisfied facts turn false at their threshold, a met goal scores 0, the Actions guide page); the audit of b506625..d29fb81 settled points 20-21. Settings deny `git push` and attribution; the project-file hook; the close-milestone skill; Unreal MCP deferred to M6 (docs/notes/tooling-unreal-mcp.md). The playground moved to `docs/playground/`, published on GitHub Pages by its own workflow and linked from README, then polished after an Impeccable audit. Then points 22-29 test-first (satisfied-fact ids cached, NeedNotRelieved, NoPlan falls through goals above 0, a running plan kept unless a higher goal has a plan, a failed goal waits one re-score interval) and the subsystem wiring (`EcoAgentUpdate::Tick` runs one creature's frame; one shared scratch). Last numbers: 162 tests.

2026-12-04 to 2026-12-06: the plan executor built in reviewed pieces: the `FEcoAction` contract and Wait action, `FEcoAgentPlanning` turning a creature's actions and goals into planner data, `FEcoRunningPlan`, and `EcoPlanExecution::Tick` (f9ef029). A planning-chat audit settled points 14-19 (unknown ids, exclusive groups as parent tags, starting facts, satisfied facts with a threshold so goal facts become false again). The first fresh-eyes review (M1, docs/audits/m1-fresh-review.md) found two real bugs, fixed: RunTests.bat reporting success on a crash, and a negative budget crashing the editor. Renames to the `FEcoPlan…`/`…Definition` naming rule; README gained the "In development" line; REFERENCES.md lists only applied references. A naive playground first lived as a tracker tab and showed populations collapse without refuges. Last numbers: 140 tests; 20 actions 1.20e+06 plans per second.

2026-12-03: M2 needs, goal selection and the minimal debug view. Needs are subsystem-owned deficits from 0 to 1, evaluated when read, with one urgency curve (docs/notes/m2-needs.md). Goals score urgency × weight with inertia and fading discouragement, re-scored on a staggered timer (docs/notes/m2-goal-selection.md). The "EcoSim" Gameplay Debugger category shows needs and goal scores. The executor design note (docs/notes/m2-executor.md) and `FEcoPlanCursor`. User guide skeleton with Needs and Goals pages. References read for needs and the executor: Graham, Lewis, Ghallab et al., Jacopin's analytics talk, Côté, Anguelov, Ramsey, Subnautica 2. Last numbers: 104 tests.

2026-12-01 to 2026-12-02: M2 started with the action contract (docs/notes/m2-action-contract.md): true and false preconditions and effects, exclusive groups, the nullable `IEcoWorldCheck` asked only for flagged actions, costs of 0 or less unusable. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-26 to 2026-11-30: M1 finished and closed with its quiz (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). Regressive A* (docs/notes/m1-regressive-search.md), reusable scratch, a development-only trace, the benchmark and a 200-domain oracle test. Designers became the main users, with a user guide from M2. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-13 to 2026-11-25: M0 closed; M1 tasks 1-3 (RunTests.bat, fact registry, world state, type headers); README rewritten for plugin users with references in REFERENCES.md; CLAUDE.md gained the working agreement (small reviewed pieces, never push, re-read references when applied, the quiz, the Numbers line). Many talks and papers reviewed, takeaways in docs/references.md and the reading map. Lesson: sync the claude.ai Project before asking a planning chat for whole files, or it works from an old copy.

2026-10-28 to 2026-11-04: plugin skeleton (EcoSim, EcoPlanner, EcoSimEditor on `FDefaultModuleImpl`), Git with LFS, the M0 audit, docs/brief.md and design notes; genetics joined the core plan; C++ core with a thin Blueprint wrapper; Unreal's debug tools only.
