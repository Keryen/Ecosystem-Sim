# M2 fresh-eyes review (one creature lives)

Run on 2026-12-27 at 36f3ed3 (its plugin code is that of 50ecd98) in two parts: Claude's own audit on five concerns raised by Enrique, and the fresh-eyes reviewer (`.claude/agents/fresh-eyes-reviewer.md`), given the plugin's modules, its tests, RunTests.bat and the .uplugin. Every finding was checked against the code by Claude; none of the reviewer's 15 was wrong, three were partly right. **Triage by Enrique: pending.** Rows marked "Question n" wait for his answer; the other triages are Claude's suggestions, and "Fixed" rows keep the behaviour.

## Questions for Enrique

| # | Question | Claude's lean |
|---|---|---|
| 1 | Write the handling of a failed plan once, inside `UpdatePlan`, instead of recording the failure and taking it back when there is another way | Yes |
| 2 | A walk that something else stopped (`Interrupted`) stops the plan instead of failing it | Yes, with Question 1 |
| 3 | Remove the memory of searches without a plan (`RecordNoPlan`, `FindNoPlan`) | Yes |
| 4 | Make the functions that run plans private to the module, and drop the guards that no agent of the plugin can reach | Yes |
| 5 | Warn when an agent is added with a goal that nothing can satisfy, or whose need turns another fact false | Yes |

## The five concerns

**Code for cases that are not real: holds in part.** Each guard, state field and setting was matched to a situation the plugin, its sample or a normal setup reaches.
- Nothing reaches these: `FEcoNeedState::GetSecondsUntil` (removed); `RefuseOutsideHold`, the mismatched needs of `UpdateSatisfiedFacts` and `FindNeedLeftUnrelieved`, a negative planner budget, flags or costs of another size than the actions, an empty slot in a plan, a compared target that no longer exists (Question 4).
- Almost nothing reaches the time limit for a locomotion that cannot tell what is in reach: it needs a failure while the agent is off the NavMesh or in the air (Question 1).
- The memory of searches without a plan saves a search measured at about 1 µs, 43 µs at the node limit; decisions.md dropped a plan cache on 2026-11-27 for that same cost (Question 3).
- Does not hold for the store's hold: actions can add and remove agents, and M5's births and deaths will. Following an actor (`SetTargetActor`) has no caller in the plugin yet; it is documented and M6's chase needs it, so it stays.

**Hard to read: holds for the planning of an agent.** `UpdatePlan` (139 lines), `ChangeToCheaperPlan` (131) and `FEcoAgentPlanning::Build` (157) are the longest functions, and EcoPlanExecution.cpp both runs a plan and chooses it. Scoring took four arguments that callers read from the agent's state it also took, and wrote a current goal that was always overwritten: fixed.

**Too many tests: holds in part.** 257 deliberate bugs, one at a time, against all the tests: 7 crash the editor, 249 fail a test, and the one left only changes an exact tie at the margin. 123 of the tests would be enough for that, so many overlap, but most that look alike check different rules when read. Removed: seven tests, and six on the move tracker became two. Without them the same bugs are caught. The code has 2.4 lines of tests for each of its own; the rest of the excess goes with Questions 1, 3 and 4, about 13 tests.

**Design against the references: matches, with three gaps for later milestones.** Orkin and the GDC 2015 decks (Higley, Conway) were read again. Re-planning another way after a block, falling down the ranking of goals, situational costs, and a plan that stops or changes target when its target is gone all match. No reference has the hold-back of a goal, its row of failures or their lifting: that part is ours, and it is the part patched most often. The gaps, none of which asks for a change now:
- M3 wants the best three targets with their scores, and `FEcoTargetList::Select` keeps only the winner.
- M5's reactions need a way to pause goal selection, and an outside stop that is no failure (Question 2).
- M8 caps the plans of a frame, and `EcoAgentUpdate::Tick` scores and plans in one go.

**Built over and over in one place: holds.** `UpdatePlan` changed in 43 commits, `EcoPlanExecution::Tick` in 29, the walk of the NavMesh locomotion in 26. The NavMesh one follows engine behaviour that each change checked. The failures are the convoluted part: a failure is recorded, then `ForgiveFailedPlan` searches for another way and takes the record back, which needs lifted failures, rows of them and a time limit, and searches twice. A prototype that asks for the other way first (Question 1) drops four functions and two state fields, about 64 lines of code, and passes 474 of 480 tests. Of the 6 that fail, three check only the case of a locomotion that cannot tell, and three check when the failure is recorded, not what the agent does.

## Findings and triage

| # | Finding | Label | Triage |
|---|---|---|---|
| 1 | A walk stopped from outside counts as a failure: its action is remembered for 60 s and its goal held back for 30 s | Decided, but challenged | Question 2 |
| 2 | Tags that do not match are silent: a need's Satisfied Fact missing from its goal, or a required fact no action makes true | Decided, but challenged | Question 5 (open for M4 until now) |
| 3 | An agent added during a hold never reuses a free slot | Explained | Stays open for M5's births; the header said otherwise, fixed 2026-12-27 |
| 4 | Warnings do not name the agent | Explained | Suggested: M4, as decided (m2-executor.md, point 43) |
| 5 | `EcoPlanExecution` and `EcoAgentUpdate` are public, but refuse every agent a user can reach | Still looks wrong | Question 4 |
| 6 | docs/architecture.md, README.md and the .uplugin describe what the code does not do | Partly right | The architecture page is fixed 2026-12-27; README and the .uplugin describe the finished plugin on purpose |
| 7 | The order of the steps of a re-score is held only by comments, and one step indexes the selections unchecked | Partly right: one caller, in the right order | The index goes with Question 1, the callers with Question 4 |
| 8 | Scoring writes `CurrentGoal`, which planning overwrites, and takes the state's own data as arguments | Still looks wrong | Fixed 2026-12-27: `EcoGoals::Evaluate` takes the state, `ChooseGoal` is gone |
| 9 | Goal settings given from code are checked unevenly | Still looks wrong | Suggested: drop, the editor clamps what designers set |
| 10 | Target types live in headers of other things, so many headers include the target list | Still looks wrong | Suggested: M4, when the species asset moves these headers anyway |
| 11 | The warning about a Move Effect that is not Infinite comes once per agent | Still looks wrong | Suggested: M4, as its other warnings become once per species |
| 12 | `GetSecondsUntil` has no caller | Still looks wrong | Fixed 2026-12-27: removed with its test |
| 13 | The default test filter is written in three places | Still looks wrong | Suggested: drop |
| 14 | No test for an interrupted walk in a world, nor for two agents sharing the search memory | Partly right: planner tests reuse the memory | The first goes with Question 2; the second dropped |
| 15 | Many settings against dithering, hard to tell apart | Explained | Suggested: a table from symptom to setting in the guide, as later work |

## Open questions from the review

- An agent without a locomotion that uses an action from afar: its targets read `NoLocomotion`. Goes with the open question on actions that work from afar.
- Moving a target does not clear its recent failure.
- `SearchBestFirst` tries the next rank after a search that ran out of nodes.
- Whether an `FEcoAgentStore` is meant for use outside the subsystem: Question 4.

## Kept as strengths

Every decision stored as plain data the debug view can explain, the contract of an action (End always runs), the store's hold, the exhaustive oracle test of the planner, scenarios that fail on any warning, comments that say what the engine does, and notes that keep the rejected options.
