# M2 test audit (both modules)

Run on 2026-12-25 (Enrique: are there too many tests, and are some not needed, badly set up or old?). What was applied is under Triage; the rest of the file is the audit as it was made.

## Answer

- Yes, too many to read, not to run. 536 tests hold about 17,600 lines against 8,900 of plugin code. Without the scenarios they take about 11 seconds, so fewer tests save reading and upkeep, not waiting.
- 54 tests can go (1,218 lines) without losing a check, and 47 more can become 20. That leaves 455.
- The more useful finding is the other one: 26 of 234 deliberate bugs went unnoticed, nine of them in settings a designer changes.
- Reusing the same data (Drink, Hydrated, points on the X axis) is mostly harmless: each test holds its own data on purpose, and the names make it readable. It hides bugs where a test's value equals the default, or where two values are equal that should differ. Those are the gaps below.

## How it was checked

1. Four read-only reviewers read every test against the code it covers.
2. 234 deliberate bugs, one at a time, were put into the plugin code at ab040c8 in a separate copy, and the tests ran against each. The planner's bugs ran against the planner's tests, the others against the agent, target and movement tests. The 30-minute scenario and the benchmarks were left out.
3. 201 bugs made a test fail, 7 crashed the run, 26 went unnoticed. Without the 54 tests, the same 208 are still noticed; the 7 that crash were run again without them.
4. Every test listed was read beside the one that covers it. A bug list proves only what it contains, so a test that noticed no bug is not listed for that alone.

## 1. Not needed: 54 tests, 1,218 lines

"Covered by" names a test that stays and checks the same. The names leave out the first part, `EcoSim`.

### Planner (15 tests, 369 lines)

| Test | Why it can go | Covered by |
|---|---|---|
| Search.CheaperPlanWins | A smaller version of the next | Search.CostlierShortcutLoses |
| Search.MultipleGoalFacts | The random searches use several goal facts | Search.MatchesExhaustiveSearch |
| Search.UnreachableGoal | NoPlan is checked in harder cases | Search.LeftOutActionIsNeverUsed |
| Search.DoesNotRepeatSatisfiedEffect | The same start and plan | Search.DrinkWhenWaterKnown |
| Search.IgnoresActionsWithoutEffects | Cannot fail for its reason: using such an action never makes a plan cheaper | Search.MatchesExhaustiveSearch |
| Search.DeadEndAtMaxDepthIsNoPlan | Two later tests check the same cut | Search.ContradictionAtMaxDepthIsNoPlan, Search.DepthCutIgnoresStatesAlreadyReached |
| Search.SameRequestTwiceIsIdentical | Did not notice a search whose answer changes between calls; two others did | Scratch.ReuseMatchesFresh, Search.RequestCostsSearchAsActionCosts |
| Search.TwoLocationsInOrder | The same rule with more facts | Search.RestStaysAtBurrow |
| Search.EffectFalseBlocksAction | The same | Search.RestStaysAtBurrow |
| Search.PreconditionFalseUnmet | The other half of its neighbour | Search.PreconditionFalseMetByEffect |
| Search.WorldCheckBlocksAction | The same, and less | Search.FailedWorldCheckDropsNothing |
| Search.RequestCostsReplaceActionCosts | Random searches compare the same | Search.RequestCostsSearchAsActionCosts |
| Regression.ChildKeepsCurrentFacts, Regression.UsesRequestState, Regression.ClearedFactIsUnsatisfied | Old: each keeps a bug of the course port, in code that no longer exists | Search.DrinkWhenWaterKnown, WorldState.ClearFact, Search.TheCheckAgreesWithDoingThePlan |

### Targets (12 tests, 280 lines)

| Test | Why it can go | Covered by |
|---|---|---|
| Selection.RemovedTargetsAreNotChosen | A removed target is checked in play | Targets.Agent.LostTargetReplansInTheSameUpdate |
| List.MeasuresAsTheSelectionDoes | The same distance, in use | Targets.Switch.BothPrioritiesAreAskedTheSameWay |
| Agent.SubsystemSelectsFromItsTargets | Walks and scenarios need it | Actions.MoveToTarget.WalksToTheNearestOnTheNavMesh |
| Agent.PlansWithTheSelectionOfTheSameRescore | The same | Targets.Agent.GoesToItsTargetWithNoFactNamed |
| Agent.SelectedDistancesReachThePlanner | The same distance and cost | Actions.Execution.ExtraCostReadsTheSituation |
| Agent.ACreatureAlreadyThereDoesNotWalk | The same start | Targets.Agent.ArrivalFactFollowsTheCreature |
| Agent.LostTargetKeepsTheGoalsInertia | The same rule | Targets.StepsLeft.ALaterTargetGoneEndsTheWalk |
| Agent.ARetrySelectsFromWhereTheActorIs | The same retry | Targets.Agent.CannotTellIsRetriedAtEveryUpdate |
| Agent.LaterStepsTargetWaitsItsTurn, Agent.ActionNeverStartsOnALostTarget | Old: written before the tests of a plan's later targets | Targets.StepsLeft.ALaterTargetGoneStopsTheNextAction, Targets.StepsLeft.ALaterTargetGoneEndsTheWalk |
| CheaperPlan.NoPlanIsNotACheaperOne | The same, with its reason | Targets.CheaperPlan.RecordsWhyNothingWasCompared |
| Failed.AnAbortIsNoFailure | The same abort | Targets.Failed.AnotherWayComesFirst |

