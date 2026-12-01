# M2 task 1: action contract, part 2

Drafted by Claude; decisions chosen by Enrique on 2026-12-01. Sources re-read the same day: Orkin (world state and procedural preconditions, p11-13), Jacopin (negative literals, p121-122), Higley (enum fold).

## Design note (what and why)

- **Facts can become false.** `FEcoActionDef` gains `Removes` (facts the action makes false) and `RequiresFalse` (negative preconditions: facts that must be false before it runs). Without removals the planner cannot tell that GoToFood leaves the burrow, and a hungry rabbit at its burrow gets "GoToFood, Eat, Rest" and rests at the food.
- **Exclusive groups live in the registry, not in the search.** Designers declare a group once (Location: AtBurrow, AtWater, AtFood); `FEcoFactRegistry::GetExclusiveRemovals(Effects)` returns the other members of every group an effect touches, and whoever builds the actions adds them to `Removes`. The search only knows masks: F.E.A.R.'s value assignment (Orkin p11) on one mechanism. Still one `uint64`; each group value costs a fact.
- **What the search changes:**
  - A node holds the facts still needed true and the facts still needed false, including ones already right now: an earlier action could undo them. The goal test becomes "nothing needed true is false now, nothing needed false is true now". (`Unsatisfied` is replaced by `NeededTrue` and `NeededFalse`.)
  - An action applies to a node if it makes a needed-true fact true or a needed-false fact false, and it neither makes a needed-true fact false nor a needed-false fact true.
  - Child: `NeededTrue' = (NeededTrue & ~Effects) | Preconditions`, `NeededFalse' = (NeededFalse & ~Removes) | RequiresFalse`. A child needing a fact both true and false is impossible and is skipped.
  - Heuristic: the larger of `count(NeededTrue & ~Current) × CheapestCostPerEffect` and `count(NeededFalse & Current) × CheapestCostPerRemoval`. Each part alone never overestimates, so neither does the larger, and exclusive-group removals do not weaken the usual all-positive case.
  - The state key becomes (needed true, needed false, depth), hashed field by field.
- **Unknown ids:** an unknown fact is never true, so a goal or precondition needing it true can never be met (as today), and needing it false is always met.
- **Procedural check:** an interface in EcoPlanner, `IEcoProceduralCheck`, with `IsValid(ActionIndex, NeededTrue, NeededFalse) const` (masks, bit Id for fact Id). The request holds a nullable pointer; EcoSim implements it with access to the world (M2 targets). Only actions flagged `bHasProceduralCheck` call it, and only when the search is about to apply them (Orkin's "on demand"). A failed check is a new trace event, so the debugger can say "GoToWater: no path".
- **Costs:** EcoSim floors costs it computes at a small minimum (M2 context costs). `Plan` treats an action with a cost of 0 or less as unusable and raises a development-build `ensure`, so a bad cost can never break the search.
- **Goals stay positive** (`RequiredTrue` only); the node already supports facts needed false, so `RequiredFalse` can be added when a goal needs it.
- **Tests:** the burrow bug, a two-fact goal across two locations, a removal blocking an action, a negative precondition met by a removal (and unmet without one), registry group expansion, the procedural check (pass, fail, only flagged actions, trace entry), the cost guard, and the oracle extended with removals and negative preconditions in its random domains, forward search and replay.

## Settled (2026-12-01, Enrique)

1. Exclusive groups as a registry feature now.
2. The check receives the needed facts as masks (`uint64`, bit Id for fact Id), like the trace.
3. Negative preconditions now, not deferred.
