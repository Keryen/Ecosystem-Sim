# M2.5.5 Blocked targets

Settled by Enrique on 2026-12-23, who took Claude's leans on the audit of 9faecf3..7b4d80e (its Bugs 1, 2 and 5, Questions 1 to 3). Amends point 5 of m2-switching.md and point 30 of m2-executor.md.

## Design note (what and why)

- A free plant beside two blocked ones was never reached behind a fallback Wander: each failure held the whole goal back for 30 s, and the first plant was forgotten (60 s) just before the third one's turn.
- One rule for a goal's search: first without the targets that failed recently; only if that finds no plan, with them. So a blocked target loses to any other target and to any other way to the goal, whatever they cost.
- A failure blamed on the target holds the goal back only when that first search finds nothing. Otherwise the goal is planned again in the same update, so no fallback starts between one target and the next (M2.11.5; until then it waited one re-score interval).
- No new setting.

## Settled

1. **When the hold-back is decided:** in the update of the failure, when `UpdatePlan` gets to the failed goal: it looks for another way first, and records the failure only if there is none (since 2026-12-27, decisions.md; until then the failure was recorded at once and taken back before the scoring). If a better goal takes over in that update, nothing is recorded. Others: at each re-score, one more search each time; longer default times, which only move the limit.
2. **For how long:** until every target and way has been tried. The limit of Failed Target Seconds in a row, and what ended that row, went on 2026-12-27 (m2-failed-actions.md, rules 3 and 4): nothing is forgotten on the way to a goal, so its tries end by themselves.
3. **A walk to a failed target** is left for any plan that uses none, without comparing costs, as `SwitchTargets` leaves a failed target for any other. Other: only for a cheaper one, which keeps an agent on a blocked way.
4. **The warning about Failed Target Seconds not longer than Discouragement Seconds is removed:** a goal no longer waits out a hold-back between one target and the next. A short time only brings a failed target back sooner.
5. **While the locomotion cannot tell** what is within reach in the update of the failure, its targets count as not there: with no other way, the goal is held back like any other. Until 2026-12-27 it only waited one re-score interval, for at most Failure Memory Seconds. That needs a failure while the agent is in the air or off the NavMesh, and cost a time limit and a second kind of failure (decisions.md).
6. **A walk ordered while the agent's movement is locked** (as an animation does) fails at once with `MovementLocked`, without blaming its target (Enrique, 2026-12-24). A walk already under way pauses and goes on, as the engine does by itself; if the agent was moved off its path meanwhile, it ends as Interrupted, which stops the plan without failing it (since 2026-12-27, m2-failed-actions.md, Question 2).
   - Why: a lock still held when a walk is ordered is a mistake in the action or its animation, and a failure shows it. A hit reaction is not a lock: it will end the plan or pause goal selection (open-questions.md, M5).
   - What is within reach does not depend on a lock. (M2.5.5.3 first answered "cannot tell" while locked, which selected the targets again at every update and needed an exception for the place the agent stands at.)
   - The lock is read before the order, since what listens to the engine's refusal can unlock it there, and the refusal would then read NoPath and blame the target (review of M2.5.5.4, Gap 1).
   - Others: the locomotion keeps the order and starts it once unlocked. Built and removed the same day: it needed a timer, since the engine reports no unlock, and a forgotten unlock looked like an agent that waits.
7. **One query:** the reach test, the random point and the reason of a refusal use `AAIController::BuildPathfindingQuery`, as the controller's moves do (`BuildPathQuery` in EcoNavMeshLocomotionComponent.cpp). The reach test first takes its point to the NavMesh as `MoveTo` does, so both end on the same floor.

Known limits: a walk refused for a lock fails its goal as any other failure does. With nothing else to do the agent tries again at the next re-score; a goal that would have to interrupt a fallback waits out Discouragement Seconds, 30 by default (open-questions.md). A paused walk keeps its Move Effect although the agent stands still. An agent pushed back along its own path during a lock is on it for the engine (`UPathFollowingComponent::IsOnPath` looks only at the polygon), which sends it straight to the end of the segment it was on: past a corner that can end Stuck and blame the target (review of M2.5.5.4, Bug 2). A goal that failed less than one re-score interval before another goal's plan ends still waits, and a fallback that starts meanwhile holds it back (review of M2.5.5.2, Question 1; the cost point 30 accepts). A goal that outranks the others keeps them waiting until it has tried each of its targets; if the last one disappears while the agent walks there, it goes back to a failed one (review, Question 1; accepted, as that is one try more).

## Pieces

- M2.5.5.1 Another target or way first (Bug 1, Questions 1 and 2, Gaps 1 to 3).
- M2.5.5.2 A met goal's plan does not hold others back (Bug 2, Gaps 4 to 6). Left to M2.8: an old action whose End changes a fact that the new plan relies on (part of Gap 5), since M2.8 decides when a plan is checked again.
- M2.5.5.3 Movement queries: the engine's own path query for the reach test, the random point and the refusal (locomotion Option 2), a movement lock (Question 3), the missing warning (Bug 5), Gap 8.
- M2.5.5.4 A walk waits for the unlock (review of M2.5.5.3, Bug 2, Questions 1 and 2). The wait was then removed (Enrique): point 6.

Bugs 3 and 4 (texts of the debug view) are part of M2.5.4.2.
