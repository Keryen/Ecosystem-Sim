# Architecture

## Layers (each talks only to the one below)

1. **Ecosystem**: world subsystem. Resources, populations, life cycle, simulation tiers, stats.
2. **Knowledge**: shared spatial grid queries plus each agent's facts about the world.
3. **Decision**: goal selection scores needs; the planner core finds the cheapest action sequence.
4. **Execution**: plan executor runs actions as a few primitives (move, animate, use a resource).
5. **Agent state**: needs, age and health in plain structs, so they survive without an actor.

## Modules

| Module | Type | Holds |
|---|---|---|
| EcoPlanner | Runtime; Core, CoreUObject, GameplayTags (no Engine) | Fact registry, world state, action definitions, regressive A* search over caller-owned reusable scratch memory, a development-only search trace, and a plan cursor that steps through a plan. Unit-tested without a world |
| EcoSim | Runtime; EcoPlanner, the engine's GameplayAbilities plugin | Agent component, world subsystem, data assets, base actions, Gameplay Debugger category |
| EcoSimEditor | Editor | Asset validators, asset actions, population graphs |
| EcoSample | Sample content | Plants, rabbits, foxes and their specific actions |

## Who extends what

- **Designer**: creates a species asset, picks needs, goals and actions, tunes curves, traits and relations. No code.
- **Gameplay programmer**: derives from `FEcoAction`, a need or a goal in C++, or writes an action's execution logic in Blueprint through a thin wrapper action. Either way the new action appears in every species asset.
- **Framework (me)**: planner, executor, needs, ecosystem, genetics, simulation tiers.

## Rules

- The planner thinks in discrete facts; needs are continuous and only drive goal choice.
- The planner is propositional: actions have no variables, and an action's target (which plant, which water) is chosen outside the search: the planner chooses the kind of target, a selector chooses which one among the targets the creature knows of, by cost, and the plan holds one target per set of target kinds, chosen when it is made; an action reads its set's target, and a clearly better one of the same set may replace it while the plan runs (docs/notes/m2-context-costs.md).
- The search is regressive A* from the goal's facts back to the current state, with a node and depth budget. Equal-cost ties go to the plan with fewer actions, then to the node created first, so the same request always gives the same plan. The heuristic is scaled by the cheapest cost per effect, so any positive costs keep plans cheapest, and a goal or precondition naming an unknown fact can never be met. No plan cache: about 1 µs per plan today; revisit in M8.
- Actions are stateless: const methods, per-agent data in instance data. Blueprint actions are stateless by default too (one shared object per species asset); opt-in per-agent instancing is reconsidered in M4.
- Ecological state in subsystem-owned structs; actors are views.
- Movement only through IEcoLocomotion: a component on the actor, given move orders (destination, acceptance radius) and polled for their status. Design note: docs/notes/m2-locomotion.md.
- An action tells other layers (animation, sound) what the creature does by triggering Gameplay Effects or abilities on it, picked as data; those layers never read EcoSim's own state or tags. Design note: docs/notes/m2-action-effects.md.
- Agents updated by the subsystem on a budget, not per-actor Tick; engine components that show a creature (path following, CharacterMovement) still tick per actor.
- Every decision explainable in the debugger.
- Debug tools use only Unreal's systems (Gameplay Debugger, Visual Logger, Slate); no third-party plugins.
- Population control is a safety net only.

## Facts and actions: two shapes

Facts are GameplayTags in the species asset and bit positions in the planner, so actions exist in two shapes:

- `FEcoAction` (EcoSim, in the species asset): what designers edit. Preconditions and effects, each split into facts true and facts false, are `FGameplayTagContainer`s, plus tunables and execution logic.
- `FEcoPlanAction` (EcoPlanner): what the search sees. `PreconditionsTrue`, `PreconditionsFalse`, `EffectsTrue` and `EffectsFalse` are lists of `FEcoFactId`, plus a cost and `bHasWorldCheck`: the search then asks the request's `IEcoWorldCheck` (implemented in EcoSim) before using the action, for questions facts cannot answer, such as "is there a path to that water?".

