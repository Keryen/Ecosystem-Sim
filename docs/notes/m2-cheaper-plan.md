# M2.5.4 Cheaper plan (context costs, piece d)

Settled on 2026-12-23: Enrique took Claude's lean, Option 1, on all five questions. Builds on docs/notes/m2-context-costs.md (point 7) and docs/notes/m2-switching.md. Sources re-read by Claude on 2026-12-23: Conway's Tomb Raider deck, the open-ended actions slides ("we can still find a different Plan with a lower total cost than the remaining cost of the current Plan for that Goal"; his score multiplier is only for targets that are not the preferred one) and the debugging slides ("Why haven't we been able to create a better Plan while the current Plan is active?"); Ghallab, Nau and Traverso, 2.6.2 and 2.6.4 (replanning while acting catches opportunities; keeping a plan stable matters to people watching).

## Design note (what and why)

- While a creature is on its way, a clearly cheaper way to the same goal replaces its plan: heading for clover 15 m away, it takes grass that has grown 3 m from it, though another walk and another eat use it.
- Today the running goal is never planned again: the creature walks past the grass. Switching (M2.5.3) changes only between targets of one set of kinds.
- Costs decide, not priorities: the planner compares ways by cost, and these are two ways.
- The comparison is with what is left of the plan, so the part already walked counts for nothing.
- Leaving a plan this way is not a failure.

## How it would work

At each re-score that keeps the running plan, after `SwitchTargets` (`EcoPlanExecution::ChangeToCheaperPlan`):

1. Only while the running action has started and can be left (Question 3).
2. Cost left: what the plan's remaining actions cost now, each walk measured to the target the plan holds. If one of those targets is gone there is nothing to compare, and the plan goes on until that target's turn.
3. One search for the same goal from the facts as they are now. For a set the plan uses, the search takes the held target, so another target of the same kinds never wins here: that stays the priorities' decision. A set whose chosen target failed recently is left out, so a creature never leaves a good way for one that just failed.
4. If the plan found is cheaper than the cost left by more than the margin (Question 2) and is not the same steps, the running action ends as aborted and the new plan starts. The goal, its held urgency and its memory stay.
5. Each change makes the next one harder, by the count `Target Inertia` uses (`TargetChanges`), which the new plan carries on. The count is back at 0 when an action finishes and when a goal gets a new plan. One count for both, so a creature that has just changed to a better clover does not turn to grass at the next re-score.

The debug view shows the cost left beside the plan, the cheapest other way when one was found, and the last time a cheaper plan replaced one.

6. The search's arrival facts are about the targets the plan holds, not the ones last chosen, and a running walk has not arrived until it finishes (review of M2.5.4.1, Bug 1 and Question 1). Otherwise a creature passing beside another plant would eat its own from afar, and one behind a thin wall from its target would stop there.

## Questions (settled: Option 1 on each)

