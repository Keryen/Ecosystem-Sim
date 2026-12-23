# M2.5.5 Blocked targets

Settled by Enrique on 2026-12-23, who took Claude's leans on the audit of 9faecf3..7b4d80e (its Bugs 1, 2 and 5, Questions 1 to 3). Amends point 5 of m2-switching.md and point 30 of m2-executor.md.

## Design note (what and why)

- A free plant beside two blocked ones was never reached behind a fallback Wander: each failure held the whole goal back for 30 s, and the first plant was forgotten (60 s) just before the third one's turn.
- One rule for a goal's search: first without the targets that failed recently; only if that finds no plan, with them. So a blocked target loses to any other target and to any other way to the goal, whatever they cost.
- A failure blamed on the target holds the goal back only when that first search finds nothing. Otherwise the goal waits one re-score interval and goes on, and may interrupt a fallback.
- No new setting.

## Settled

1. **When the hold-back is decided:** once, in the update of the failure, after the targets are selected again and before the goals are scored. Scores and the other rules stay as they were. Others: at each re-score, one more search each time; longer default times, which only move the limit.
2. **A failed target that is not remembered** (Failed Target Seconds 0) holds the goal back as any failure does: otherwise a blocked target would restart the fallback at every re-score (point 30).
3. **A walk to a failed target** is left for any plan that uses none, without comparing costs, as `SwitchTargets` leaves a failed target for any other. Other: only for a cheaper one, which keeps an agent on a blocked way.
4. **The warning about Failed Target Seconds not longer than Discouragement Seconds is removed:** a goal is now held back only when nothing untried is left, so what is forgotten meanwhile no longer matters.

Known limits: with so many blocked targets that trying them takes longer than Failed Target Seconds, the first is forgotten and tried again before the last. A goal that outranks the others interrupts them once per target it still has to try.

## Pieces

- M2.5.5.1 Another target or way first (Bug 1, Questions 1 and 2, Gaps 1 to 3).
- M2.5.5.2 A met goal's plan does not hold others back (Bug 2, Gaps 4 to 6).
- M2.5.5.3 Movement queries: the engine's own path query for the reach test, the random point and the refusal (locomotion Option 2), a movement lock (Question 3), the missing warning (Bug 5), Gap 8.

Bugs 3 and 4 (texts of the debug view) are part of M2.5.4.2.