When a species loads, EcoSim registers every tag its actions and goals mention in that species' `FEcoFactRegistry` (tag to compact index, at most 64 facts) and converts each `FEcoAction` into an `FEcoPlanAction`. Mutually exclusive facts (one posture at a time) are declared once as an exclusive group in the registry, and the conversion adds the other members of a group to `EffectsFalse`. Being at a target has no tag: the conversion makes one untagged fact per set of Target Kinds that an action is done at (docs/notes/m2-at-target.md). An agent's facts are an `FEcoWorldState`: one `uint64`, one bit per registry id. A planning call takes an `FEcoPlanRequest` (current state, goal facts, the species' action definitions, a budget) and returns an `FEcoPlanResult` (status, action indices in execution order, total cost, nodes expanded). M4's validation checks the conversion: tags that never resolve, goals no action can satisfy.

## Needs

A need (thirst, hunger) is a deficit from 0 (satisfied) to 1 (desperate), so a higher value means more priority. Its definition, `FEcoNeedDefinition`, lives in the species asset: a `Need.*` tag, seconds from satisfied to desperate, a starting value, and one urgency curve (`FRuntimeFloatCurve`) that turns the value into an urgency from 0 to 1. Each creature's `FEcoNeedState` is owned by the world subsystem, inside that creature's state; the agent component holds only a handle. A need stores its value at its last change, its rate and the time of that change, and is evaluated when read, so nothing ticks and off-screen creatures stay correct. Needs never become planner facts; they only decide which goal wins. Design note: docs/notes/m2-needs.md.

## Goals and execution

Each goal (`FEcoGoalDefinition`: a `Goal.*` tag, the facts it requires, its driving need, a tiered weight) scores its need's urgency times its weight; the current goal's score is multiplied by an inertia factor and a goal that just failed by a discouragement that fades back to 1. The highest-scoring goal that has a plan wins; a creature about to follow a new plan also plans the goals that score almost as high (`Near Tie Margin`) and follows the cheapest of those plans (docs/notes/m2-near-ties.md). The world subsystem, a tickable world subsystem, re-scores each creature on a staggered timer through plain functions (`EcoGoals`), so the logic is tested without a world. Design note: docs/notes/m2-goal-selection.md.

The executor follows the winning goal's plan with a plan cursor (EcoPlanner). Actions are stateless `FEcoAction` structs: `Start`, `Tick` (a result with a reason) and an `End` that always runs, whether the action succeeded, failed or was aborted, so it always releases what it claimed. A creature runs one action at a time, with one instance-data struct for it. Actions give move orders to the locomotion and poll a handle, and trigger Gameplay Effects or abilities that the animation reacts to; they never drive movement or animation themselves. At each re-score the goal ranking is walked best first: the running plan is kept unless a goal ranked above its goal has a plan, which then replaces it and aborts the running action, or its goal is met. A plan kept that way, while its running action accepts a new target, first changes to a clearly better target of the same kinds, then is compared by cost with the cheapest other plan for its goal, which replaces it when it costs less than what is left by more than the goal's `Cheaper Plan Margin` (docs/notes/m2-cheaper-plan.md). While a plan runs, its goal's urgency can rise but not fall (`FEcoRunningPlan::HeldUrgency`), so an action that relieves its need as it runs is not interrupted by a goal less urgent than that need was. A goal with no plan, or whose search runs out of budget, is not a failure: the next one is tried, and the goal is not searched again until the creature's facts or left-out actions change or, after a search that hit the node limit, until an action's cost does. A goal that failed recently can take over a free creature but cannot interrupt a running plan, and is not planned again within one re-score interval of its failure, unless a target failed it and another target or way is left. A plan that ends asks for a re-score at once. A plan whose running action's target no longer exists ends before the action's next call, as an abort: the goal is not held back, and the same update plans again with another target. Design note: docs/notes/m2-executor.md.

## Code sketches (the asset side; EcoPlanner's types exist in code)

```cpp
// FEcoAction exists in code: Plugins/EcoSim/Source/EcoSim/Public/EcoAction.h. In short: a stateless USTRUCT with
// planning data (Label; PreconditionsTrue and PreconditionsFalse; EffectsTrue and EffectsFalse, as tag containers;
// Cost, at least 0.01), GetExtraCost (what it adds to its Cost now, 0 by default) and const lifecycle methods: Start and Tick return an FEcoActionResult (Running, Succeeded,
// or Failed with a reason such as NoPath), and End(Context, Succeeded | Failed | Aborted) runs exactly once.
// Per-creature data lives in the struct GetInstanceDataType returns. A world-check flag joins it with the
// context-costs task. Wait (Actions/EcoAction_Wait.h) is the first concrete action.
```

```cpp
// A new behaviour (sketch): derive, expose tunables, and it shows up in every species asset
USTRUCT(meta = (DisplayName = "Drink"))
struct FEcoAction_Drink : public FEcoAction
{
    GENERATED_BODY()

    // Thirst removed per second while drinking
    UPROPERTY(EditAnywhere, Category = "EcoSim|Drink", meta = (ClampMin = "0"))
    float ThirstReliefPerSecond = 0.2f;

    virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override
    {
        FEcoNeedState* const Thirst = Context.State.FindNeed(EcoTags::Need_Thirst);
        if (!Thirst)
        {
            return FEcoActionResult::Failed(TEXT("NoThirstNeed"));
        }
        Thirst->Reduce(ThirstReliefPerSecond * DeltaSeconds, Context.Now);
        return Thirst->GetValue(Context.Now) <= 0.f ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
    }
};
```

```cpp
// A species is one data asset. No code needed to make a new one.
UCLASS()
class ECOSIM_API UEcoSpeciesDefinition : public UPrimaryDataAsset
{
    GENERATED_BODY()

public:
    // Tag identifying this species in diets, threats and population stats
    UPROPERTY(EditAnywhere, Category = "EcoSim|Identity")
    FGameplayTag SpeciesTag;

    // Needs and how they change over time
    UPROPERTY(EditAnywhere, Category = "EcoSim|Needs")
    TArray<FEcoNeedDefinition> Needs;

    // Goals and how needs score them
    UPROPERTY(EditAnywhere, Category = "EcoSim|Goals")
    TArray<FEcoGoalDefinition> Goals;

    // Actions available to this species, picked from every FEcoAction-derived struct
    UPROPERTY(EditAnywhere, Category = "EcoSim|Actions")
    TArray<TInstancedStruct<FEcoAction>> Actions;

    // Species tags this one eats
    UPROPERTY(EditAnywhere, Category = "EcoSim|Ecology")
    FGameplayTagContainer Diet;

    // Species tags this one flees from
    UPROPERTY(EditAnywhere, Category = "EcoSim|Ecology")
    FGameplayTagContainer Threats;

    // Lifespan, maturity, litter size
    UPROPERTY(EditAnywhere, Category = "EcoSim|Life")
    FEcoLifeCycle LifeCycle;
};
```