**Question 1. Now, or with M2.7 Replanning triggers?**
- Option 1 (Claude's lean): now. The costs, the held targets and the change count are in place, and it completes M2.5's "done when".
- Option 2: in M2.7, with the other reasons to plan again. It matters only to a creature with two ways to one goal, which M2.11's graybox rabbit may not have.

**Question 2. How much cheaper is clearly cheaper?** Point 7 said "by point 6's multiplier", but since then `Target Inertia` compares priorities, not costs. With the default costs, and clover and grass as in the guide's example but equally costly to eat, the creature leaves its walk for grass closer than:

| Clover still | Option 1: 0.5 cheaper | Option 2: 1.25 times | Option 3: 1.5 times | Option 4: any |
|---|---|---|---|---|
| 20 m away | 15 m | 12 m | 6.7 m | 20 m |
| 10 m away | 5 m | 4 m | never | 10 m |
| 5 m away | never | never | never | 5 m |

- Option 1 (Claude's lean): a margin of its own per goal, in the unit of Cost, 0.5 by default. The designer can read it as a distance: 5 m with the default Cost Per Distance. It doubles after one change, and so on.
- Option 2: a multiplier of its own per goal. It needs no change if all costs are scaled, but the fixed costs of the actions count in it, so the same saving can be enough for a short plan and not for a long one.
- Option 3: `Target Inertia` for both, one setting. The same 1.5 is mild on priorities and nearly forbids changes on costs.
- Option 4: any cheaper plan, as Conway's slides say. Two ways of nearly equal cost could turn a creature back and forth.

**Question 3. Which running actions can be left?**
- Option 1 (Claude's lean): those that accept a new target (`AcceptsNewTarget`, true for Move To Target): on its way, a creature can change its mind; eating or drinking, it finishes. No new function.
- Option 2: a function of its own on `FEcoAction`, so an action could allow one and not the other.
- Option 3: any action. A meal nearly finished could be left for a cheaper one.

**Question 4. Where does an action's cost left come from?** Conway asks for it on each action.
- Option 1 (Claude's lean): `GetExtraCost`, asked again with the held target. Move To Target's already falls as the creature gets nearer, and it is the only built-in action that Question 3 lets a creature leave. Its base Cost stays until it finishes.
- Option 2: a new function, `GetRemainingCost`, by default Cost plus the extra cost. Needed once a long action that is not a walk, such as grazing, can be left (M5).

**Question 5. When is the extra search made?** Today a creature on its way makes none for its running goal.
- Option 1 (Claude's lean): at every re-score while the running action can be left and some action outside the plan could be used. Simple, and its cost is measured with a benchmark in the piece. Built without the second condition (Claude, 2026-12-23): any action of the agent outside its plan passes it, even one for another goal, so it would almost never save a search.
- Option 2: only when something changed since the last one: a fact, or an action that gained a target. Distances change at every step, so grass that comes nearer as the creature walks would be missed.

## Known consequences

- Cost weighs what a designer says it weighs: a cheaper way wins even if its food is worse, unless the worse food costs more to eat (the guide's Two ways to reach one goal).
- A better but farther target makes its own way cost more (M2.5.3.1.1, Question 2), and with this piece that can also end a walk under way. Point 5's shared count makes that rarer.
- The walk stops and the next one starts at the following update, as when goals change.

## Pieces

- M2.5.4.1 The comparison and the change of plan, with its benchmark. As built: `ChangeToCheaperPlan` in EcoPlanExecution.cpp, `Cheaper Plan Margin` on the goal. The search adds costs from the last action to the first and the cost left is added from the first, so a rounding error could make the same plan look cheaper with a margin of 0; the same steps never start again. The benchmark `EcoSim.Benchmark.Agent.CheaperPlan` (2026-12-23): the comparison adds about 1 µs to a re-score with 10 actions, 3 µs with 50, and 12 µs with 50 of which some combine, so the search visits 69 nodes instead of 5 (the budget is 256). No search is skipped for now; if many agents make it matter, the search could stop at the cost to beat. `Cheaper Plan Margin` is at least 0.1 (Bug 2: a margin of 0 does not grow), and `Build` warns about one of 0 or less set from code (Question 3).
- M2.5.4.2 Debug view, with Bugs 3 and 4 of the audit of 9faecf3..7b4d80e. Conway's debugging slides re-read on 2026-12-24.
  - The comparison itself writes down how it went (`FEcoPlanComparison`), so the view repeats no rule and makes no search. The last re-score's is shown under the plan: the cost left and the other way with its cost, or why nothing was compared.
  - The search returns only the cheapest plan, so while that is the running one the view says so and names no other way: that would take a second search.
  - The last change of plan keeps a line of its own, as the last switch and the last failure do. Other: one list of recent events for all of them, left to M3's history view, which needs it for every decision.
  - Bug 3: the plan also keeps which actions were left out because their target failed recently, apart from those with no target. Bug 4: right after a change, the goal's line says that the plan changed, and why.
  - Review (2026-12-24): the cost left counts the way to a target that failed recently (Bug 1). The view does not say that the rest of a plan no longer reaches its goal: left to M2.8, which checks the steps left (Question 1; open-questions.md).
- M2.5.4.3 Guides: Changing to a cheaper way on the Actions page, `Cheaper Plan Margin` on the Goals page, the Targets page's change of kind, and what `AcceptsNewTarget` and `GetExtraCost` mean for a running action in the C++ guide. The debug view's page came with M2.5.4.2.
