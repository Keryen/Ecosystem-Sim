# M2.5.5 Blocked targets

Settled by Enrique on 2026-12-23, who took Claude's leans on the audit of 9faecf3..7b4d80e (its Bugs 1, 2 and 5, Questions 1 to 3). Amends point 5 of m2-switching.md and point 30 of m2-executor.md.

## Design note (what and why)

- A free plant beside two blocked ones was never reached behind a fallback Wander: each failure held the whole goal back for 30 s, and the first plant was forgotten (60 s) just before the third one's turn.
- One rule for a goal's search: first without the targets that failed recently; only if that finds no plan, with them. So a blocked target loses to any other target and to any other way to the goal, whatever they cost.
- A failure blamed on the target holds the goal back only when that first search finds nothing. Otherwise the goal waits one re-score interval and goes on, and may interrupt a fallback.
- No new setting.

## Settled

1. **When the hold-back is decided:** once, in the update of the failure, after the targets are selected again and before the goals are scored. Scores and the other rules stay as they were. Others: at each re-score, one more search each time; longer default times, which only move the limit.
2. **For how long:** once a goal has failed on targets for Failed Target Seconds in a row, the next failure holds it back as any other does. The goal being met, however it came to be, or a hold-back ends the row. Otherwise a goal whose targets are all blocked would interrupt every other plan forever (point 30), since the first target is forgotten and counts as untried again.
3. **A walk to a failed target** is left for any plan that uses none, without comparing costs, as `SwitchTargets` leaves a failed target for any other. Other: only for a cheaper one, which keeps an agent on a blocked way.
4. **The warning about Failed Target Seconds not longer than Discouragement Seconds is removed:** a goal no longer waits out a hold-back between one target and the next. A short time only holds the goal back sooner (point 2).
5. **While the locomotion cannot tell** what is within reach in the update of the failure, the goal is not held back: there may be another target. Other: deciding at the first selection that can tell.
6. **While its movement is locked** (as an animation does), an agent cannot tell what is within reach, so it orders no walk that would be refused, and its goal is not held back. The lock is looked at last, after the path test, so a point no path leads to still reads out of reach and does not hide a worse target. A place the agent already stands at is within reach, as a move there arrives at once: otherwise an agent locked by its own eating animation would stop being at its food.
7. **One query:** the reach test, the random point and the reason of a refusal use `AAIController::BuildPathfindingQuery`, as the controller's moves do (`BuildPathQuery` in EcoNavMeshLocomotionComponent.cpp). The reach test first takes its point to the NavMesh as `MoveTo` does, so both end on the same floor.

Known limits: a walk ordered while locked by a plan already chosen (its target was moved, or the step before it ended) is still refused and fails its goal, and so do Wander and a walk to a place that is no target. An agent moved off its path while locked fails its walk as Interrupted once unlocked (review of M2.5.5.3, Bug 2 and Question 2; to settle). A goal that failed less than one re-score interval before another goal's plan ends still waits, and a fallback that starts meanwhile holds it back (review of M2.5.5.2, Question 1; the cost point 30 accepts). With so many blocked targets that trying them takes longer than Failed Target Seconds, the first is forgotten and tried again before the last. A goal that outranks the others interrupts them once per target it still has to try, and once more if the last one is gone when its turn comes: it then goes back to a failed one (review, Question 1; accepted, since point 2 limits it).

## Pieces

- M2.5.5.1 Another target or way first (Bug 1, Questions 1 and 2, Gaps 1 to 3).
- M2.5.5.2 A met goal's plan does not hold others back (Bug 2, Gaps 4 to 6). Left to M2.8: an old action whose End changes a fact that the new plan relies on (part of Gap 5), since M2.8 decides when a plan is checked again.
- M2.5.5.3 Movement queries: the engine's own path query for the reach test, the random point and the refusal (locomotion Option 2), a movement lock (Question 3), the missing warning (Bug 5), Gap 8.

Bugs 3 and 4 (texts of the debug view) are part of M2.5.4.2.
