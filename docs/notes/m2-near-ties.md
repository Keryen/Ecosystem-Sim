# M2.17 Near ties between goals

Settled on 2026-12-25: Enrique chose the idea (a hungry and equally thirsty rabbit should take what is nearer), asked for a setting to balance it, and took Option 1 on the three questions. Changes "Distance chooses between plans for one goal, never between goals" (m2-costs.md). Sources re-read by Claude on 2026-12-25: Graham, An Introduction to Utility Theory (consider the options within, say, 10% of the highest score); Dill, Dual-Utility Reasoning, 3.2 (drop the options below a percentage of the best; the percentage is configurable). Both then pick at random. Here the cheapest plan wins, so the choice stays explainable (m2-goal-selection.md). Changed the same day, after the review of M2.17.1: an agent that leaves its plan for a better goal compares too (Question 1).

## Design note (what and why)

- Today the highest score wins, however close the next one is, and equal scores go to the goal listed first. A rabbit about as hungry as it is thirsty walks past a plant to a far pond.
- After this change, goals that score nearly as high as the best one count as tied: each is planned, and the cheapest plan wins.
- When one goal is clearly ahead nothing changes, and no other goal's targets are looked for, so M2.15's saving stays.

## What happens in each situation

| Situation | What happens |
|---|---|
| One goal is clearly ahead | As today |
| The agent is free, and several goals are within the margin | Each looks for its targets and is planned; the cheapest plan is followed, and equal costs go to the higher score |
| A tied goal has no plan, or waits to retry | It drops out, as today |
| A plan is running, a better goal has one, and a goal tied with it failed recently | That goal stays out, as it may not interrupt a plan (m2-executor.md, point 30), even one that is ending anyway |
| The best goal has no plan | The margin is measured from the best goal that has one |
| A plan is running, and no goal ranked above its own has a plan | It goes on, as today; a goal that only ties with its own is not compared |
| A plan is running, and a better goal has one | The goals tied with the better one are planned too, but only those ranked above the current goal; the cheapest plan replaces the running one |
| Two fallback goals are within the margin | The cheaper one always wins, so give them weights further apart than the margin |

## Rules

1. A goal is tied when its score is at least the best score times (1 - margin). Scores are the final ones, with weight, inertia and discouragement.
2. The chosen goal must keep its plan at the next re-score, when its score is multiplied by Current Goal Inertia. That holds while the margin is below 1 - 1 / inertia: 0.2 with the default 1.25. The log warns from there up.
3. A tie alone never ends a running plan. It is left only when a goal ranked above its own, inertia included, has a plan; the tie then decides which of the goals ranked above it is followed.

## Settings and debug view

`Near Tie Margin`, in Goal Selection beside Current Goal Inertia: from 0 to 1, a share of the best score; 0 turns it off. The Goals section says which goals were tied and what each plan cost. That lasts until the next re-score, 0.5 s, so the plan also keeps the goals it beat, with those costs, and the view shows them under its heading until the plan ends or is changed for another for the same goal (Enrique, 2026-12-25, M2.17.2). A lasting "Last near tie" line was the other way; it would mostly show an old one.

## Questions

**Question 1. While a plan is running.** First settled as Option 1; Option 2 since the review of M2.17.1 (Enrique, 2026-12-25). A wander never ends by itself, so an agent with one as its fallback is almost never free: a wandering rabbit still walked past a plant 4 m away to a pond 12 m away. Measured after the change: that is solved only when both goals become possible at the same re-score. When the needs grow by themselves, the first to reach its threshold ends the wander alone and then has its inertia, so the rabbit still passes the plant, and no two goals tied in the scenarios' 40 minutes. Enough for now (Enrique, the same day): Option 4 was tried in a throwaway copy and waits for M5.
- Option 1: only a free agent compares.
- Option 2 (taken): an agent that leaves its plan for a better goal compares too, among the goals ranked above its current one. A rival must still beat the current goal clearly, and the goal chosen then gets the inertia, so there is no turning back and forth.
- Option 3: only the plan of a goal with no need counts as free. Narrower, but fallback goals become a special case.
- Option 4: compare all the way, so a rabbit walking to a far pond turns to a plant it passes. More opportunistic, but it needs a second margin against flicker, as cheaper plans do. Tried on 2026-12-25: at each re-score on the way, the goals tied with the current one, inertia left out, are planned too, and one is followed when its plan is cheaper than the rest of the current one by more than Cheaper Plan Margin, which grows with each change. It works: of 24 setups with hunger coming at different moments, the rabbit took the plant first in 18 instead of 10. At the default margin (0.5, 5 m of walking) it never turned back in 280 trips, not even with targets twice as fast as it; at 0.1 it did, with targets about as fast as it or faster. But it rarely matters: 0 to 3 changes in 120 minutes of ordinary play. It would also be an exception to rule 3.

**Question 2. What is compared.**
- Option 1 (Claude's lean): the whole plan's cost, which the debug view already shows. The Costs of eating and drinking then matter against each other, and the guide must say so.
- Option 2: only what the plan adds for distance. Closer to "the nearest", but a second kind of cost to explain.

**Question 3. The default.**
- Option 1 (Claude's lean): 0.1, Graham's example. It works without being set up.
- Option 2: 0, off until a designer turns it on.

## Pieces

- M2.17.1 The choice and its setting, with the scenarios run before and after.
- M2.17.2 The debug view.
- M2.17.3 Guides: Goals, and the debug view.

## Left out

- Comparing the tied goals on the way: M5, with more plants and agents (Question 1, Option 4).
- Random choice among tied goals: M6 (decisions.md, 2026-12-03). It would choose from this same group.
- Distance in every goal's score: every goal would need its targets before scoring.
