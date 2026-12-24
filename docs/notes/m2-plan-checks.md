# When a running plan ends or is checked again (M2.6, M2.7, M2.8)

Settled on 2026-12-24: Enrique took Option 1 on all five questions, and the same day on two more from the review of M2.8.1, which changed rules 1, 2 and 4. After the review of M2.8.2, also the same day, Question 5 was reopened and its piece, M2.8.3, dropped. One note for the three tasks, because all three decide when a running plan stops being followed. Builds on m2-executor.md, m2-costs.md (lost targets), m2-switching.md, m2-cheaper-plan.md and m2-blocked-targets.md. Sources re-read by Claude on 2026-12-24: Ghallab, Nau and Traverso, 2.6.2 (Run-Lazy-Lookahead) and 24.2.2; Conway's monitoring slides; Côté 11.3.1; Rabin, Agent Reaction Time, 5.1 to 5.3; Orkin 2006 on replanning. Shadow of Mordor's throttling is from our notes on the talk, checked against its transcript in November.

## Design note (what and why)

- A plan is made from the facts of one moment. Today nothing looks at them again: an action starts even if a fact it needs has turned false since, and the creature walks on to a meal that can no longer finish its goal.
- One check answers the three tasks: can every step left still be done, from the facts as they are now, with targets that still exist? It goes through the steps on a copy of the facts, so it changes nothing.
- It is asked when an answer can still be used: before each action starts, and at each re-score while the creature is on its way.
- A plan that no longer works ends without counting as a failure, as a lost target does today. The creature chooses again in the same update or, when it was on its way, in the next, so it starts a new action one update later than after any other change of plan. Accepted (Enrique): one frame today; looked at again in M8, when agents update less often.
- Most of M2.6 and M2.7 is already built, by M2.5. The table shows what is left.

## What happens in each situation

| While a plan runs | Today | Proposed |
|---|---|---|
| Its goal is met some other way | Ends at the next re-score | The same |
| A better goal can be reached | Switches at the next re-score | The same |
| Its action fails | Ends as a failure; re-score at once | The same |
| The target of the current action is gone | Ends, not a failure; re-score at once | The same |
| The target of a later step is gone, another was chosen | The plan takes the other, if that set's walk has not started | The same |
| The target of a later step is gone, there is no other | Goes on until that step's turn, then ends | **Ends before the next action starts, or at the next re-score while on its way** |
| A fact that a later step needs turns false | Goes on; the action starts anyway | **The same as the row above** |
| A fact of the goal turns false after a step made it true | Goes on; the goal is planned for again once the plan ends | The same (rule 1) |
| A better target, or a cheaper way, appears on its way | Changes at the next re-score, by its margins | The same |
| Something appears, moves or unblocks nearby | Seen at the next re-score | The same (Question 3) |
| It is pushed away from the target it is using, or that target is moved | Finishes the action | The same (Question 2) |
| A fact the running action needed to start turns false | Finishes the action | The same (Question 2) |
| Its movement is locked and it changes target or plan, or its target is moved | The new walk is refused, which fails the plan and holds the goal back | The same, and also when the check ends the paused walk (Question 5) |
| Ending the old action changes what the new plan relies on | The new plan starts anyway | **Caught before its first action starts** |

Which facts can turn false on their own: only a need's Satisfied Fact, when the need grows past its threshold, and arrival facts. So the fact check matters to an action that needs a satisfied need, such as mating only while fed (M5). M2's rabbit has none: for it the check changes only the rows about targets.

## Rules

1. The check covers every step left (Question 1), but not the goal. A goal's fact can only turn false because a need grew back or, for an arrival fact, because the creature or its target moved (rule 2). For a goal that requires two needs, ending the plan then could send the creature back to eat each time it sets off to drink, forever; finishing it serves the second need, and the goal is planned for again afterwards. Looked at again if the world can change a goal's fact (M5). An action already running is not asked for its own preconditions again (Question 2).
2. **Arrival facts are never checked again**, whether the plan's walk has finished or it never needed one because the creature was already there. It counts as arrived for the rest of that plan, so a creature whose target is moved during an earlier step still does the next one where it stands. Two reasons found in the code: the facts are about the target last chosen, which can differ from the one the plan holds; and a walk can end slightly short of its target (the Movement guide says so, and that the action there still runs). Checked again, such a creature would walk and drink in a loop.
3. An action that is using its target is never stopped by the check. Only one that accepts a new target is, as for a cheaper plan. Such a walk ends because of a later step's lost target even while the locomotion cannot tell what is within reach, as in a fall, although another target may exist: rare, and the creature chooses again as soon as it can tell (Enrique, review of M2.8.2).
4. A plan just made passes the check, as both start from the same facts, so it ends this way only after something else has changed. This does not promise progress: if a fact a step needs keeps turning false before that step's turn, the creature keeps planning again.
5. On the way, the check runs after the targets were changed and before the comparison with cheaper plans, which then only sees plans that still work.
6. No throttle in M2. Each re-score at once follows something that happened once, and a failed goal already waits. Shadow of Mordor throttled what caused replans, never the planner. Many creatures replanning in one frame is measured in M8.

## What the engine already does

- Unreal keeps "needed to start" and "must keep holding" apart, and makes the second a choice: an ability's `ActivationRequiredTags` against an effect's `OngoingTagRequirements`; a StateTree state's `EnterConditions`; a Behavior Tree decorator's abort mode, `Self` or `None` (`EBTFlowAbortMode`).
- Nothing to reuse for the check itself: facts and plans are ours. `UPathFollowingComponent` already reports a walk that is blocked, interrupted or left without a path, so those stay failures of the walk.

