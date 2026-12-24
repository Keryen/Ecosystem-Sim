# M2.5.5 Blocked targets

Settled by Enrique on 2026-12-23, who took Claude's leans on the audit of 9faecf3..7b4d80e (its Bugs 1, 2 and 5, Questions 1 to 3). Amends point 5 of m2-switching.md, point 30 of m2-executor.md and point 5 of m2-locomotion-adapter.md (OffPath).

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
6. **A walk waits while the agent's movement is locked** (as an animation does), and sets off once unlocked: the engine only pauses a walk under way, so a new one does the same, and nothing is wrong with the way, the target or the goal. An agent moved off its path meanwhile gets its order again from where it is.
   - The locomotion waits, not each action, so Move To Target, Wander and a project's own walks need nothing. The move reads Moving with a `WaitReason`, which the debug view shows: a forgotten unlock is an agent that stands still, not a failure.
   - What is within reach does not depend on a lock. (M2.5.5.3 first answered "cannot tell" while locked, which selected the targets again at every update and needed an exception for the place the agent stands at.)
   - The engine has no event for an unlock, so a next-tick timer looks for it while an order waits, and only then. Not the component's own tick: Auto Activate and Deactivate turn that on and off (review, Bug 1).
   - The engine is asked first and the lock counts only if it refuses, so its own test decides whether the agent is already there. A destination no path reaches therefore fails after the unlock, not before.
   - An order that fails once unlocked fails as any other: OffNavMesh or NoPath, if the agent was moved to where no path starts or leads.
   - Others: the walk fails without holding its goal back, which orders it again every 0.5 s and interrupts the fallback each time; a documented limit.
7. **One query:** the reach test, the random point and the reason of a refusal use `AAIController::BuildPathfindingQuery`, as the controller's moves do (`BuildPathQuery` in EcoNavMeshLocomotionComponent.cpp). The reach test first takes its point to the NavMesh as `MoveTo` does, so both end on the same floor.

Known limits: a waiting walk has its Move Effect although the agent stands still, as a paused one does. An agent pushed back along its own path during a lock is on it for the engine (`UPathFollowingComponent::IsOnPath` looks only at the polygon), which sends it straight to the end of the segment it was on: past a corner that can end Stuck and blame the target (review of M2.5.5.4, Bug 2). A goal that failed less than one re-score interval before another goal's plan ends still waits, and a fallback that starts meanwhile holds it back (review of M2.5.5.2, Question 1; the cost point 30 accepts). With so many blocked targets that trying them takes longer than Failed Target Seconds, the first is forgotten and tried again before the last. A goal that outranks the others interrupts them once per target it still has to try, and once more if the last one is gone when its turn comes: it then goes back to a failed one (review, Question 1; accepted, since point 2 limits it).

## Pieces

- M2.5.5.1 Another target or way first (Bug 1, Questions 1 and 2, Gaps 1 to 3).
- M2.5.5.2 A met goal's plan does not hold others back (Bug 2, Gaps 4 to 6). Left to M2.8: an old action whose End changes a fact that the new plan relies on (part of Gap 5), since M2.8 decides when a plan is checked again.
- M2.5.5.3 Movement queries: the engine's own path query for the reach test, the random point and the refusal (locomotion Option 2), a movement lock (Question 3), the missing warning (Bug 5), Gap 8.
- M2.5.5.4 A walk waits for the unlock (review of M2.5.5.3, Bug 2, Questions 1 and 2; Enrique took Claude's lean).

Bugs 3 and 4 (texts of the debug view) are part of M2.5.4.2.
