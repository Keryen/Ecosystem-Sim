# M2: goal selection

Drafted by Claude; decisions chosen by Enrique on 2026-12-03. Sources: Graham, An Introduction to Utility Theory and Practical Utility AI (read and watched by Enrique); Evans, The Sims 3 personalities (notes from a summary); Dill, Dual-Utility Reasoning, section 3.3 (checked by Claude); Conway and Jacopin (GDC 2015 decks, AI Planning Analytics); Graham's discouragements segment (confirmed from the 2024 video's slides by the planning chat, 2026-12-03).

## Design note (what and why)

- **A goal is data.** `FEcoGoalDefinition`, on the agent component until the species asset exists: a `Goal.*` tag, the planner facts it wants (tags, turned into fact ids for `FEcoPlanGoal`), the need that drives it, and a weight. Its score is the need's urgency now times the weight. Weights are tiered, survival far above the rest (Evans). One fallback goal has no need and a fixed score (explore or idle), so a creature always has something to do.
- **The highest score wins, deterministically.** With a handful of goals whose scores keep moving, the top choice changes naturally; weighted random would make survival choices look like bugs. Variety comes from differences between creatures fixed at spawn, so every choice stays explainable. Revisited in M6, where Dill's dual utility (ranks, then weight-based random among plausible options) is the first candidate, especially once creatures interact.
- **Hysteresis.** The current goal's score is multiplied by an inertia factor, tunable per species, so a rival must beat it clearly before the creature switches. A need that was just satisfied drops in value, so it stays quiet without extra rules (Evans).
- **When.** Goals are re-scored on a short timer, staggered across creatures, and at once when a plan finishes or fails, never every frame (Graham). The world subsystem runs this; its budget comes with the executor.
- **NoPlan is normal.** If the winner has no plan, the next-best goal is tried in the same evaluation (Jacopin: shipped games fail plans most of the time, unseen). A goal that failed recently gets a discouragement, a multiplier that fades back to 1 over time, so it is not retried at every evaluation.
- **Explainable.** Each creature keeps its last evaluation: every goal's urgency, weight, inertia and discouragement factors and its final score, so the debug view can show why the winner won.
- **Testable core.** Scoring and selection are plain functions over a creature's state and its goal definitions, tested without a world, like the needs maths.
- **Not now.** Short reactions below an urgency threshold (Tomb Raider) wait for threats; extra considerations per goal (geometric mean, discouragements as a separate list, Graham's 0.5 anchor as guide advice) wait until a goal needs more than urgency × weight.
- **Done when:** tests for scoring, hysteresis, discouragement and NoPlan fallback; designer tooltips on every goal property; a Goals page in docs/guide/; goal scores in the minimal debug view by tag name.

## Settled (2026-12-03, Enrique)

1. Goals as data with a tag, wanted facts, a driving need and a tiered weight; score = urgency × weight; one fallback goal with a fixed score.
2. Highest score after hysteresis; no random selection in M2; dual utility is the first candidate in M6.
3. Inertia multiplier on the current goal, per species.
4. Re-score on a staggered timer and when a plan ends.
5. NoPlan falls back to the next goal; recent failures get a fading discouragement.
6. The last evaluation is kept per creature for the debugger.
7. Pure functions, tested without a world; reactions and extra considerations later.