### Executor, update, store, goals, needs (19 tests, 441 lines)

| Test | Why it can go | Covered by |
|---|---|---|
| Update.WaitingAddCanBeCancelled | The same cancel | Agents.Store.AddedAndRemovedInOneLoopNeverLives, Agents.Update.RemovingCreatureAddedInSameHold |
| Update.WaitingCreatureIsRemovedOnce | The same | Agents.Update.DirectStoreRemovalDuringActionWaits |
| Update.StillInCallAtSecondApplyIsKeptAgain | A third apply of the same rule | Agents.Update.AddWaitsWhileRemovedCreatureIsInCall |
| Update.RemovingAgainFromAbortedEnd | The same nesting | Agents.Update.NestedRemovalsBothSucceed |
| Update.FailingActionRetriedOncePerInterval | The same wait | Actions.Execution.FailedGoalWaitsOneIntervalBeforeRetry |
| Execution.NoPlanRunsNothing | The same, after a plan | Actions.Execution.RunsActionsInOrder |
| Execution.ExtraCostCompetesWithAnActionWithoutTarget | The same comparison | Actions.Execution.ExtraCostChoosesBetweenPlansForOneGoal |
| Execution.FallbackDoesNotInterruptRelief | The same hold | Actions.Execution.LessUrgentNeedDoesNotInterruptRelief |
| Goals.Selection.FallbackOnlyCreatureAlwaysHasAGoal | The same, for 40 frames | Agents.Update.IdleFallbackRescoresOnTimerOnly |
| Store.RemovedHandleFindsNothing | The same, except that removing a live agent outside a loop returns true; ReusedSlotRejectsOldHandle checks it since the planning-chat audit of 8b370dd | Agents.Store.ReusedSlotRejectsOldHandle, Agents.Store.RemovedBeforeItsTurnIsNotVisited |
| Store.ForEachVisitsLiveCreatures | The same | Agents.Store.RemovedBeforeItsTurnIsNotVisited |
| Planning.FactPastTheLimitStaysUnknown | The same overflow, in three lists | Agents.Planning.FactPastTheLimitReportedOnce |
| Planning.AddedCreatureIsReadyToPlan | Nothing runs without it | every scenario |
| Planning.ActionCostingNothingIsReported | The same warning | Actions.Execution.ExtraCostNeverMakesAnActionUsable |
| Planning.GoalUsingAGroupsParentTagIsReported | The same warning | Agents.Planning.ParentTagStaysOutOfItsGroup |
| Planning.FactMadeBothWaysIsReported | The same warning, and what happens then | Actions.Execution.FactInBothEffectsEndsTrue |
| Needs.Definition.UrgencyFollowsCurve | The same curve | Goals.Definition.UrgencyUsesNeedCurve |
| Component.SubsystemRescoresGoals | Scenarios need it | Agents.Component.CreatureKeepsItsDefinitions |
| Subsystem.AddedCreatureKeepsItsLocomotion | The same | Agents.Component.FindsCreatureLocomotion |

### Movement and actions (8 tests, 128 lines)

| Test | Why it can go | Covered by |
|---|---|---|
| NavMeshWorld.TargetOutOfReachEndsNoPathWithACustomMoveTo | Old: a controller nobody has; its helper class `AEcoTestPathHidingController` goes too | Locomotion.NavMeshWorld.TargetMovedOutOfReachEndsNoPath |
| NavMeshWorld.PointWhereItStandsArrivesAtOnce | The same | Locomotion.NavMeshWorld.ALockChangesNothingWithinReach |
| NavMeshWorld.WithoutAgentRadiusArrivalCountsFromCentre | The same setting | Locomotion.NavMeshWorld.IsAtAgreesWithANewOrder |
| NavMeshWorld.RandomPointUsesControllerFilter | The same filter | Locomotion.NavMeshWorld.RandomPointsKeepOutOfAreasTheFilterExcludes |
| NavMeshWorld.UnpossessingFailsTheMove | The same event | Locomotion.NavMeshWorld.DestroyingAMovingCreatureIsSafe |
| NavMeshWorld.CreatureTargetIsReached | The same, against an obstacle | Locomotion.NavMeshWorld.BumpingTheTargetArrives |
| NavMesh.LatestMoveIsTheLastOrder | The tracker's own tests check it | `EcoMoveTrackerTests.cpp` |
| Actions.FailureWithoutReasonIsReported | The same warning | Actions.Execution.FailureWithoutReasonNamesAction |

