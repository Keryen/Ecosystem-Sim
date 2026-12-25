# M2.15 Targets chosen goal by goal

Settled by Enrique on 2026-12-24: Option 1 on the three questions. Enrique decided the change itself: goals are scored first, then targets are chosen for one goal at a time. Changes "When selection runs" in m2-targets.md and "Targets are selected before goals are scored" in m2-costs.md. Sources re-read by Claude on 2026-12-24: the notes on Graham, Practical Utility AI (choose the action first, then its target: more complex, but can be faster); Orkin, Three States and a Plan, Difference #3 (what is expensive to know is asked on demand, only when necessary). Orkin also shows the other side: targeting systems outside the planner choose the target in focus. That stays: the selector is still outside the search and runs before it.

## Design note (what and why)

- Today, at each re-score, a creature chooses a target for every set of kinds its actions name, and only then scores its goals. A creature that is neither hungry nor thirsty still looks for plants and water.
- After this change it scores its goals first, goes down the list from the best, and looks for targets just before it plans each goal, only for the sets that goal can use. It stops at the first goal with a plan.
- The planner still gets its targets before it searches: an action with no target is left out, and distance is part of the cost.
- Which goal wins does not change, nor how a target is chosen. What is saved is the looking.

## What happens in each situation

| Situation | Targets looked for |
|---|---|
| A goal is already met | None for it |
| A goal waits to retry, or is held back while the creature is busy | None for it |
| A goal scores above 0 and its turn comes | Its sets, just before it is planned |
| The running plan's goal is reached in the list, so the plan stays | Its sets, so the plan can change to a better target or a cheaper way, as today |
| Goals below the one followed | None for them |
| Two goals use the same set | Once per re-score |
| An action blames its target | The failed goal's sets, before scoring, to decide whether the goal is held back (m2-blocked-targets.md, rule 1) |
| The locomotion cannot tell what is within reach | Only the sets looked for at the last re-score are tried again at each update; a changed answer asks for a re-score, as today |

## Rules

1. **The sets a goal can use** are worked out once, when the creature is added (`FEcoAgentPlanning::Build`): from the goal's facts back through every action that can bring one about, then through what those actions need, and so on. It can name a set the cheapest plan ends up not using, never miss one it needs.
2. **Only a goal's own actions count for it.** Its search uses no other action, and the memory of a goal with no plan compares only its own actions and the facts it depends on (`FEcoGoalMeans`). So a plant that appears no longer makes the creature plan Drink again.
3. **A failure is judged by the failed goal's sets.** Today a goal is not held back while any set reads CannotTell, even one it does not use (open-questions.md, M2.7, review of M2.5.5.3); this settles it.
4. **Extra Cost and Target Priority** are asked only for the goals whose turn comes, a goal remembered as having no plan included, since its costs are part of what is compared. Choosing asks each action once per re-score, and each target once. Two later steps ask again on purpose, about the targets the running plan holds: whether to change to a better target, and whether another way is cheaper.

## What the engine does

Nothing here replaces an engine system. The engine's Environment Query System also runs a query when a behavior asks for it, not ahead of time. The reach test stays the engine's own (`TestPathSync`).

## Settings and debug view

No new setting. The debug view says which sets were not looked for, and why (Question 3), in grey, as nothing is wrong. Its "Other actions" are only those the plan's goal can use: nothing was checked for the others.

## Questions

**Question 1. A goal that requires an arrival fact** ("be at the nest"). Gone since M2.16.2: no goal can name a place any more (m2-at-target.md, Question 2), so nothing is looked for before scoring except for a failed target. As settled for M2.15: such a goal could only be scored once the creature knew whether it was there; the guide advised against these goals, but they worked.
- Option 1 (taken): look for the targets of those facts before scoring, only for creatures with such a goal. They go on working, and nobody else pays.
- Option 2: score them with what the creature knew at its last re-score. No special case, but the creature can set off for the place where it already stands.

**Question 2. The arrival fact of a set that was not looked for.**
- Option 1 (taken): false until the set is looked for again. A fact is never left true after the creature has walked away.
- Option 2: it keeps its last value. The debug view can then say that a creature is at the water long after it left. No plan is made with it, as a goal looks for its own sets first.

**Question 3. What the debug view shows for a set that was not looked for.**
- Option 1 (taken): "not looked for", with no target, and why: the best goal that can use the set is met, scores 0, waits to retry, may not interrupt the running plan, or ranks below a goal that had a plan; or no goal can use it. What is on screen is always what the creature knew when it decided.
- Option 2: the last target found, with how long ago. More to see, but it may be gone or no longer the best.

## Pieces

- M2.15.1 Benchmark: what looking for targets costs today (below).
- M2.15.2 The actions and sets each goal can use: worked out in `Build` (`FEcoAgentPlanning::GoalMeans`). Nothing uses them yet. A set also counted when the goal, or an action it can use, needed its arrival fact; since M2.16.2 the actions' own sets are enough.
- M2.15.3 Goal by goal, in two steps:
  - M2.15.3.1 Each goal's own memory: a goal with no plan is searched again only when something it can use changes (rule 2).
  - M2.15.3.2 The new order of the update, with rules 3 and 4. The benchmark again.
- M2.15.4 Debug view (Question 3, "Settings and debug view"), checked on screen.
- M2.15.5 Guides: Targets, the debug view and the C++ page.

Built in the main folder beside M2.11, which goes on in another chat (Enrique). The scenarios of M2.11 are run before and after M2.15.3.

## Left out

- The search over all targets inside one selection: M5's spatial grid.
- Changing the target inside a failed plan at once (decisions.md, 2026-12-24).
- Facts from outside the agent, such as rain (open-questions.md, M5).

## Measured

`EcoSim.Benchmark.Agent.TargetSelection`, 2026-12-24, development editor build: the re-score of a creature whose needs are all met, on a real NavMesh, with Move To Target's own priority curve. "Without" is the same re-score with no target list, so nothing is looked for: about what such a creature should cost after M2.15.3.

| Sets of kinds | Targets in the world | Today | Without |
|---|---|---|---|
| 2 | 20 | 14.7 µs | 0.3 µs |
| 2 | 200 | 52.8 µs | 0.5 µs |
| 4 | 20 | 23.0 µs | 0.5 µs |
| 4 | 200 | 76.4 µs | 0.3 µs |
| 4 | 1000 | 370 µs | 0.7 µs |

- One reach test takes 3.3 µs near or far, and one arrival test 0.8 µs. With many targets, most of the time goes to measuring and ranking them.
- At two re-scores a second, 1000 such creatures with 2 sets and 200 targets take about 105 ms of each second, 1.8 ms of each frame at 60 frames per second.
- This is the best case. A hungry creature still looks for its food, so it saves only the sets of its other goals.

After M2.15.3.2 (same benchmark and build, 2026-12-24): the same re-score takes 0.35 µs with 2 sets, whatever the number of targets, and 0.44 to 0.55 µs with 4, against 0.29 to 0.36 µs with no target list. The 1000 creatures above now take under 1 ms of each second.

Since 2026-12-25 the benchmark measures an agent whose goals are not met and have no plan, so every re-score looks for a target for each set; before, it had stopped measuring target selection. Same build, the range of two runs: 12 to 13 µs with 2 sets and 20 targets, 45 to 52 µs with 200; 23 to 32 µs with 4 sets and 20 targets, 69 to 91 µs with 200 and 329 to 350 µs with 1000. Without a target list, 0.4 to 0.8 µs.
