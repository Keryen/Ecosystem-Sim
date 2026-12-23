# M2.5.3 Switching (context costs, piece c)

Settled by Enrique on 2026-12-23 (his own design on point 2, Claude's leans on the rest). Builds on docs/notes/m2-context-costs.md (points 3, 6 and 9b) and the 2026-12-21 changes in decisions.md. Sources re-read by Claude on 2026-12-23: Conway's Tomb Raider deck (pages 15-16: a score multiplier per goal on targets that are not the preferred one; 21: a parent must not change requirements so that completion is no longer possible; 22-24: cancel the plan or switch targets when a better one appears) and Graham, An Introduction to Utility Theory (Game AI Pro, ch. 9: decision factors multiplied into one score).

## Design note (what and why)

- While a plan runs, a creature changes to a clearly better target of the same kinds, without a new plan: a nearer plant that appears on the way is eaten instead of the one it set off for.
- What makes a target good is each action's to say, as what it costs is: a walk ranks by distance, an action that uses the target ranks by what it gives. EcoSim compares the answers and knows nothing about distance or food.
- A target whose action just failed is tried last for a while, so a creature blocked on its way tries another.

## Settled

1. **Which actions accept a new target.** A function on `FEcoAction`, false by default and true for Move To Target. A set of kinds switches only if the first action of the plan that uses it accepts, so a creature never uses a target it is not standing at. Other: treating every action with an arrival fact as accepting, a second meaning hidden in the fact.
2. **What makes a target better** (Enrique): a function each action can override gives the target's priority, instead of a distance rule that does not suit every action. Other: comparing distances; comparing the actions' whole costs, where the base Cost hides most differences.
   Claude's proposal for what this leaves open, for Enrique to confirm: one target serves every action of a set, so their priorities are multiplied; 1 is neutral and the default. Move To Target gives 1 divided by the distance, an eat would give what the food is worth, and the product is worth per distance (context-costs point 3). The same product chooses the target at each selection, not only when switching; targets of equal priority go to the nearest. Others: the first action in the list decides, so another's answer is silently ignored; one target per action, so a walk and an eat could pick different plants. Known limit: two walks that name the same kinds count distance twice, which matters only next to an action that ranks by something else, and for the inertia of point 3.
3. **Target Inertia**, per goal, default 1.5, at least 1: a new target must have more than this many times the current one's priority. Other: the name Target Switch Penalty.
4. **A set whose first action has not started** follows each selection with no inertia, as the creature has not set off for it; that also replaces a target that disappears before its turn. Other: the same inertia.
5. **Failed targets.** The creature remembers the targets whose action failed, for the goal's Discouragement Seconds, and tries them last; with nothing else in reach they are still chosen. Others: only the last one, where two blocked plants alternate and a third is never reached; later.

## Pieces

- M2.5.3.1 Switching: M2.5.3.1.1 Target priority (the function, and selection by it); M2.5.3.1.2 the switch (points 1, 3 and 4).
- M2.5.3.2 Failed targets (point 5).
- M2.5.3.3 Debug view: the last switch, with both priorities; how a chosen target was ranked.
- M2.5.3.4 Guides.

Review of M2.5.3.1.1 (piece-reviewer, high, 2026-12-23): one bug, fixed: an action with a Cost of 0 or less, which no plan can use, still ranked its set's targets. Three test gaps closed: the neutral default, a priority of 0 (comes last, still chosen), what the retried selection passes. Open for Enrique:
- Question 1, whose priorities rank a set: every action's of the set, also those of other goals (as built), or the plan's.
- Question 2, a better but farther target makes its own walk cost more, so a set can lose to another set.
- Question 3, the walk's priority keeps growing down to 1 cm, inside the distance where the creature already counts as there.