The reviewers also named three that stay, each the only test of its case: Targets.CheaperPlan.TheSamePlanGoesOn (equal costs with a margin of 0), Locomotion.NavMeshWorld.TargetBackInReachArrives, and Agents.Store.WrongGenerationCancelsNothing.

## 2. Badly set up: what the tests miss

Each gap is a deliberate bug that no test noticed, unless it says otherwise. The fix is a changed value or one more check, not a new test, unless it says so.

**Settings a designer changes (first)**

- Gap 1: Current Goal Inertia, Evaluation Seconds (two places) and Cheaper Plan Margin could be ignored: the tests use the default value, or 0 and 100. Use 1.5, 0.8 and two margins.
- Gap 2: the Eco Agent component could drop its Goal Selection settings, or swap Exclusive Fact Groups and Starting Facts. One check that every setting reaches the agent.
- Gap 3: Wander could always pause for Min Pause, or always for Max Pause. `PausesLastBetweenMinAndMax` must see both a short and a long pause.
- Gap 4: a random point too near to be a walk is measured with the arrival radius, but only its default of 50 is tested. Use another.

**Planner**

- Gap 5: `EqualCostTiePrefersFewerActions` passes without the rule it is named after. A chain of four actions listed first against three actions at the same cost does catch it (tried).
- Gap 6: no test uses facts 32 places apart, so a 32-bit mistake would pass although agents may have 64 facts. Use ids 1 and 33.
- Gap 7: `FailEndsThePlan` fails at step 0, so a lost step looks right. Advance once first.
- Gap 8: two mistakes in the estimate for false effects pass, also in the random searches; either could make the planner miss the cheapest plan. Needs a new test (data not tried).
- Gap 9: registering an empty tag is never tried.

**Agents**

- Gap 10: a failure could be recorded for the wrong action: in the tests, an action's place in the plan is always its place in the list. Fail action 1 at step 0.
- Gap 11: "the action did not relieve its need" is never tried exactly at the threshold, nor with a second need.
- Gap 12: the debug view could show a need as it was at second 0, or wrong Weight, Urgency and Discouragement. Describe at a later second and check the three.
- Gap 13: Relieve Need lowers thirst exactly as fast as it grows, and starts at second 0. Two bugs were noticed only by the scenarios. Use 0.05 and second 3.
- Gap 14 (by reading): two checks cannot fail. `AddingDuringForEachMovesNothing` compares a reference with itself; `HeldBackGoalSaysWhy` ends on `Starts`, and should check `Ends`.

**Movement**

- Gap 15: three checks in the NavMesh move could be wrong unnoticed: an order after the pawn got another AI controller, the path-following component of the old controller still being listened to, and an order refused while a move runs (the old move must stop). Needs a new test, with a second controller.

**Benchmark**

- Gap 16 (by reading): `TargetSelection` has measured nothing since M2.15.3.2, when met goals stopped looking for targets: all its goals are met. It needs one that is not.

## 3. Old

- In the tables above: the three regression tests, two tests of later targets and the custom Move To.
- Text 1: a comment in `GoalWithMissingNeedIsReported` says the tests do not yet fail on warnings; they do.
- Text 2: the comment on `MakeDrinkCalling` names a parameter that is gone.
- Text 3: `FNavMeshTestWorld` promises a warning that the engine no longer logs.

## 4. Merges: 47 tests into 20, about 400 lines

The tests of a group share a setup and differ in one value or one check.