## Settings and debug view

- Settings for designers: none.
- The debug view's **Last lost target** line becomes **Last stopped plan**: the goal, the action it was on, and why: the target of which action is gone, or which fact changed and which action needs it.

## Left out

- A goal or action that ends another action early (Conway: stop walking once the target is in range). The cheaper plan covers it where a shorter way exists; revisit with M6's foxes, which attack from a distance.
- Skipping a step whose effect already holds, or going back one (Progress-Plan). Planning again costs about as little and gives the same steps.
- Reactions such as a hit or a predator: M5 (open-questions.md).
- A plan step for another creature's sake, and repairing a plan instead of replacing it.

## Questions (settled: Option 1 on 1 to 4, Option 2 on 5)

**Question 1. What is checked before an action starts?**
- Option 1 (Claude's lean): all the steps left and the goal (the goal was taken out after the review of M2.8.1, rule 1). A creature does not start a step that has become pointless, such as gathering food for a nest that is gone. It is Run-Lazy-Lookahead's plan simulator.
- Option 2: only that action's own preconditions, as plan.md says for F.E.A.R. Simpler to explain, but the creature finds out late, after doing the useless steps.

**Question 2. Must what an action needed to start keep holding while it runs?**
- Option 1 (Claude's lean): no. An action that has started finishes, unless a better goal takes over or its target is gone. A programmer's action that cares can check by itself and fail with a reason. Cost: a creature pushed off the shore finishes its drink there. Nothing in M2 pushes creatures.
- Option 2: only its place: it stops when the creature no longer stands at the target. It needs a memory of where the walk ended, which was removed on 2026-12-23, or rule 2's loop appears.
- Option 3: a checkbox per action, as a Behavior Tree decorator has. The most control, one more thing to set on every action. It fits M5, when eating and drinking exist as built-in actions.

**Question 3. When does a creature notice that something changed around it?**
- Option 1 (Claude's lean): at its next re-score, as today: within Evaluation Seconds, 0.5 by default, so about 0.25 s on average. People take 0.2 to 0.4 s to react (Rabin), so it does not look slow.
- Option 2: a target that appears, goes or moves asks every creature in range for a re-score at once. Faster, but a field of plants growing would make a whole herd think in the same frame, and it loses the spread between creatures.

**Question 4. May a failed goal interrupt a fallback, such as Wander, before its Discouragement Seconds (30) are over?** (m2-executor.md, point 30, left to this task. A failure blamed on a target already does while another target or way is left.)
- Option 1 (Claude's lean): not yet. Since blocked targets are handled, what is left are failures such as a locked movement or an interrupted walk. Decide with M2.11's rabbit on screen. **Kept on 2026-12-24 after M2.11.4 (Enrique; decisions.md)**: nothing in the plugin or its sample stops a walk today, so it is decided with the movement lock.
- Option 2: yes, after one re-score interval, as a fallback has nothing to finish. A goal that keeps failing would then stop the Wander every half second.

**Question 5 (reopened: Option 2). What happens to a change of mind while the creature's movement is locked?** (Found by the guide test of M2.5.4, 2026-12-24.) A hit reaction locks a walking creature: its walk pauses. If at the next re-score it changes to a better target or a cheaper plan, or its target is moved, Move To Target orders a new walk, which is refused as MovementLocked. The goal is then held back, up to 30 s behind a Wander, though no action did anything wrong.
- Option 1 (Claude's lean): while the movement is locked, a walk under way keeps its target and its plan, and Move To Target orders nothing new. The re-score after the unlock decides. The locomotion says whether the movement is locked, which it already knows. An action that starts a walk during a lock still fails at once, as settled on 2026-12-24.
- Option 2: leave it, documented in the guide (as it is now), until an animation locks movement in play. **Taken instead on 2026-12-24 (Enrique)**: nothing in the plugin or its sample locks movement, in the engine only the Blueprint node Lock AI Resources with Animation was found to, and a hit reaction will end the plan or pause goal selection (M5), so the change of mind never meets a lock. Option 1 was built and worked, but it held a case nobody has.

## Pieces

- M2.8.1 The check: a function in EcoPlanner, tested without a world. As built: `EcoPlanner::FindUnmetFact` returns the first fact in the way and the step that needs it, which the debug view will name; facts the caller names, the arrival facts, are not checked. It shares `ApplyEffects` with the executor, so the check and the execution change facts the same way. It knows no targets: M2.8.2 looks those up.
- M2.8.2 Using it: before each action starts and on the way, for facts and for targets of later steps. The lost target of today joins it. As built: `EcoPlanExecution::Tick` checks before each start, `StopPlanOnTheWay` at a re-score, and both record why in `FEcoGoalMemory::LastStoppedPlan`. A target only a later step uses, gone just before an action starts, ends the plan even if there is another; the re-score in the same update plans with that one.
- M2.8.3 No change of mind during a lock: dropped before it was committed (Question 5).
- M2.8.4 Debug view: Last stopped plan. As built: the line gives the goal, the action the plan was on, and which action lost its target or needs which fact to be true or false; the Plan line says when a plan was just stopped and the creature has not chosen again yet. The comparison's outcome `TargetGone` is removed, as an update stops such a plan first; `ChangeToCheaperPlan` called on one warns, raises an ensure and compares nothing.
- M2.8.5 Guides: Running actions, While a plan runs, the debug view.
- M2.6 and M2.7 get no code of their own: M2.8.2 also makes sure that every row of the table has a test, and they are ticked with it.
