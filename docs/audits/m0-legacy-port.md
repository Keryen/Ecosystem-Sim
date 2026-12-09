# M0 audit: legacy GOAP port vs course final solution

Legacy port: `C:\Unreal Engine\Projects\GOAP` (UE 5.7, about 530 lines). It reaches the middle of course lecture 18: world states, actions as data assets, recursive planner, goals sorted by priority. Execution is unfinished (`CurrentAction` never set, `CompleteAction` is a stub).

Decision: keep it as a read-only reference. The plugin starts fresh.

## Bugs in the port (become M1 regression tests)

1. **Dangling node pointers.** `FGOAPNodePool` is a `TArray` with `TInlineAllocator<4>`; nodes store `&NodeList.Last()` as parent. Growth reallocates and invalidates every stored pointer. The pool is also `static`, never reset, and shared by all agents. Fix in M1: parent indices into a per-plan pool.
2. **Child nodes lose the parent state.** `BuildGraph` starts `CurrentState` empty instead of copying the parent's state, so multi-step plans can't use world facts or facts from earlier steps.
3. **Agent beliefs ignored.** `Plan` receives `States` but never uses it; the root node only gets world states.
4. **Zero-count states survive.** `ModifyState` removes at `< 0` (course: `<= 0`). With key-only matching, `FreeCubicle = 0` still counts as available.
5. **Runtime state on a shared asset.** `bIsRunning` and `AgentBeliefs` live on a `UDataAsset`, so every agent shares them. This is why actions must be stateless in the new design.

Smaller: `TQueue` (a lock-free queue for passing data between threads) where `TArray` plus index is enough; `GetWorldStates()` returns a copy; game-instance subsystems where world state belongs to the UWorld; unneeded input modules in Build.cs.

## Flaws inherited from the course (replaced in M1, not fixed)

- Key-only matching: values ignored, no negative conditions.
- Effects only added if the key is missing, so they can't change values.
- Exhaustive recursive enumeration of all plans, each action once per path, no budget: exponential.
- One global string-keyed world state.

## Course lectures 19–33 mapped to the plan

| Course mechanism | Plan |
|---|---|
| PrePerform/PostPerform, timer after arrival, replan if PrePerform fails | M2 executor lifecycle |
| Target by tag plus "Destination" child | M2 locomotion, M5 queries |
| SubGoal.remove | M2 one-shot vs recurring goals |
| Beliefs merged into planning state | M1 world state, M5 knowledge |
| ResourceQueue plus a counter state kept in sync by hand | M6 reservations (one owner for both) |
| GStateMonitor (belief decays, spawns a puddle) | M2 needs with curves |
| Agents adding beliefs on timers | Replaced by utility scoring |
| GAgentVisual / GAgentEditor | Precedent for M3 debug tools |
| GInventory | Probably not needed in v1 |

## Keep

File layout and naming, log category, GameplayTag targets, ClampMin/Units metadata, authoring actions as data (once definition and runtime state are split), goal hash/equality.