| Merge | Tests |
|---|---|
| 1 | Search: DepthLimitIsReported, DepthBudgetExactlyEnough |
| 2 | Search: NodeLimitIsReported, NodeBudgetExactlyEnough |
| 3 | Search: GoingInCirclesIsNoPlan, DepthCutIgnoresStatesAlreadyReached |
| 4 | Scratch.ResetWhenGoalAlreadyHolds, Trace.IsResetPerCall |
| 5 | Cursor.KeepsWholePlan into StepsThroughActions |
| 6 | WorldState: DefaultsToFalse, SetThenGet, ClearFact |
| 7 | Registry: AssignsSequentialIds, RegisterIsIdempotent, FindUnknownReturnsNone, GetTagRoundTrips |
| 8 | Targets.List.RemoveKeepsOtherTargets into RemovedHandleFindsNothing |
| 9 | CheaperPlan.OnlyWhileTheActionAcceptsANewTarget into RecordsWhyNothingWasCompared |
| 10 | Execution: ActionLeavingNeedHighFails, ActionLeavingNeedBelowThresholdSucceeds |
| 11 | Execution: EmptyActionSlotFailsPlan, ActionIndexOutOfRangeFailsPlan |
| 12 | Execution: ActionReachesCreatureLocomotion, NoLocomotionReachesActionAsNull |
| 13 | Planning: SatisfiedFactStartsTrueBelowThreshold, SatisfiedFactStartsFalseAtThreshold |
| 14 | Planning: SatisfiedFactTurnsFalseAtThreshold, SatisfiedFactChangeIsReportedOnce, SatisfiedFactStaysFalseWhenNeedDrops |
| 15 | Goals.Definition: UrgencyFollowsDrivingNeed, UrgencyUsesNeedCurve |
| 16 | Locomotion.NavMesh, no AI controller: FailsWithoutAIController, PointQueryWithoutAIControllerSaysWhy, PointQueryAndMovesShareTheirWarning, ReachTestWithoutAIControllerCannotTell |
| 17 | Locomotion.NavMesh, no movement component: FailsWithoutMovementComponent into WarnsOncePerReason |
| 18 | Locomotion.NavMesh, no navigation system: FailsWithoutNavigationSystem, PointQueryWithoutNavigationSystemSaysWhy |
| 19 | Locomotion.NavMesh, no NavMesh: PointQueryWithoutNavMeshSaysWhy, MoveWithoutNavMeshSaysWhy, ReachTestWithoutNavMeshCannotTell |
| 20 | Locomotion.NavMeshWorld: ReachTestToAPointAboveTheNavMeshSaysWhy, ReachTestAboveTheNavMeshCannotTell |

The reviewers proposed about as many again. Those stay apart: they check different situations, and one long test would say less when it fails.

## 5. Questions for Enrique

- Question 1: `IEcoWorldCheck` has no user outside the tests; five tests, about 170 lines, serve only it. Whether it stays is already open (open-questions.md, context-costs task). One of the five is in the first table anyway.
- Question 2: four more tests, about 165 lines, cover adding and removing agents outside the update, which the plugin never does. They go if points 41 and 42 of notes/m2-executor.md do (already open, M2 close).
- Question 3: `GetTypeHash(FEcoWorldState)` is used only by its own test.
- Question 4: `EcoTargetTests.cpp` has 4,044 lines. Split it into the list, looking for targets, failed targets, cheaper plans and stopped plans?

## Triage

By Enrique, 2026-12-25.

- Gaps 1 to 4: fixed. Their nine deliberate bugs each fail a test now.
- Section 1: the 54 tests are removed, with `AEcoTestPathHidingController`, one tag and four includes that only they used. Of the 233 deliberate bugs that still apply (bug 132's line has changed since), 209 fail a test, 7 crash the run and 17 go unnoticed: those of the open gaps.
- Gaps 5 to 16: fixed. Of 235 deliberate bugs (two added for Gap 14), 228 now fail a test, 6 crash the run and one goes unnoticed: bug 308, where `MoveTo` does not stop the old controller's move. No test can reach it: when a controller lets go of the agent, `OnControllerChanged` has already failed the move. That check in `MoveTo` is removed since.
- Gap 16: the benchmark's goals are no longer met but have no plan, so each re-score looks for every set, which it now checks (notes/m2-target-selection.md).
- Texts 1 to 3: fixed.
- The merges: done, 47 tests into 20. Every deliberate bug that failed one of the old tests fails the merged test in its place. Six more (330 to 335), for the merges that no bug touched, fail them too.
- Question 3: `GetTypeHash(FEcoWorldState)` is removed, and its line in the equality test.
- Question 1: `IEcoWorldCheck` is removed, with its flag, its trace event and its four remaining tests.
- Question 2: the four tests are removed. The code they covered is replaced by a refusal: an action of an agent in a store no longer runs outside a hold (point 41 of notes/m2-executor.md), with one test.
- Question 4: split into five files by test name (`EcoTargetTests.cpp`, `EcoTargetAgentTests.cpp`, `EcoTargetFailedTests.cpp`, `EcoTargetSwitchTests.cpp`, `EcoTargetPlanTests.cpp`), with their shared helpers in `EcoTargetTestHelpers.h`. No test changed.
