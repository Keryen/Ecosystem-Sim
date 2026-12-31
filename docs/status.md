# Session log

Newest first. Keep the last ~10 entries, each short: what was done (with commits), decisions, open questions added or settled, next task, numbers. The full list of open questions is open-questions.md; older entries are summarised at the bottom.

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

## 2026-12-25 (Planning-chat audit of M2.15; M2.11 closed)

**Done**
- The audit found no bugs. Gap 1: three details of the retry while the locomotion cannot tell (`EcoTargetLookup::LookAgain`) had no test. Gap 2: nor had looking only for the failed goal's sets (`EcoPlanExecution::ForgiveFailedTarget`). Four tests, no code changed; four mutations (188 to 191), each caught. Texts 1 to 3 applied in two guide pages and two comments.
- M2.11 is closed: studied, and its quiz done (Enrique).
- M2.15: quiz done. Two ideas of Enrique's from it have settled notes: M2.16 At the target, without a tag (notes/m2-at-target.md) and M2.17 Near ties between goals (notes/m2-near-ties.md).
- M2.16.1 At the target: `Build` makes one untagged fact per set of Target Kinds that an action is done at, beside the Arrival Fact tag. Seven mutations (192 to 198), each caught. Reviewed (high): no bug; its four design questions are settled (decisions.md).
- M2.16.2 The tag goes: Move To Target loses its Arrival Fact, and nothing is looked for before scoring any more except for a failed target. A walk to a target where nothing is done, with no effect of its own, logs a warning. The tests about the tag went with it, the others now say the same with Target Kinds. Seven mutations (199 to 205), each caught. An agent set up before must drop the tag from its Preconditions True. Reviewed (high): no bug. Three test gaps closed (a locked agent still knows it is at its target; the new warning when another place is in use; one test that could no longer fail removed) and two tooltips corrected. Two mutations (206 and 207), each caught.
- M2.16.3 Debug view: a target's line shows "(at its target)" beside the kinds while the planner counts the agent as there, instead of what the last selection found and the line with the fact's tag. Two mutations (208 and 209), each caught. Checked on screen in `DebugView`; the seven local check maps lost the old tags and play without warnings, except `DebugView`'s walk to a stone, where nothing is done. Reviewed (high): no bug; the test now tells a fact's id from its set's index (mutation 217, caught), and the text has a colour of its own (decisions.md).
- M2.16.4 Guides: no page names an Arrival Fact any more; the Actions, A first creature, C++ and debug view pages changed most. The Actions page also explains three warnings: an action done where no action goes, a walk to where nothing is done, and no room for the fact of being at a place. Guide test (`guide-reader`): ten findings applied, among them an Arrival Fact left in targets.md and a new section, Sending a creature to a place.
- M2.16 closed: quiz and audit done; its study is left (plan.md).
- Planning-chat audit of 8b370dd applied (M2.16, f3ee624, the first part of the test audit, the M2.18 note). No bugs. Gaps 1 to 3: four checks added to existing tests, no change in behaviour; four mutations (240 to 243), each caught. Text 1: no default captures left in the plugin's code outside its tests. Its Questions 1 and 2 change rules 3 and 4 of the M2.18 note (decisions.md); its Question 3 was already settled as rule 6.
- M2.5 ticked: it does what its "Done when" asks. One thing m2-executor.md left to it was never settled: an action that keeps failing although its goal has another way (now M2.18).
- M2.12 User guide closed. New page: Reading a creature from code; its examples, and the Go Home action now printed whole on the C++ page, were compiled in a game module and the first ones run in a test world. Guide test of the whole guide (`guide-reader`): its findings applied, except one outside the guide (the plugin's own description names species assets and off-screen populations, which do not exist yet) and small ones; none was a bug. What was wrong on the pages: Simulate opens the debugger from the viewport's Show menu, not with the key, and code that reads the running action or a fact also needs the `EcoPlanner` module. Measured: a Static Mesh added to a creature cuts the NavMesh under it, so it never moves, unless it doesn't affect navigation.
- Audit prompt given for the plugin code that no planning-chat audit has read: M2.5.4.2 to M2.5.5, M2.8, M2.11 and ten small commits.
- Planning-chat audit of that code (52eaf45) applied. Bug 1: an agent that uses up one target after another is no longer held back for one blocked target (notes/m2-blocked-targets.md, point 2). Gaps 1 and 2: tests for what ends a goal's row of failures. Gap 3: the scenarios fail when a need reaches 0.65, and a new one lives 10 minutes beside a blocked plant. Three texts fixed. Its possible question about a lock set during the order does not hold: `UPathFollowingComponent::RequestMove` checks the lock before it ends the old move. Seven mutations (210 to 216), each caught. Its Question 1, an action that keeps failing although its goal has another way, is now M2.18.
- M2.17.1 Near ties, the choice and its setting: a creature with no running plan also plans the goals that score at least the best one's score times (1 - `Near Tie Margin`), 0.1 by default, and follows the plan that costs least. The log warns about a margin that Current Goal Inertia cannot make up for. The older scenarios give the same numbers before and after; a new one has a rabbit about as hungry as thirsty take the nearer plant first. Nine mutations (218 to 226), each caught. Reviewed (high): no bug; Gap 1 and Text 2 fixed. Its Question 1 (Enrique took Option 2): a creature that leaves its plan for a better goal compares too, among the goals ranked above its current one, so a wandering rabbit also takes the nearer plant; the older scenarios again give the same numbers. Three mutations (227 to 229), each caught. Its Question 2 is rule 6 of the M2.18 note. That change reviewed too (high): no bug. Its three questions are settled (decisions.md): tied goals are not compared on the way to a target, which was tried in a throwaway copy and is looked at again in M5; a goal held back while busy stays out of a tie; and rule 6 has rule 4's three levels.
- M2.17.2 Near ties, the debug view: each tied goal says what its plan costs, until the next re-score, and the plan names the goals it beat until it ends (Enrique; decisions.md). Eight mutations (250 to 257), each caught. Checked on screen on the `Rabbit` map, in a separate copy. Reviewed (high): Bug 1 fixed, the winner no longer says that it costs least when another costs the same; Gaps 1 and 2 and Text 1 fixed. Its Question 1 (Enrique took Option 1): from M2.18.1, where a dearer plan can win a tie, the view says why each goal lost (the M2.18 note).
- M2.17.3 Near ties, the guides: a section in Goals with a worked example and the limits of the margin, a messages table there, and the tie's texts in the debug view page. Costs can now decide between goals, so three other pages and the tooltip of `Cost Per Distance` no longer say that they never do. Tested by the `guide-reader`: ten findings fixed, all wording; its eleventh is rule 6 of the M2.18 note. M2.17's three pieces are done; quiz done on 2026-12-26, its study postponed (Enrique), and its audit goes with that of M2.18.
- M2.18 Failed actions: note settled (notes/m2-failed-actions.md), after trying it in a throwaway copy, where the 536 tests passed. No code yet.
- Every property and function category starts with `EcoSim|` (Enrique; decisions.md): 49 lines in 12 headers, no change in behaviour. The guide names the sections as the editor shows them. Checked on screen on the three components, in a separate copy. Their sections now start open (`AutoExpandCategories`), checked the same way.
- Test audit of both modules (audits/m2-test-audit.md): its 16 gaps and three texts are fixed, and 54 tests that others cover are removed. Of 235 deliberate bugs, one went unnoticed, in a check of `MoveTo` that nothing could reach; the check is removed (decisions.md). The target-selection benchmark looks for targets again. 47 tests that shared a setup are merged into 20, and the same bugs still fail them; the hash of `FEcoWorldState`, which only its test used, is removed, and so is `IEcoWorldCheck`, which EcoSim never used (decisions.md), and the four tests of agents added or removed by an action that runs outside a hold. Such an action is now refused instead (notes/m2-executor.md, point 41): one test, and nine deliberate bugs (336 to 344), each caught. `EcoTargetTests.cpp` is split into five files. No question is open.

**Open questions**: five added, for M4 (what a Blueprint action needs for its target), M5 (another goal's actions rank a target; a target that failed for one action is avoided by all; comparing tied goals on the way) and M8 (looking for targets the agent cannot change to).

**Next task**: M2.17's study and quiz (close-task), then M2.18. Enrique does the postponed studies and quizzes (entry below and plan.md) while reviewing the code, in another chat.

**Numbers**: 458 tests passing, scenarios included (536 before the test audit). Benchmark TargetSelection, 2026-12-25: a re-score that looks for every set takes 12 µs with 2 sets and 20 targets, 350 µs with 4 sets and 1000; the others not run.

## 2026-12-24 (M2.5.5 Blocked targets, its last pieces; M2.5.4.2)

**Done**
- M2.5.5.3: while its movement is locked, an agent orders no walk and its goal is not held back; the NavMesh locomotion takes its queries from the engine's own (locomotion Option 2). Bug 5: the warning for a missing Ability System Component also comes for an agent with no locomotion. Gap 8: tests for a lock during a walk and for refusals that must not blame the target. Reviewed (max): three bugs fixed (a lock hid the target at hand behind one out of reach, and brought one within reach that is not; the reach test could end on another floor than the move), the fourth became M2.5.5.4.
- M2.5.5.4 A walk waits for the unlock: a move ordered while the agent's movement is locked waits, and one whose agent was moved off its path meanwhile is ordered again; the debug view's Move line says what a move waits for. It replaces what M2.5.5.3 made of a lock in the reach test. Reviewed (max): two bugs in the wait fixed (turning the component on ordered a walk nobody asked for; an unlock while the engine refused the order failed it as NoPath), three test gaps closed; a push back along the path is a documented limit.
- M2.5.5.4, the wait removed (Enrique; decisions.md): a move ordered during a lock fails with `MovementLocked` and blames no target; a walk under way still pauses and goes on. Three mutations (116 to 118), each caught.
- M2.5.4.2 Debug view of the cheaper plan: under the plan, how its rest compared with other ways at the last re-score, or why nothing was compared; and the last change of plan. Bugs 3 and 4 of the audit fixed (an action whose target failed read "no target"; a goal whose plan had just changed read "following its plan"), with their tests (Gap 7). Six mutations (119 to 124), each caught. Checked on screen on a local map. Reviewed (high): one bug fixed (the cost left missed the way to a target that failed recently), one test gap and two texts of the guide; the other way's actions have their own line. Three mutations (125 to 127), each caught.
- M2.5.4.3 Guides: changing to a cheaper way on the Actions, Goals, Targets and C++ pages. M2.5.4 and M2.5.5 have all their pieces.
- Guide test of M2.5.4 (`guide-reader`): 14 of its 15 findings applied, the last only in part (three planner warnings that only code calling the planner directly can cause stay out). One is a question about the code: a change of mind during a movement lock fails the walk (notes/m2-plan-checks.md, Question 5).
- Working agreement: one fuller design note per big task, settled before its first piece (decisions.md). The one for M2.6, M2.7 and M2.8 is settled, Option 1 on its five questions (notes/m2-plan-checks.md).
- M2.8.1 The check: `EcoPlanner::FindUnmetFact` says which fact stops the rest of a plan, and who needs it. Reviewed (high): no bug; two questions, Option 1 on both (Enrique): the goal is not checked, arrival facts never are (decisions.md). Seven mutations (128 to 134), each caught.
- M2.8.2 Using it: a plan whose steps left can no longer be done ends before its next action starts, or at a re-score on the way, without counting as a failure. Closes M2.6 and M2.7. Eleven mutations (135 to 145), each caught. Reviewed (max): one bug, only during a movement lock, left without code (below); three questions settled; a loop without a limit in one test and a missing check of the update's order fixed, and three texts. Mutation 152 caught; 153 stops the run with an engine assertion before that loop.
- M2.8.3 dropped (Enrique; decisions.md): no code for a movement lock, as nothing locks movement. New rule for reviews in CLAUDE.md: a finding gets code only if it can happen today or with a normal designer setup.
- M2.8.4 Debug view: the Last lost target line becomes Last stopped plan, with why, also for a fact; the Plan line says when a plan was just stopped. Checked on screen on a local map (a target gone; the texts for a fact only in tests). Two mutations (154 and 155), each caught. Reviewed (high): no bug or question, three texts fixed; mutation 156 (the update compares a plan before stopping it) caught.
- M2.8.5 Guides: when a plan can no longer be done (Actions), what happens when a target disappears (Targets), Last stopped plan (the debug view), and what it means for a C++ action. The precondition tooltips say that the facts are needed when the action starts. M2.8 has all its pieces.
- Guide test of M2.8 (`guide-reader`): its 14 findings applied, all in the pages; none was a bug. New on the pages: what to do when a need keeps growing back before a plan can finish, where to see that a better goal took over, and that an action done at a target runs where the creature stands. The planner's three warnings stay out, as before.
- M2.11 Graybox test: design note settled, Option 1 on its six questions (notes/m2-graybox.md).
- M2.11.1 Relieve Need: the built-in action that lowers a need, for drinking, eating and resting, with its guide section. Reviewed (high): no fault in how it runs; a missing need now warns in the log, the Done At texts are corrected, and one test covers every way of ending (Enrique: settings are validated in M4). Six mutations (157 to 162), each caught.
- M2.11.2 Scenarios: the rabbit in code, set up on its component as a designer would, and four short world tests (`EcoSim.Scenarios`) with upper limits in simulation time; a diary of the actions it starts says what broke. Reviewed (high): no bug; one test gap closed (a meal cut short keeps what was eaten) and one comment. Six mutations (163 to 168), each caught.
- M2.11.3 Thirty minutes: the same rabbit, with two waters and two plants, lives for 30 simulated minutes (`EcoSim.Scenarios.LivesForThirtyMinutes`): 28 drinks, 14 meals and 7 rests, no need above 0.52, no failed plan; exactly the same path in eight runs. The scenarios run once at the end of each piece, next to the full suite (CLAUDE.md, RunTests.bat). Three mutations (169 to 171), each caught. Reviewed (high): no bug that happens today, a possible one is in open-questions.md; its two questions are settled (Enrique; decisions.md): the run also fails if the rabbit stays 15 seconds in one place (6.3 s measured) or a plan is stopped on the way (none is). Mutations 180 and 181, each caught only by its new check.
- M2.11.4 On screen: the same rabbit on four local maps, one per point of the note; what was seen is in notes/m2-graybox.md. The rhythm and Sense Range stay as they are; a rabbit spawned in the air recovers by itself. One lead for M5 is in open-questions.md. Reviewed (high): no bug; Gap 1 closed (the 30 minutes also fail if a drink, meal or rest is cut short by another goal; mutation 182, caught only by the new check), two texts fixed. Its two choices are settled (Enrique; decisions.md): a failed goal still may not interrupt a fallback early; the other is M2.11.5.
- M2.11.5 Another target at once: when a target fails and another target or way is left, the agent goes for it in the same update, instead of starting a Wander for half a second. Checked on screen on the same map. Three mutations (183 to 185), each caught. Reviewed (high): no bug; two test gaps closed (another way is also taken at once; a test of the time limit had stopped testing it), two texts fixed, one gap and one question in open-questions.md. Mutations 186 and 187, each caught.
- Guide test of M2.11 (`guide-reader`): its 16 findings applied, the last only in part (the planner's three warnings stay out, as before); none was a bug. New page: A first creature, the rabbit of the scenarios with every setting. New on the pages, measured in a test world: a target's own solid mesh can put it out of reach (a block 40 cm wide), and what an empty Satisfied Fact or a missing Arrival Fact does, both silent (for M4's validation, open-questions.md).
- M2.11 studied (Enrique) and ticked, 2026-12-25. No audit of its own: M2.15's audit checks M2.11.5 together with M2.15, and the other commits join the next audit. For M2's close: whether one rabbit on flat ground with one random seed is enough proof.
- M2.15 Targets chosen goal by goal (Enrique's idea; notes/m2-target-selection.md), in another chat. M2.15.1 to M2.15.3: goals are scored first, then an agent looks for targets only for the goal it is about to plan. An agent with its needs met re-scores in 0.35 to 0.55 µs instead of 14.7 to 370. Each piece reviewed (high), no bug left; mutations caught.
- M2.15.4 Debug view: a target line not looked for says what became of the best goal that can use it, in grey; Other actions lists only what the plan's goal can use. Checked on screen on two local maps. Reviewed (high): Bug 1, older than the piece (a goal with no Required Facts read "no goal above 0 has a plan"), Gap 1 and Text 1 fixed. Seven mutations (181 to 187 of that chat), each caught.
- M2.15.5 Guides: when a creature looks for targets, and what "not looked for" means; the Sense Range tooltip. Guide test (`guide-reader`): eleven of its twelve findings applied, none a bug; the last is an open question (two target components on one actor). M2.15 has all its pieces.

**Open questions**: a failure forgiven for another set's sake; reactions in M5; what a walk refused for a lock costs its goal (open-questions.md).

**Next task**
- Postponed (Enrique): the study of M2.15; its quiz was done on 2026-12-25.
- Postponed (Enrique): the study, audit and quiz of M2.8 with M2.6 and M2.7.
- Postponed (Enrique): the study, audit and quiz of M2.5.4 with M2.5.5.
- Postponed (Enrique): the studies and quizzes of M2.5.2 and M2.5.3 (entry below).

**Numbers**: 522 tests passing, and the 5 scenarios (the 30 minutes in 12 s); benchmarks not run, last results in the entry below.

## 2026-12-23 (M2.5.2.6 Arrival fact)

**Done**
- M2.5.2.6.1 Standing at a place (7e82534, 1a4b42b): `IEcoLocomotion::IsAt`. Reviewed (high and extra-high; two bugs with one cause, fixed): a walk can end short of its target's reach, so the place the last move arrived at counts until the creature leaves it. That memory was removed later the same day (Enrique; decisions.md): `IsAt` is the engine's own check, and stopping short is a known limit.
- M2.5.2.6.2 Arrival fact (aec56c1): `Arrival Fact` on Move To Target, true while the creature stands at the target chosen for the action's Target Kinds; targets are selected before goals are scored. Reviewed (high and extra-high; no bug reachable with the built-in actions): six test gaps closed; its four questions are settled (decisions.md), two of them with a warning in `Build`.
- M2.5.2.6.3 Debug view (dd84523): a target line says "at it", with the arrival facts and their values under it. Reviewed (high; no bugs): one test gap and the guide's wording. Checked on screen on the local map.
- M2.5.2.7 Guides: Move To Target and the arrival fact on the Actions page, lost targets on the Targets and Goals pages, arriving at a target on the Movement page (which also still gave the old partial-path rule), costs, targets and `IsAt` in the C++ guide. M2.5.2 has all its pieces.
- Guide test of M2.5.2 (`guide-reader`): 16 of its 17 findings applied in full, the other (warnings that don't name the creature) as a note on the page, since M4 already plans the code side. New on the pages: two ways to one goal compared by cost, a pond as targets on its shore, the debug view's met line, what a locomotion's `MoveTo`, `Stop` and `EndPlay` must do, adding a creature from C++.
- The fact lists of actions and a goal's Required Facts offer only tags under Fact in their pickers (Enrique).
- M2.9 Locomotion (Enrique: use what the engine has): the component stays without the engine's move task, which was tried and dropped; `DidMoveReachGoal` tells whether a move reached its goal (decisions.md).
- The effort trial of the piece-reviewer is done: high is the default (decisions.md).
- M2.5.3.1.1 Target priority: each action ranks its targets (`FEcoAction::GetTargetPriority`, Enrique's design); the selection takes the highest, then the nearest. Reviewed (high): one bug, fixed, and three test gaps closed; its three questions are settled. The walk ranks by a curve the designer sets, `Priority By Distance`: a curve type, an input range and an output range (Enrique).
- M2.5.3.1.2 The switch: while it walks, a creature changes to a target better by more than the goal's `Target Inertia` (1.5), in the same plan; `FEcoAction::AcceptsNewTarget` says which actions allow it, Move To Target among them. Reviewed (high): two bugs, fixed, and five test gaps closed. The inertia grows with each change of a walk, so turning back and forth ends, and a target out of reach has none (Enrique).
- M2.5.3.1.3 Agent location: the agent's state holds where it stands, taken from its actor at each update and kept without one; it no longer comes from the locomotion (Enrique). Reviewed (high): no bugs, two test gaps closed, its questions settled.
- M2.5.3.2 Failed targets: a target an action blames for its failure (`FEcoActionResult::TargetFailed`) is tried last for `Failed Target Seconds`, also when switching during a walk. Reviewed (high): one bug, fixed (Enrique: only failures the action blames on the target count), three test gaps closed, its question settled.
- M2.5.3.3 Debug view: a chosen target's priority and whether it failed recently, the list of failed targets (action, reason, how long ago), and the last switch with both priorities and why. Checked on screen. Reviewed (high): one bug, fixed (a move refused because of the agent blamed a good target), two test gaps closed, its three questions settled.
- M2.5.3.4 Guides: how targets are ranked, changed on the way and given up on, for designers (Targets, Actions, Goals) and programmers (`GetTargetPriority`, `FEcoPriorityCurve`, `AcceptsNewTarget`). M2.5.3 has all its pieces.
- Guide test of M2.5.3 (`guide-reader`): 11 of its 14 findings applied. Left: a first-creature walkthrough and a stand-in for eating (both for when the actions that use targets exist), and a planner message only NaN can cause. One new open question: a blocked target and another way to the goal.
- Playground: a rule to switch off the animals' memory of water (notes/playground-water-memory.md); the map is higher on the page. `RunTests.bat` runs `EcoSim.Locomotion` by default too.
- M2.5.4.1 Cheaper plan, the comparison and the change: on its way, a creature leaves its plan for another way to the same goal that costs clearly less than what is left (`EcoPlanExecution::ChangeToCheaperPlan`; `Cheaper Plan Margin` on the goal). Enrique took Claude's leans on the note's five questions (decisions.md). Reviewed (high): two bugs, fixed (an arrival fact about another target let a creature eat from afar; a margin of 0 never grew), four test gaps closed, its three questions settled.
- Reviewer agents check references against the original sources (decisions.md).
- Audit of 9faecf3..7b4d80e (four reviewers: decision logic, edges, design, engine reuse): five bugs, eight test gaps, eight design questions and a design critique, each checked against the code. Enrique took Claude's leans. It opens M2.5.5 Blocked targets (notes/m2-blocked-targets.md).
- M2.5.5.1 Another target or way first: a blocked target no longer holds its goal back while another target or another way to the goal is left. Reviewed (high): two bugs, fixed (a goal whose targets are all blocked could interrupt every other plan forever; a locomotion that cannot tell counted as nothing left), one test corrected, its two questions settled, a narrow third bug left as an open question.
- M2.5.5.2 A met goal's plan holds no other goal back (Bug 2 of the audit), with tests for which target changes count and for an old action that removes the new plan's target. Reviewed (high): no bug in it, one beside it fixed (a goal met without its plan finishing kept its old failures), two test gaps closed, its question accepted as a known limit.
- Comments and tooltips in the plugin say "agent" instead of "creature" (Enrique).

**Open questions**: one for M2.6, an arrival fact that turns false while its action runs (open-questions.md).

**Next task**
- M2.5.5.3 Movement queries (notes/m2-blocked-targets.md).
- M2.5.4.2 Debug view of the cheaper plan, then M2.5.4.3 Guides (notes/m2-cheaper-plan.md).
- Postponed (Enrique): the study and quiz of M2.5.3 (close-task skill, from step 2: the reading guide).
- Postponed (Enrique): the study and quiz of M2.5.2 (close-task skill, from step 3; range 300af41 to M2.5.2's last commit).

**Numbers**: 481 tests passing; benchmark `Agent.CheaperPlan`: the comparison adds 1 µs to a re-score with 10 actions, 3 µs with 50, 12 µs with 50 in a wide search; the 6 others not run, last results from 2026-12-22.

## 2026-12-23 (Planning-chat audit of 2965864..9faecf3)

**Done**
- The audit found no bugs and no gaps, one design question and eight text fixes; each checked against the code or the 5.9 source, and the text fixes applied. The Move Effect warning names the actor its Ability System Component acts for, not the component's owner; the missing-component warning says the creature had none when it began play.
- Open questions: two settled ones and two corrected in decisions.md removed; no line numbers.
- Question 1, a blocked creature never reads Stuck while its target's stored location keeps changing: settled in the Targets guide (Enrique chose Option 1; decisions.md).
- The two walking actions keep a `MoveId` and a `MoveEffectHandle` (Enrique's renames).
- Testing runs less often, and on-screen checks are Claude's when it can reach the editor (trial); rules in CLAUDE.md.
- Unreal MCP in use (notes/tooling-unreal-mcp.md). First on-screen check, on a local map: the debug view draws every section, with costs, targets, last failure and last lost target; Other actions wraps inside the window. Nothing to fix.
- Guide pages are tested by a fresh agent once per big task (new `guide-reader` agent; Enrique).

**Next task**
- M2.5.2.6 Arrival fact (notes/m2-costs.md).

**Numbers**: 398 tests and 6 benchmarks passing; benchmarks as on 2026-12-22.

## 2026-12-22 (M2.5.2 Costs up to M2.5.2.5.2; M2.13 Action effects; M2.14 UE 5.9; Enrique's audit of the plugin code)

**Done**
- M2.5.2 Costs: design note (notes/m2-costs.md), seven steps.
- M2.5.2.1 Costs in the planner: `FEcoPlanRequest::Costs`, one cost per action, used by the check, the heuristic and the path cost. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): a left-out action's cost is not checked; the cost warning gives the cost and where it came from; three test gaps closed.
- M2.5.2.2 Search pruning and endings: a state already reached with no more actions at no higher cost is skipped; `NodeLimit` and `DepthLimit` replace `BudgetExhausted`. A species-like benchmark: three needs went from no plan at 256 nodes to a plan at 153. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): a depth cut counts only when it hides a new state; four test gaps closed.
- M2.5.2.3.1 Costs in the plan update: `Cost Per Distance` on `FEcoAction`, for the action that travels to a target; `FEcoAgentPlanning::GetActionCost`; the plan update gives the search one cost per action when distances count, and then does not remember a search that hit the node limit.
- Reviewed (piece-reviewer on M2.5.2.3.1, extra-high; no bugs; Enrique took Claude's leans), fixed with M2.5.2.3.2: a test for a target against an action with none; the note on plans with two targets; a species benchmark with far targets (211 of 256 nodes for three needs); the planner's cost warning; what architecture.md says of failed searches.
- M2.5.2.3.2 Cost function on actions (Enrique's design): `FEcoAction::GetExtraCost` replaces the shared `Cost Per Distance`, which moves to the move-to-target action (M2.5.2.5) as a cost per centimetre; a search that hit the node limit is remembered with its costs. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): the cost context gives the subsystem; three test gaps closed.
- M2.5.2.3.3 Costs in the debug view: the running plan keeps what each step cost when it was made; the view shows the plan's total and each step's cost, in two parts when the action added to its Cost; guide page updated. Reviewed (piece-reviewer, high; no bugs; Enrique took Claude's leans): a step with no kept cost says so; what the other actions cost joins the view with M2.5.2.5; two test gaps closed.
- M2.5.2.4 Lost target: before each call of a running action, a plan whose target is gone ends as an abort, with nothing discouraged, and the same update plans again; the debug view shows the last lost target; guide page updated. Reviewed (piece-reviewer, max; no bugs; Enrique took Claude's leans): an action that uses up its target too early returns Running; four test gaps closed.
- M2.5.2.5.1 Move-to-target action: `FEcoAction_MoveToTarget` walks to its target's stored location and adds `Cost Per Distance` (0.001 per centimetre by default) to its cost; `FEcoAction::NeedsTarget`, and a warning for such an action with no Target Kinds; a new failure reason, `NoTarget`. Reviewed (piece-reviewer, extra-high; one bug; Enrique took Claude's leans): a target moved during the walk is now followed; three test gaps closed.
- M2.13 Action effects (Enrique's design): `EcoAbilitySystem` applies and removes Gameplay Effects on a creature; Wander and Move To Target have a `Move Effect` while it walks; the gait is removed; EcoSim depends on GameplayAbilities; guides updated. Reviewed (piece-reviewer, max; one bug, the stack limit, now a documented rule; Enrique's answers): the creature's Ability System Component is found once and kept, and a Move Effect that is not Infinite warns; four test gaps closed.
- M2.5.2.5.2 Costs of the other actions: the running plan keeps what every action cost and which had no target, and the debug view lists those the plan does not use; guide page updated. Reviewed (piece-reviewer, high; one display bug; Enrique took Claude's leans): lines break at the screen's width and the list is drawn last; two test gaps closed. How the list draws has not been checked on screen.
- M2.14 Switch to UE 5.9: project, scripts, hook and docs; build settings V8. One engine warning the tests expected is gone, and `RemoveEffect` no longer asks a handle for its component, which 5.9 answers with an ensure once the actor is gone.
- Variable names keep `Id`, `Handle` and `Component` where the short name is ambiguous (Enrique; coding-standards.md): `FEcoActionContext::TargetHandle`, `FEcoRunningPlan::TargetHandles`, `CurrentMoveId`; the cached Ability System Component is `FEcoAgentState::ASC`.
- Enrique's audit of all plugin code at 7d5ceb9, made with Opus 5.6. Bug 1: an action that lowers its need as it runs was cut short by any rival, the fallback included, so no drink or meal finished in 30 simulated minutes; a running plan now holds its goal's urgency, which can rise but not fall. Gap 1: creature handles and the store's definitions passed by value. Questions 1 and 2 recorded.
- Prompt audit of our Claude setup (Enrique ran `/doctor`): the fresh-eyes reviewer starts without CLAUDE.md and has no limit on findings; the open questions have their own file; no session links in commits.
- The quiz runs per big task, after Enrique's own study of its code (new close-task skill; Enrique). M2's tasks finished before today have had neither yet: one follows each big task that closes, in the order listed in plan.md.

**Decisions** (also in decisions.md): the M2.5.2 note's; the held urgency, replacing executor point 33's rule; effects and abilities as the way to tell other layers what a creature does (M2.13); UE 5.9 only (M2.14); components found once; handles by value; what a failed search with distance costs remembers, and dominance pruning in M2.5.2.2.

**Open questions**: the full list moved to open-questions.md.

**Next task**
- M2.5.2.6 Arrival fact (notes/m2-costs.md).
- Enrique's hand checks (unchanged from 2026-12-11). Karlsson watched on YouTube (2026-12-14): his half-shoulder-width radius waits for the creature-size question before guide step 5 cites it and Karlsson joins REFERENCES.md.

**Numbers**: 398 tests and 6 benchmarks passing, on UE 5.9. Benchmark: 20 actions 1.16e+06 plans per second, 50 actions 7.31e+05, 100 actions 5.33e+05; species-like, three needs 4.63e+04, with far targets 3.56e+04 (2.3e+04 and no plan before pruning).

## 2026-12-14 to 21 (Wander 3c, 3d and their reviews; locomotion task done; its planning-chat audit)

**Done**
- `MakeEngineRequest` renamed `MakeAIMoveRequest` (Enrique: no "Engine" in our names; coding standard).
- Wander 3c: `IEcoLocomotion::GetLatestMove` (from `FEcoMoveTracker::GetLatest`), and the debug view's Move line (`Move 12  Moving`, `Failed, Stuck`, `none yet`, `no locomotion`), serialized for networked viewers; the debug-view guide page explains it and how to spot order spam. Anguelov ch. 12 re-read (12.7: order-spam detection). Three tests; three mutations, each caught.
- Review of 3c (piece-reviewer, max; no bugs; Enrique took the leans): the move's path read from path following, the query's arrival warning, the `NoNavMesh` and bump wording. Three tests (one replaces `RandomPointsNeedAStep`); five mutations, each caught.
- Wander 3d: Wander's world test on the NavMesh, the sampling-filter test (the test world can hold a patch of a test nav area), the Wander tooltips and the `IEcoLocomotion` point-query contract; the designer Actions page (Wander), the movement page's reasons (`NoReachablePoint`, `OffNavMesh`, `NoLocomotion`), and the C++ page's Moving the creature and Writing a locomotion sections. Four mutations, each caught.
- Review of 3d (piece-reviewer, max; no runtime bug; Enrique took the leans): the test patch uses the engine's obstacle area (a test area class would be saved into host levels); the Wander world test counts refused orders and ends Wander mid-walk; new `TargetBackInReachArrives` (corrects the 3c note's "no test can tell"); guide fixes (custom AI controllers, radii just above the arrival, failed searches show only as the last failure, ids from another locomotion, what randomness changes). Four mutations, each caught.
- Locomotion task ticked in plan.md, with what is not built yet.
- Planning-chat audit of the locomotion task (977fa5a..a158028; no bugs): both test bases also override `SuppressLogErrors` (the project setting would drop elevated warnings and real errors); log-table legend and two rows; "is destroyed" instead of "leaves play" for a lost locomotion; the arrival distance stated with its 1.1 factor; the timing comment in `TargetBackInReachArrives`; open questions updated with the planning leans.
- The locomotion task's unbuilt steps moved in plan.md (Enrique took the planning lean): context in the request to M6's foxes task, the radius fallback to M4's traits task, corridor-only repaths and async queries to a new M8 task, Locomotion at scale.
- Context-costs design note (docs/notes/m2-context-costs.md): all points settled (9a: targets within a `Sense Range`, no traces; 9c: no angle or line-of-sight filter in M2); Conway's and Higley's decks re-read, Dill's (GDC 2014) and Martin's (GDC 2025) slides read, the 5.8 AI Perception source checked for point 9. plan.md's task and architecture.md's target rule reworded to match.
- Targets note for piece (a) (docs/notes/m2-targets.md): settled on Claude's leans; Evans 2011 and Nightingale re-read; the engine's hierarchical reachability test found (corrects the Kogelnig note in references.md).
- Targets a1: the target component, list and handles. Review of a1 (piece-reviewer, max; no bugs; Enrique took the leans): `Value` at or below 0 and unknown kinds are no targets, parent matching for kinds, target pivots on walkable ground; three test gaps closed.
- Enrique then removed the target's `Value`: M2 scores distance alone, and each kind of entity's data becomes a typed struct in M5's resources task (Evans 2011 leaves REFERENCES.md until then). New coding-standard rule: every edited number is clamped to what it means.
- DQ2 settled (Enrique chose option A, as Smart Objects): the target component's `Update Location` (Blueprint-callable) writes where the actor is now into the list (`SetTargetLocation`, `FEcoTargetList::SetLocation`); targets never follow their actors on their own. Two tests; two mutations, each caught.
- Review of Update Location (piece-reviewer, high; no bugs; Enrique took Claude's leans, 2026-12-15): the list test also moves a later slot (a write to slot 0 passed before; now caught); the no-handle comment and the tooltip name every case. Into the targets note: a3's debugger line shows how far a target's actor is from its stored location (development builds), the guide names physics and attached actors; piece (b)'s move goes to the stored location.
- Targets a2 split in two (Enrique took Claude's leans on its details; targets note): a2a `IEcoLocomotion::GetLocation` (the pawn's nav agent location) and `CanReach` (Reachable, Unreachable or CannotTell; the NavMesh adapter projects both ends, then the engine's hierarchical test; new reason `TargetOffNavMesh`), the fake's answers, the C++ guide's locomotion section. Eight tests; four mutations, each caught.
- Review of a2a (piece-reviewer, max; Enrique took Claude's leans, and chose the pawn's location everywhere): the height compensation counted twice in `CanReach`'s projections (a new test raises it; red before the fix); a full search when cluster links are compiled out; the pawn's `GetNavAgentLocation` in `CanReach`, the point query and the setup check; a strip of excluded area across the test ground catches a path test that drops the controller's filter (mutation caught). Comments say a cluster test only proves connection. Into the note: a2b refuses answers with no reason; a3 reselects after CannotTell at the next update, and gets a table of reach reasons.
- Targets a2b: `FEcoTargetList::Select` (nearest target of a kind or a kind under it, closer than the range, reachable; stops at CannotTell; keeps the nearest unreachable and counts the tests; refuses a reach answer with no reason). `Sense Range` moved to a3, where it is first read. Ten tests; six mutations, each caught, after one exposed a weak test (exact kind matching passed `KindsUnderTheKindCount`, now fixed).
- Review of a2b (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): an outcome enum on the selection; `NoneOfKind` apart from `NoneInRange` (with the nearest distance); `MissingReason` for reach answers without one, CannotTell included; empty kinds refused by `Select`, kinds missing from the project's tags by `FEcoTargetList::Add`; candidates copied before the reach tests; the warning names the creature. Into the note: keeping the current target is a3's rule. Three new tests, two extended; five mutations, each caught by its own test.
- Targets a3 split in three (Enrique took Claude's leans; targets note): a3a selection on the creature, a3b actions left out of the search and the plan's targets, a3c the debugger line and guide pages.
- Targets a3a: `Target Kind` on actions, `Sense Range` on the agent component, the creature's target kinds (unknown kinds warned about and never selected), one selection per kind at every re-score, kept on the creature; after CannotTell the selection alone runs again at each update until its outcome changes, which re-scores at once. Seven tests; eight mutations in three rounds, each caught.
- Review of a3a (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): unknown kinds read `UnknownKind`; no retry for a CannotTell without a reason; the target list required; a warning for a negative Sense Range (the root Target kind means any target, with no warning: Enrique); three test gaps closed (two of the reviewer's mutations passed before, now caught); the wrong `MatchesTag` reason corrected in the comment, the note and decisions. Four new tests, two extended; six mutations in two rounds, each caught.
- Enrique reverted the review's unknown-kind handling (overengineering: tags change only in the editor, and the engine warns on load; an unknown kind now reads NoneOfKind) and the root-kind warning (the tooltip states the rule). Every specific example removed from comments, tooltips, warnings and errors across the plugin (new coding-standard rule).
- Deleted tags (Enrique chose option A after an audit of every tag check): no EcoSim check anywhere. The target component no longer refuses a kind the project's tags lack, and `FEcoTargetList::Add` refuses only an empty kind; the engine's load warning and `MatchesTag`'s own ensure report a deleted tag, as they already did for fact tags in exclusive groups. The component's warning for no Kind stays.
- Targets a3b split in two (a3b1, a3b2). a3b1: actions whose kind has no chosen target are left out of the search (`FEcoPlanRequest::LeftOutActions`, folded into the search's unusable actions; flags of another size warned about and ignored); each action's kind index on the creature's planning data; the no-plan record also keeps the left-out flags, so a target found re-plans a goal whose facts did not change (skip renamed "nothing changed"; debug-view and goals guide lines updated). Four new tests, one extended; eight mutations, each caught.
- Review of a3b1 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): four test gaps closed (each a mutation every test passed, now caught); empty left-out flags for a creature with no target kinds; the Target Kind tooltip, `UpdatePlan`'s comments and two guide lines corrected. The switching constraint for (c) and (d) recorded on context-costs point 7 (Enrique raised separate actions per kind competing).
- Target kinds as a set (Enrique, after asking how an action limits the kinds it selects): `Target Kinds`, a tag container, replaces `Target Kind`; `FEcoTargetList::Select` takes the set and matches any of it (`MatchesAny`); `FEcoAgentPlanning::TargetKinds` lists each distinct set once. Two new tests, the rest moved to sets; four mutations, each caught.
- Review of the kind sets (piece-reviewer, high; no bug from editor data; Enrique took Claude's leans): sets copied through `AddTag` in `Build` (a set built in C++ with a repeated tag could merge into another); two test gaps closed (each a mutation every test passed); the `Select` warning, its C++ guide row and the note's old bullets corrected; the tooltip says actions sharing a target name the same set. Enrique: targets that give more energy should be preferred, through point 3's cost-over-worth score with M5's resource data.
- Targets a3b2: a plan keeps one target per set of kinds, chosen when it is made (`FEcoRunningPlan::Targets`), and an action reads its own (`FEcoActionContext::GetTarget`, a field since its review); a later selection does not move them, and an aborted action's End still reads its own. Three tests; six mutations, each caught (one only after the abort test also checked that the new plan holds none of the old plan's targets).
- Review of a3b2 (piece-reviewer, max; no bugs; Enrique took Claude's leans): the target is a context field the executor fills (`FEcoActionContext::Target`) instead of `GetTarget()`, so hand-built contexts in action tests can carry one; two test gaps closed (each a mutation every test passed); the `Targets` comment and the note's "while the target exists" corrected. For the costs piece: a lost target re-plans without discouraging its goal, and `Build` warns about an action that needs a target but names no kinds.
- Fixed IDs for tasks, pieces and steps (Enrique's suggestion, Claude's lean on the details): M2's tasks numbered M2.1 to M2.12 in plan.md; context costs and targets is M2.5, its pieces M2.5.1 to M2.5.4, the targets steps M2.5.1.1 to M2.5.1.7 (both notes map the old names); options are numbered, review findings are Bug, Gap, Question and Text n. Replaces "tasks by name, never by number" (decisions, superseded); CLAUDE.md says how to use them.
- M2.5.1.7 Targets: debugger section: a Targets section in the debug view, one line per set of kinds (the target chosen at the last re-score and its distance, or why none was with its numbers; the plan's target when it differs; an actor away from its stored location); the debug-view page explains it. Four new tests and the serialization test extended; seven mutations, each caught. a3c split in two: M2.5.1.7 and M2.5.1.8.
- M2.5.1.8 Targets: guides: the designer Targets page, the Target Kinds row on the Actions page, the C++ guide's "Working on a target". M2.5.1 Targets is done.
- Review of M2.5.1.7 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): NoneInRange names its nearest target (with drift); one retry rule shared by the update and the debug view's heading; debug code behind `WITH_ECOSIM_DEBUG`; a reused-slot case in the plan-target test; three debug-view texts and two targets-page rows corrected.
- Comment lines at most 120 columns, broken into balanced lines at sentence or clause boundaries (Enrique; coding standard); every source file rewrapped by script (words unchanged, checked).
- Planning-chat audit of M2.5.1 Targets (c3eb7ac..8acc844; no bugs; Enrique took Claude's leans): for M2.5.2, the executor re-plans without discouraging when the plan's target handle finds nothing (a move failing toward a target that exists stays a failure); a derived arrival fact per set, named by the move's `Arrival Fact`; targets bound when the plan is made (the "bound when the action starts" records changed); effective costs checked in the search, a rate per metre; BudgetExhausted not remembered with distance costs. For M2.5.3: the move's switching contract and `FEcoTargetList::Measure`. Wording fixes in the notes and decisions.md; the guides keep a lost target as a failure until M2.5.2 builds the new rule.

**Decisions**: the 3c review's two change lines, the 3d review's (test code uses engine nav areas only), the audit's (`SuppressLogErrors`), where the locomotion task's unbuilt steps went, and targets (context-costs note, points 1-8, then point 9 as change lines), and targets piece (a) (targets note), removing the target's Value, Update Location and its review, a2's details and their review, a2b and its review, a3's details and the a3a review, and clamping every edited number to its meaning, in decisions.md.

**Open questions**: moved to the newest entry.

**Next task**
- Enrique's hand checks (unchanged from 2026-12-11). Karlsson watched on YouTube (2026-12-14): his half-shoulder-width radius waits for the creature-size question before guide step 5 cites it and Karlsson joins REFERENCES.md.
- M2.5 Context costs and targets: M2.5.1 Targets (notes/m2-targets.md) done; next M2.5.2 Costs (distance costs in the search and the move-to-target action; context-costs note), which takes the review of M2.5.1.6's lean (`Build` warns about an action needing a target with no Target Kinds) and the M2.5.1 audit's outcomes (context-costs note, points 4-6 and 8).

**Numbers**: 343 tests and 5 benchmarks passing. Benchmark (re-run after a3b1, planner unchanged since): 20 actions 1.16e+06 plans per second, 50 actions 7.42e+05, 100 actions 5.52e+05, within a few percent of the last run.

## 2026-12-13 (Review of Wander 3b)

**Done**
- Review of 2da4d3d..a4d8957 (piece-reviewer, max: the range holds the 3a fixes to `OnRequestFinished`; Enrique took the leans or chose). A move short of its goal is told from its own path, so another listener's instant move can no longer make it read Arrived (the 3a `Interrupted` case is gone). The point query skips points a default move reaches without a step, so a radius within the creature's arrival finds none instead of standing it still. `NoNavMesh` is a setup reason for moves and queries, warned once; three world-free tests that relied on a world without a NavMesh moved or changed. `static const FName` for the radius warning key; `End` with no locomotion is tested; Wander's Radius only refuses negatives; tooltips on the retry pause and Min above Max. Wording: the bump claims in the adapter and Wander notes and reference-usage.

**Decisions** (also in decisions.md): the review changes above; `OffNavMesh` still fails Wander at once; NaN is not checked (coding standard).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique's hand checks and Karlsson slides 6-9 (unchanged from 2026-12-11).
- Wander 3c: the debug move line; then 3d: Wander's world test, the sampling-filter test, tooltips and guides (the movement page's reason table gains `NoLocomotion`, `NoReachablePoint` and `OffNavMesh`).

**Numbers**: 275 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-12 (Wander 3b: the action)

**Done**
- `EcoPlanner.h` moved to the planner's Public folder, `LogEcoPlanner` exported; `WarnOnce` folded into its callers (Enrique; coding standard: a longer body over many small functions).
- Wander 3b: `FEcoAction_Wander` with its instance data, and the standard reason `EcoMoveFailure::NoLocomotion`. Settled with Enrique (docs/notes/m2-wander.md, "Settled for 3b"): a point within arrival reach is accepted, `NoLocomotion` is a standard move reason, the first move is ordered at Start, only the standard reasons are retried. The fake locomotion answers the point query with answers the test sets, and records each radius asked and each order's id. Eight world-free tests (EcoSim.Actions.Wander); red first, all eight failed; eleven hand mutations, each caught.

**Decisions** (also in decisions.md): the four 3b points above; extract a function only when several places call it or it needs its own test.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique's hand checks and Karlsson slides 6-9 (unchanged from 2026-12-11).
- Wander 3c: the debug move line; then 3d: Wander's world test, the sampling-filter test, tooltips and guides (the movement page's reason table gains `NoLocomotion`, `NoReachablePoint` and `OffNavMesh`).

**Numbers**: 273 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-11 (Unexpected warnings fail tests; Wander 3a)

**Done**
- Every plugin test fails on a warning it did not expect: `EcoSimTests::FTestBase` and `EcoPlannerTests::FTestBase` override `ElevateLogWarningsToErrors`, and all 257 declarations use `IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST` with their module's base (docs/notes/m2-test-warnings.md; coding standard updated). The first run brought out no unexpected warning. The 2d mutation without the request-id check now also fails IslandFailsWithNoPath, which hits the same refusal as ControllerFilterIsUsed once its ensure is used up and passed before. Closes T2 and T3.
- Review of the test base (piece-reviewer, high; Enrique took the leans): the five ensures that had no warning now warn every time (the planner through a new `LogEcoPlanner`), and their five tests count the warning; `FEcoActionResult::Failed` relies on the executor's warning, which names the action. The bases also override `SuppressLogWarnings`. Any warning during a test counts against it, from any system (coding standard). Red first: the five tests failed on the new warnings; mutations dropping the budget and line-up warnings fail their tests with "found 0 time(s)".
- Wander's design note settled (docs/notes/m2-wander.md, Enrique took the leans; Ramsey re-read). Sub-piece 3a: `IEcoLocomotion::FindRandomReachablePoint` returns a point or why there is none, answered by the NavMesh adapter on the creature's NavMesh with its controller's filter, asking the engine up to 8 times (one query misses small radii often on large polygons, measured). The two owed world tests are in; `TargetMovedOutOfReachEndsNoPath` found a piece-2 bug: a followed target walking out of reach made the move read Arrived at the end of a partial path the engine kept; now `NoPath` (Enrique: check at the end). Review of 3a (piece-reviewer, max; Enrique took the leans): the query starts from the creature projected onto its NavMesh (`OffNavMesh` otherwise), a move short of its goal still arrives within its radius and reads `Interrupted` when another listener already moved the creature on, a radius of 0 or less warns once, the warning tests split; `ToMoveStatus` moved into the component and `LogEcoPlanner` into `EcoPlanner.h` (Enrique's rule on namespaces, coding standard).
- Numbers lines until 2026-12-10 counted the 5 benchmarks twice: the EcoSim filter runs them, so 257 was 252 tests and 5 benchmarks.

**Decisions** (also in decisions.md): unexpected warnings fail every plugin test through a base class per module, declared with the engine's custom test macro; every ensure also warns each time; a project's Suppress Log Warnings setting is overridden. Wander and its point query as in the note; a move ending without reaching its goal reads `NoPath` unless within its radius; what one class uses lives in it.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks by hand that the AI Controller Class dropdown does not list `AEcoTestFilteredController`, and the Actions picker (no Test Action, no bare Eco Action, Wait offered).
- Enrique reads Karlsson slides 6-9; then the guide's size step can cite it and Karlsson joins REFERENCES.md.
- Wander 3b: the action with its world-free tests (the fake answers the point query with points the test sets); then 3c the debug move line, 3d the world test, tooltips and guides (the tracker's "never issued" warnings go into cpp-actions.md's locomotion section).

**Numbers**: 265 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-10 (Locomotion 2c and 2d: the NavMesh adapter and its world tests)

**Done**
- 2c (db1c3c9..6b95f67): `UEcoNavMeshLocomotionComponent` moves the creature through its AI controller and reports only the current move's result (`EcoNavMesh::ToMoveStatus`); a followed target leaving play fails `TargetGone`; setup refusals `NoController`, `NoMovement`, `NoNavigation`, warned once per reason. The gait is intent only (Enrique, option (b)): `GetCurrentGait` for the animation, no speed set (`GaitSpeeds` removed). The agent component finds the locomotion at BeginPlay.
- piece-reviewer on 2c (max): unpossess mid-move fails `NoController`; the controller's default filter is passed; `EndPlay` fails and stops a running move; `NoMovement` checks `INavMovementInterface`; a negative radius is clamped with an ensure (ca095da). Re-entry went to the open questions.
- 2d (27fdda7; review fixes in the next commit): `FNavMeshTestWorld` builds ground, an island, a NavMesh and bounds in code; 14 world tests, each a fresh world; every assertion checked by mutating the component. Designer guide page docs/guide/designer/movement.md.
- piece-reviewer on 2d (max): one shared header for locomotion test helpers (a per-file copy broke the unity build, hidden by adaptive builds; unity builds stay on, Enrique); nothing of a destroyed object is read after a tick (manual ticks let garbage collection run); lower bounds on arrival distance and a test setting its own default radius; a test arriving at a creature target; the test NavMesh follows the project's class and generation, static or dynamic (Enrique: the content decides); a test world without NavMesh or ground fails with a clear error; world tests editor-only; frame counter restored. Guide and tooltip: a creature target is reached at its feet, others at their pivot within about the mover's half-height; wall clearance is the NavMesh's agent radius, not the capsule.
- `bUseAgentRadius` (Enrique, after the review of 2d): whether arrival counts the creature's capsule radius; test-first (red without the wiring).
- Planning-chat audit of ced623d..382cdf8: no bugs. Applied: test classes stay `Hidden` (checked in source, the audit proposed `HideDropdown`), the fake moves to `Hidden`; the negative-radius test runs on the NavMesh and checks the move arrives with radius 0; a test where only bumping the target can end the move; the pivot rule says above or below the mover's feet, and Characters versus other pawns; the guide lists the "move ended as it started" warning. Design questions to the open questions.

**Decisions** (also in decisions.md): the 2c changes above (gait as intent, once-per-reason warnings, review fixes); the 2d test NavMesh follows the project's settings; unity builds stay on, shared test helpers in one header.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks by hand that the AI Controller Class dropdown does not list `AEcoTestFilteredController` (decisions.md, piece 1's test-type entry).
- Piece 3: the tracker's "never issued" warnings go into cpp-actions.md's locomotion section.
- Enrique reads Karlsson slides 6-9 (pathfinding radius = half the shoulder width, not re-read here); then the guide's size step can cite it and Karlsson joins REFERENCES.md.
- Unexpected warnings fail EcoSim tests (own piece; open question T2/T3).
- Planning-chat audit of the whole of piece 2 (ced623d onwards); then piece 3, Wander (read Ramsey, Game AI Pro ch. 44, first). Enrique checks the Actions picker in the editor.

**Numbers**: 257 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-10 (Planning-chat audits of a156bf5..c17960e; audit process; locomotion piece 2 note, 2a and 2b)

**Done**
- `FEcoAction` is `USTRUCT(meta = (Hidden))`; the Actions list drops `ExcludeBaseStruct`. Test-first: PickersOfferOnlyRealActions (editor builds only, `WITH_METADATA`) checks the base, the test action and its data carry `Hidden` and Wait does not, so a child does not inherit it. Red on the base action before the fix.
- Piece 2 questions: a move that finishes inside `MoveTo` (no request id to match), the reach-test claim corrected (only the "already at goal" check adds the target's radius; touching the target ends a move as Success), two more tests. Engine citations spot-checked.
- Text: m2-locomotion.md point 2 quotes Anguelov 12.6, not 12.7; reference-usage ranges and rows; Enrique's Anguelov takeaway in references.md.
- Audit of fb799ea..bb1bb77 (no bugs, records only): the animation question reframed as whether to amend executor point 11; piece 2 questions gain the vertical tolerance and the table of engine results to reasons; text fixes in reference-usage, decisions (a change line), the summary and the reading map. Engine citations spot-checked.
- Audit of bb1bb77..c17960e (no bugs, records only): the reason table gains aborts from outside the adapter (lean: a new reason such as Interrupted, with a warning), the resource-lock pause and the repath partial-path check; the animation options state what each costs; summary line in order; a reference-usage row.
- The C4305 warnings in EcoAgentUpdateTests are fixed: 12 calls passed the double `FrameSeconds` as the float frame time, now a float `FrameDelta` constant. The build has no compiler warnings in the files it recompiled.
- Locomotion piece 2's design note settled (docs/notes/m2-locomotion-adapter.md): Enrique asked whether movement could live in a base action, as StateTree's move task does; that task also delegates, to `UAITask_MoveTo`, so the component stays and a reusable move action comes in piece 3.
- Sub-piece 2a: the tracker's `Arrive` and `Fail` take the move's id and return whether they ended it; every call refuses an id past the latest, each with its own ensure. First `piece-reviewer` run (extra-high effort): no bugs; its design points went into the fixes, the note (for 2c: clear the engine request id before `MoveTo`, check it after) and one M8 open question; the fake recording issued ids waits for piece 3.
- Sub-piece 2b: `AddAgent` takes the creature's `IEcoLocomotion*` and keeps it, also for an add that waits; the request records a set target with `SetTargetActor`, so a target already gone fails the move instead of falling back to Location (Enrique chose the flag after the review of 2b). `Arrive` and `Fail` refuse a default id. The agent component's lookup moved to 2c, where a real component exists to test it.
- README pictures: the Mermaid pipeline is replaced by hand-written SVG diagrams in the onboarding doc's style (docs/media/: decision loop, rabbit plans, modules), plus the doc's two playground screenshots. The loop diagram drops the doc's milestone notes, since the README describes the finished plugin.

**Decisions** (also in decisions.md): the base action is hidden at its source by `Hidden`, which the picker tests before the base struct; `ExcludeBaseStruct` is no longer used. Applying an audit gets no audit prompt of its own: its commits (here `bb1bb77..` onwards) go into the audit at the end of piece 2; audit prompts ask for bugs and design questions, and wording fixes alone never start another round (CLAUDE.md). Each finished piece is audited by the local `piece-reviewer` agent (Opus), its effort chosen per piece: max for engine callbacks, lifetimes or re-entrancy (piece 2), extra-high by default, high for small pieces; the planning chat audits finished tasks that are big or self-contained enough; records cite functions, not line numbers. Piece 2 goes through both reviewers once, to compare. Compiler warnings are fixed as soon as they appear, and stay warnings in the build (no warnings as errors, so a release still compiles on newer engines). Locomotion piece 2 as in its note, plus the 2a review changes (decisions.md).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the Actions picker in the editor (no Test Action, no bare Eco Action; Wait still offered); the debug view waits for a real creature.
- Locomotion 2c: `UEcoNavMeshLocomotionComponent` and the agent component finding it at BeginPlay; then 2d, the world test (piece-reviewer at max effort for both). Read Ramsey (Game AI Pro ch. 44) before piece 3, Wander.

**Numbers**: 230 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).


## 2026-12-09 (Planning-chat audit of 9036eef..a156bf5: one bug; piece 2 questions)

**Done**
- The fixes for the audit of e3896fa..9036eef close B1, X1-X7 and T2 and add nothing new (planning chat).
- B1 of this audit: `FEcoTestAction` was offered in every creature's Actions picker, since the editor compiles tests. `FEcoTestAction` and its instance data are now `USTRUCT(meta = (Hidden))`, and Actions has `ExcludeBaseStruct`, since the picker offered the bare `FEcoAction` too (engine source: SInstancedStructPicker.cpp). C++ actions guide: hide base and test structs. No automated test: the picker's filter is private to the editor module; Enrique checks the picker by hand.
- Text: the audit line in m2-locomotion.md point 2 (what Anguelov 12.7 says against EcoSim's choices), the correction of decisions.md's piece 1 entry, a line in m2-locomotion-interface.md point 7, audit ranges beside the labels below.

**Decisions** (also in decisions.md): test structs carry `Hidden`, and the Actions list `ExcludeBaseStruct`; `WITH_TESTS` keeps test types out of builds without tests, and metadata keeps them out of the editor's pickers.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the Actions picker in the editor (no Test Action, no bare Eco Action; Wait still offered) and the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 2: the NavMesh adapter component on `AAIController::MoveTo` (found when a creature is added, gait-to-speed map, starter gait tags, block detection as Stuck); its design note first, settling the locomotion questions above, after Karlsson slides 6-13 and 53-57. Then Wander (piece 3) and the world test.
- Eight C4305 warnings in EcoAgentUpdateTests (lines 571-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 222 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 locomotion piece 1: interface, move ids, test fake)

**Done**
- Design note notes/m2-locomotion-interface.md (3c8b726), Claude's leans on all eight points; the fake exists only in builds with tests (Enrique). Anguelov 12.6-12.8 re-read; UHT's `WITH_TESTS` support and UBT's definition checked in the engine source.
- 1a (48dc5f2, 17e6e0a): `FEcoMoveId`, `FEcoMoveStatus`, standard failure reasons (NoPath, Stuck, TargetGone, Replaced, Stopped, UnknownMove) and `FEcoMoveTracker` with the id rules every locomotion shares.
- 1b (3a3ea7d): `IEcoLocomotion` (C++-only `UINTERFACE`: MoveTo, GetStatus, Stop) and `FEcoMoveRequest` (location or weak target actor, optional acceptance radius, gait tag; unset uses the locomotion's default). No tests of its own.
- 1c (c324db2): the state's weak `Locomotion`, the context's raw one (null if none or gone), `UEcoFakeLocomotion` inside `WITH_TESTS`.
- `FEcoTestAction` moved inside `WITH_TESTS` too; a Shipping build of the game target confirms both test types compile out (their names are absent from the executable; EcoLocomotion and EcoAction_Wait, the controls, are there).
- Every piece test-first, seen failing for the right reason, with hand mutations, all caught; the null-locomotion test passes unwired (the weak pointer checks) and guards against caching a raw pointer.

**Decisions** (also in decisions.md): piece 1's eight points; test-only reflected types inside `#if WITH_TESTS`; a move's first result stands; Stop acts only on its own moving id and reads Stopped.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 2: the NavMesh adapter component on `AAIController::MoveTo` (found when a creature is added, gait-to-speed map, starter gait tags, block detection as Stuck); its design note first, after Karlsson slides 6-13 and 53-57. Then Wander (piece 3) and the world test.
- Eight C4305 warnings in EcoAgentUpdateTests (lines 571-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 222 tests passing (8 new: 6 move tracker, 2 locomotion in the action context), plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 executor piece 6: the C++ actions guide; executor task done)

**Done**
- Code changes are reported as in a review: files with status, then per-file git diffs (2de5bc8).
- Debug test covers "ran out of budget, facts unchanged", mutation caught (db6b9e8); related plain fields may share one comment (e6b89e2).
- Piece 6: docs/guide/programmer/cpp-actions.md: setting up, a first action (Graze), lifecycle and results, instance data (fresh per run, `UPROPERTY()` for assets, weak actors, handles for creatures), time, other creatures (`RemoveAgent` from inside an action, adds join after the update, `FindAgent` pointers not kept), what End cannot promise, the hold rule for code that runs plans itself, every log message a programmer can cause. The examples were compiled once in a temporary file, then removed. Designer Actions page gains "Running actions"; the Goals page's outdated "What comes next" now points to the debug view.
- Plan executor and minimal debug view ticked. Aborting for a better target (executor task text) waits for targets in the context-costs task.
- Planning-chat audit of e3896fa..9036eef: executor task holds up. Fixed: B1 (a creature not scored yet, or with no goals, said "no goal scores above 0"; two new reasons, red first, mutation caught), X1-X6 guide sentences, X7 comments; note formats matched to the printed lines.
- Audit T2: the debug structs serialize through `operator<<` in EcoAgentDebug (moved from the category, which now writes `Ar << ActorName << bIsCreature << Info`), and SurvivesSerialization round-trips every field through a memory archive; mutation: dropping NoPlanReason from the serializer fails it.
- Locomotion task started, before context costs (targets need its distances): design note notes/m2-locomotion.md settled on Claude's leans, with a gait tag instead of a speed in the move order (Enrique). Anguelov 12.5-12.7 and Kogelnig's notes re-read, Pentheny read; tick and movement rules reworded (CLAUDE.md, architecture.md); executor point 18 amended.

**Decisions** (also in decisions.md): code reports look like a review; related plain fields may share one comment; UPROPERTY() for object pointers inside instanced structs (an exception in coding-standards.md).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 1: the `UEcoLocomotion` interface, the move request with its gait tag, and a fake locomotion for tests (no engine code). Then the NavMesh adapter, Wander, the world test.
- Four C4305 warnings in EcoAgentUpdateTests (lines 700-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 209 tests passing (8 debug), plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 executor piece 5: the debug view)

**Done**
- Working rules moved into the repo (19b7605): CLAUDE.md, coding-standards.md (errors, misuse, tests), decisions; the playground's Pages checkout fetches LFS (0779b29).
- Piece 5, design note notes/m2-debug-view.md (8f6c65a), Enrique's leans on all four choices:
  - 5a (1a74c20): `FEcoPlanCursor::GetActions()`, the whole plan, finished steps included.
  - 5b (9eebc35): `FEcoGoalScore::Skip` (`EEcoGoalSkip`) says why `UpdatePlan` passed over a goal without searching: facts unchanged, waiting to retry, held back while busy.
  - 5c (ada67f9): `DescribeAgent` adds each goal's planning in words, the running plan's goal and steps with the running step, why there is no plan, and the last failure with its age.
  - 5d (5bb472b): the category draws them; debugging guide updated.
- Every piece test-first, seen failing for the right reason, with hand mutations, all caught. The category itself has no automated test: check it in PIE.
- References re-read when applied: Conway's slides 37-39 (two details the notes missed, recorded), Orkin p15; Epic's HTN debugger category checked (an empty stub).

**Decisions** (also in decisions.md): audits at piece or milestone boundaries only; code refuses misuse; one note per code piece.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 executor piece 6: the programmer guide for C++ actions (`Abort`, removal from inside an action, `Context.Simulation`, End does not run when the world ends, keep handles rather than `FindAgent` pointers between calls, weak references to actors, executor calls only inside a hold and what the store protects outside one (points 41-42), and what each log warning means). Then tick the executor task, and a planning-chat audit of the whole executor task (a task boundary).
- Four C4305 warnings in EcoAgentUpdateTests (lines 700-799, a double frame time passed as a float), from 0ba52a7's tests; fix with the next change to that file.

**Numbers**: 208 tests passing: 71 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 5 cursor), 13 needs (8 state, 5 definition), 71 agents (14 store, 22 planning, 21 update, 3 subsystem, 4 component, 7 debug), 17 goals (4 definition, 13 selection) and 36 actions (31 execution, 5 action). Benchmark not re-run (planner search unchanged): 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## Earlier sessions (summary)

2026-12-08 to 2026-12-09: planning-chat audits of 2c096d5..3f23a08, 3f23a08..8a567e3 and 8a567e3..e3896fa (no bugs; text fixes). Executor points 41-43: the store never frees or moves a creature mid-call (an apply that keeps one also keeps every add); a fact past the limit is reported once per build. LF line endings, with a one-time refresh for clones made before 3f23a08. Every ensure on a repeatable path also warns. Mutation restores use `cp`, since `Copy-Item` kept old timestamps. Last numbers: 202 tests passing.

2026-12-08: Executor pieces 3 and 4 (an out-of-range plan action fails; `Abort` ends the running action without a failure and waits when asked during the creature's own call; removal aborts first; GC references reported in code; the action context carries the subsystem and handle). Audits settled points 30-33 (a recently failed goal can take a free creature but not interrupt a running plan; a goal without a plan is skipped until its facts change; a running plan is dropped only when its goal is met or a better goal has a plan). The audit of b90be0b..2c096d5 brought points 37-40: store changes held until the outermost loop or removal ends (`FEcoAgentStore::HoldChanges`), `EcoAgentUpdate::Remove` returning whether the creature was alive, a pending add cancelled only by a handle with its generation, and `EndPlay` checking for a null world. Build scripts read `UE_ROOT`; `EngineAssociation` is "5.8". Last numbers: 189 tests.

2026-12-07: Executor piece 1 (satisfied facts turn false at their threshold, a met goal scores 0, the Actions guide page); the audit of b506625..d29fb81 settled points 20-21. Settings deny `git push` and attribution; the project-file hook; the close-milestone skill; Unreal MCP deferred to M6 (docs/notes/tooling-unreal-mcp.md). The playground moved to `docs/playground/`, published on GitHub Pages by its own workflow and linked from README, then polished after an Impeccable audit. Then points 22-29 test-first (satisfied-fact ids cached, NeedNotRelieved, NoPlan falls through goals above 0, a running plan kept unless a higher goal has a plan, a failed goal waits one re-score interval) and the subsystem wiring (`EcoAgentUpdate::Tick` runs one creature's frame; one shared scratch). Last numbers: 162 tests.

2026-12-04 to 2026-12-06: the plan executor built in reviewed pieces: the `FEcoAction` contract and Wait action, `FEcoAgentPlanning` turning a creature's actions and goals into planner data, `FEcoRunningPlan`, and `EcoPlanExecution::Tick` (f9ef029). A planning-chat audit settled points 14-19 (unknown ids, exclusive groups as parent tags, starting facts, satisfied facts with a threshold so goal facts become false again). The first fresh-eyes review (M1, docs/audits/m1-fresh-review.md) found two real bugs, fixed: RunTests.bat reporting success on a crash, and a negative budget crashing the editor. Renames to the `FEcoPlan…`/`…Definition` naming rule; README gained the "In development" line; REFERENCES.md lists only applied references. A naive playground first lived as a tracker tab and showed populations collapse without refuges. Last numbers: 140 tests; 20 actions 1.20e+06 plans per second.

2026-12-03: M2 needs, goal selection and the minimal debug view. Needs are subsystem-owned deficits from 0 to 1, evaluated when read, with one urgency curve (docs/notes/m2-needs.md). Goals score urgency × weight with inertia and fading discouragement, re-scored on a staggered timer (docs/notes/m2-goal-selection.md). The "EcoSim" Gameplay Debugger category shows needs and goal scores. The executor design note (docs/notes/m2-executor.md) and `FEcoPlanCursor`. User guide skeleton with Needs and Goals pages. References read for needs and the executor: Graham, Lewis, Ghallab et al., Jacopin's analytics talk, Côté, Anguelov, Ramsey, Subnautica 2. Last numbers: 104 tests.

2026-12-01 to 2026-12-02: M2 started with the action contract (docs/notes/m2-action-contract.md): true and false preconditions and effects, exclusive groups, the nullable `IEcoWorldCheck` asked only for flagged actions, costs of 0 or less unusable. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-26 to 2026-11-30: M1 finished and closed with its quiz (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). Regressive A* (docs/notes/m1-regressive-search.md), reusable scratch, a development-only trace, the benchmark and a 200-domain oracle test. Designers became the main users, with a user guide from M2. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-13 to 2026-11-25: M0 closed; M1 tasks 1-3 (RunTests.bat, fact registry, world state, type headers); README rewritten for plugin users with references in REFERENCES.md; CLAUDE.md gained the working agreement (small reviewed pieces, never push, re-read references when applied, the quiz, the Numbers line). Many talks and papers reviewed, takeaways in docs/references.md and the reading map. Lesson: sync the claude.ai Project before asking a planning chat for whole files, or it works from an old copy.

2026-10-28 to 2026-11-04: plugin skeleton (EcoSim, EcoPlanner, EcoSimEditor on `FDefaultModuleImpl`), Git with LFS, the M0 audit, docs/brief.md and design notes; genetics joined the core plan; C++ core with a thin Blueprint wrapper; Unreal's debug tools only.
