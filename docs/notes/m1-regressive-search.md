# M1 Task 4: regressive A* (`EcoPlanner::Plan`)

Drafted by Claude; Enrique agreed with the plan on 2026-11-26 and reviews the code after. Sources re-read on 2026-11-26: Orkin, Sturtevant, Jacopin, Red Blob (see docs/references.md).

## Design note (what and why)

- **A node is the set of goal facts still unsatisfied**, as a `uint64` mask: `Unsatisfied`, `Parent` (index into the node array, `INDEX_NONE` for the root), `Action` (the `FEcoActionIndex` that produced it), `G` (summed cost) and `Depth`. No copy of a world state per node; the chain of parent links is the plan (Sturtevant).
- **Root:** the goal's facts minus those already true in `Request.Current`. If that is empty, return Found with an empty plan and `NodesExpanded == 0` before searching.
- **Expanding a node:** each action whose effects overlap `Unsatisfied` gives a child `((Unsatisfied & ~Effects) | Preconditions) & ~Current`, with `G + Cost` and `Depth + 1`. Actions with no overlap, including actions with no effects (Idle), are never applied. Dropping facts already true now is safe only because actions cannot make a fact false yet; negative effects in M2 must revisit this line.
- **Heuristic:** `h` = number of set bits in `Unsatisfied`. It never overestimates while every action costs at least its number of effects; under the same condition it is consistent, so a state is never improved after it is popped. The condition goes in a comment on `h`.
- **Open list:** a binary heap (`TArray` with `HeapPush` and `HeapPop`) of `{F = G + h, NodeIndex}`, lowest `F` first; equal `F` is broken by the lower node index, so the order is defined by the inputs alone and never by a container's iteration order.
- **Best-cost lookup:** a `TMap` from (mask, depth) to the cheapest `G` seen, used only for lookups and never iterated. A child is pushed only if its key is new or cheaper (Red Blob's rule, with no separate closed list); a popped entry whose `G` is worse than the best known is stale and skipped without counting. Depth is part of the key because a mask-only key let a cheaper but deeper path mark a shallower one stale, so a plan that fit `MaxDepth` was lost (found in the audit; DepthLimitKeepsShallowerPlan). A state may now be expanded once per depth; dominance pruning (skip if another path is both cheaper-or-equal and shallower-or-equal) waits for the benchmark.
- **Goal test on pop, not on push** (Red Blob): with DrinkFromPuddle at cost 4 its node is already satisfied when pushed, but GoToWater, Drink at cost 3 must win. CheaperPlanWins catches this.
- **Budgets and the three endings:** popping an empty mask returns Found. Otherwise, if `NodesExpanded == MaxNodes`, return BudgetExhausted; else count the expansion and expand. A node at `MaxDepth` has its children cut; that sets a "depth cut" flag only if some action could have applied, so a dead end does not turn NoPlan into BudgetExhausted. When the open list empties: BudgetExhausted if a depth cut happened, NoPlan if not.
- **Result:** walking parent links from the found node up to the root yields the actions already in execution order (the node nearest the current state holds the first action), so no reverse step is needed. `TotalCost` is the found node's `G`.
- **Allocations:** the node array, heap and map are local to the call and reserved up front from `MaxNodes`. Caller-owned reusable buffers come in the second M1 plan without changing `Plan(Request)`. (Done on 2026-11-26: `FEcoPlanScratch` holds them, and `Plan(Request)` wraps `Plan(Request, Scratch)`.)

## Settled (2026-11-26; Claude's proposals, accepted by Enrique pending his code review)

1. Masks: `FEcoWorldState` gains a `uint64 GetBits() const` accessor. Masks are a search detail, and the world state stays a small value type. Masks for fact lists are built by setting the facts on a temporary `FEcoWorldState`, so the invalid-id rule lives in one place.
2. Per-action masks: each action's precondition and effect masks are built once at the start of `Plan`, so expansion is pure bit operations.
3. Invalid fact ids are skipped when building masks, as `FEcoWorldState` does; a goal made only of invalid ids reads as already satisfied. Accepted for M1: the M4 validator reports unknown facts.
4. Equal `F` is broken by the lower node index now. The second plan's tie-breaking task builds on it (and adds the same-request-twice test).
5. Costs must be greater than zero. The planner does not check them in its loop; the action's cost UPROPERTY will be clamped with ClampMin metadata when actions become USTRUCTs (M4), and validation can warn when a cost is below the number of effects.
