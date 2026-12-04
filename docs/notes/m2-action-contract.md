# M2: action contract, part 2

Drafted by Claude; decisions chosen by Enrique on 2026-12-01. Sources re-read the same day: Orkin (world state and procedural preconditions, p11-13), Jacopin (negative literals, p121-122), Higley (enum fold).

## Design note (what and why)

- **Facts can become false.** `FEcoPlanAction` keeps GOAP's precondition and effect wording, split by value: `PreconditionsTrue` / `PreconditionsFalse` (facts that must be true or false before it runs) and `EffectsTrue` / `EffectsFalse` (facts it makes true or false). Without false effects the planner cannot tell that GoToFood leaves the burrow, and a hungry rabbit at its burrow gets "GoToFood, Eat, Rest" and rests at the food.
- **Exclusive groups live in the registry, not in the search.** Designers declare a group once (Location: AtBurrow, AtWater, AtFood); `FEcoFactRegistry::GetExclusiveEffectsFalse(EffectsTrue)` returns the other members of every group an effect touches, and whoever builds the actions adds them to `EffectsFalse`. The search only knows masks: F.E.A.R.'s value assignment (Orkin p11) on one mechanism. Still one `uint64`; each group value costs a fact.
- **What the search changes:**
  - A node holds the facts still needed true and the facts still needed false, including ones already right now: an earlier action could undo them. The goal test becomes "nothing needed true is false now, nothing needed false is true now". (`Unsatisfied` is replaced by `NeededTrue` and `NeededFalse`.)
  - An action applies to a node if it makes a needed-true fact true or a needed-false fact false, and it neither makes a needed-true fact false nor a needed-false fact true.
  - Child: `NeededTrue' = (NeededTrue & ~EffectsTrue) | PreconditionsTrue`, `NeededFalse' = (NeededFalse & ~EffectsFalse) | PreconditionsFalse`. A child needing a fact both true and false is impossible and is skipped.
  - Heuristic: the larger of `count(NeededTrue & ~Current) × CheapestCostPerFactMadeTrue` and `count(NeededFalse & Current) × CheapestCostPerFactMadeFalse`. Each part alone never overestimates, so neither does the larger, and facts made false by exclusive groups do not weaken the usual all-positive case.
  - The state key becomes (needed true, needed false, depth), hashed field by field.
- **Unknown ids:** an unknown fact is never true, so a goal or precondition needing it true can never be met (as today), and needing it false is always met.
- **World check:** an interface in EcoPlanner, `IEcoWorldCheck`, for questions facts cannot answer in the running level, with `IsValid(ActionIndex, NeededTrue, NeededFalse) const` (masks, bit Id for fact Id). The request holds a nullable pointer; EcoSim implements it with access to the world (M2 targets). Only actions flagged `bHasWorldCheck` call it, and only when the search is about to apply them (Orkin's "on demand"). A failed check is a new trace event, so the debugger can say "GoToWater: no path".
- **Costs:** EcoSim floors costs it computes at a small minimum (M2 context costs). `Plan` treats an action with a cost of 0 or less as unusable and raises a development-build `ensure`, so a bad cost can never break the search.
- **Goals stay positive** (`RequiredTrue` only); the node already supports facts needed false, so `RequiredFalse` can be added when a goal needs it.
- **Tests:** the burrow bug, a two-fact goal across two locations, a false effect blocking an action, a false precondition met by a false effect (and unmet without one), registry group expansion, the world check (pass, fail, only flagged actions, trace entry), the cost guard, and the oracle extended with false effects and false preconditions in its random domains, forward search and replay.

## Settled (2026-12-01, Enrique)

1. Exclusive groups as a registry feature now.
2. The check receives the needed facts as masks (`uint64`, bit Id for fact Id), like the trace.
3. Negative preconditions now, not deferred.

## Settled (2026-12-02, Enrique)

4. Names: GOAP's Preconditions and Effects, split into True and False lists rather than one list of (fact, value) pairs. Separate lists match Unreal's tag containers (GAS `ActivationRequiredTags` / `ActivationBlockedTags`), cannot hold a fact both ways in one list, and cost the search nothing: it builds the same masks either way.
5. `IEcoWorldCheck`, not "procedural" (ambiguous) or "context". It only answers valid or not.
6. Context costs (a 10 m path versus a 100 m one) wait for the context-costs task. Lean: computed by the caller before the search from the current position, since a regressive search does not know where an action starts, and the heuristic needs costs fixed for the whole search. The context-costs task also decides whether the on-demand check is still needed.
7. No cache of check results in `Plan`: repeats are rare, and only the implementation knows what a result depends on, so it caches if needed.
