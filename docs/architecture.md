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
| EcoSim | Runtime | Agent component, world subsystem, data assets, base actions, Gameplay Debugger category |
| EcoSimEditor | Editor | Asset validators, asset actions, population graphs |
| EcoSample | Sample content | Plants, rabbits, foxes and their specific actions |

## Who extends what

- **Designer**: creates a species asset, picks needs, goals and actions, tunes curves, traits and relations. No code.
- **Gameplay programmer**: derives from `FEcoAction`, a need or a goal in C++, or writes an action's execution logic in Blueprint through a thin wrapper action. Either way the new action appears in every species asset.
- **Framework (me)**: planner, executor, needs, ecosystem, genetics, simulation tiers.

## Rules

- The planner thinks in discrete facts; needs are continuous and only drive goal choice.
- The planner is propositional: actions have no variables, and an action's target (which plant, which water) is chosen outside the search by cost, one plan candidate per nearby resource, then bound by the executor when the action starts.
- The search is regressive A* from the goal's facts back to the current state, with a node and depth budget. Equal-cost ties go to the plan with fewer actions, then to the node created first, so the same request always gives the same plan. The heuristic is scaled by the cheapest cost per effect, so any positive costs keep plans cheapest, and a goal or precondition naming an unknown fact can never be met. No plan cache: about 1 µs per plan today; revisit in M8.
- Actions are stateless: const methods, per-agent data in instance data. Blueprint actions are stateless by default too (one shared object per species asset); opt-in per-agent instancing is reconsidered in M4.
- Ecological state in subsystem-owned structs; actors are views.
- Movement only through IEcoLocomotion.
- Agents updated by the subsystem on a budget, not per-actor Tick.
- Every decision explainable in the debugger.
- Debug tools use only Unreal's systems (Gameplay Debugger, Visual Logger, Slate); no third-party plugins.
- Population control is a safety net only.

## Facts and actions: two shapes

Facts are GameplayTags in the species asset and bit positions in the planner, so actions exist in two shapes:

- `FEcoAction` (EcoSim, in the species asset): what designers edit. Preconditions and effects, each split into facts true and facts false, are `FGameplayTagContainer`s, plus tunables and execution logic.
- `FEcoActionDef` (EcoPlanner): what the search sees. `PreconditionsTrue`, `PreconditionsFalse`, `EffectsTrue` and `EffectsFalse` are lists of `FEcoFactId`, plus a cost and `bHasWorldCheck`: the search then asks the request's `IEcoWorldCheck` (implemented in EcoSim) before using the action, for questions facts cannot answer, such as "is there a path to that water?".

When a species loads, EcoSim registers every tag its actions and goals mention in that species' `FEcoFactRegistry` (tag to compact index, at most 64 facts) and converts each `FEcoAction` into an `FEcoActionDef`. Mutually exclusive facts (one location at a time) are declared once as an exclusive group in the registry, and the conversion adds the other members of a group to `EffectsFalse`. An agent's facts are an `FEcoWorldState`: one `uint64`, one bit per registry id. A planning call takes an `FEcoPlanRequest` (current state, goal facts, the species' action definitions, a budget) and returns an `FEcoPlanResult` (status, action indices in execution order, total cost, nodes expanded). M4's validation checks the conversion: tags that never resolve, goals no action can satisfy.

## Needs

A need (thirst, hunger) is a deficit from 0 (satisfied) to 1 (desperate), so a higher value means more priority. Its definition, `FEcoNeedDefinition`, lives in the species asset: a `Need.*` tag, seconds from satisfied to desperate, a starting value, and one urgency curve (`FRuntimeFloatCurve`) that turns the value into an urgency from 0 to 1. Each creature's `FEcoNeedState` is owned by the world subsystem, inside that creature's state; the agent component holds only a handle. A need stores its value at its last change, its rate and the time of that change, and is evaluated when read, so nothing ticks and off-screen creatures stay correct. Needs never become planner facts; they only decide which goal wins. Design note: docs/notes/m2-needs.md.

## Goals and execution

Each goal (`FEcoGoalDefinition`: a `Goal.*` tag, the facts it requires, its driving need, a tiered weight) scores its need's urgency times its weight; the current goal's score is multiplied by an inertia factor and a goal that just failed by a discouragement that fades back to 1. The highest score wins. The world subsystem, a tickable world subsystem, re-scores each creature on a staggered timer through plain functions (`EcoGoals`), so the logic is tested without a world. Design note: docs/notes/m2-goal-selection.md.

The executor follows the winning goal's plan with a plan cursor (EcoPlanner). Actions are stateless `FEcoAction` structs: `Start`, `Tick` (a result with a reason) and an `End` that always runs, whether the action succeeded, failed or was aborted, so it always releases what it claimed. A creature runs one action at a time, with one instance-data struct for it. Actions issue orders to movement and animation adapters and poll a handle; they never drive movement or animation themselves. A creature plans again when its goal changes or its plan ends; NoPlan falls through the goal ranking. Design note: docs/notes/m2-executor.md.

## Code sketches (the asset side; EcoPlanner's types exist in code)

```cpp
// EcoAction.h  (sketch: the asset-side definition; EcoSim builds an EcoPlanner FEcoActionDef from it, turning tags into fact ids)
// Stateless definition stored in the species asset; per-agent data lives in instance data.
USTRUCT()
struct ECOSIM_API FEcoAction
{
    GENERATED_BODY()

    virtual ~FEcoAction() = default;

    // Facts that must be true, or false, before the planner can choose this action
    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer PreconditionsTrue;

    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer PreconditionsFalse;

    // Facts this action makes true, or false
    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer EffectsTrue;

    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer EffectsFalse;

    // Base planning cost before context adjustments
    UPROPERTY(EditAnywhere, Category = "Planning", meta = (ClampMin = "0.01"))
    float BaseCost = 1.f;

    // Type of the per-agent runtime data, or nullptr if the action needs none
    virtual const UScriptStruct* GetInstanceDataType() const { return nullptr; }

    virtual bool IsApplicable(const FEcoAgentContext& Context) const { return true; }
    virtual float GetCost(const FEcoAgentContext& Context) const { return BaseCost; }

    // Execution lifecycle; const methods make statelessness a compile-time rule
    virtual EEcoActionStatus Start(FEcoActionContext& Context) const { return EEcoActionStatus::Running; }
    virtual EEcoActionStatus Tick(FEcoActionContext& Context, const float DeltaSeconds) const { return EEcoActionStatus::Succeeded; }
    virtual void End(FEcoActionContext& Context, const EEcoActionStatus Result) const {}
};
```

```cpp
// A new behaviour: derive, expose tunables, and it shows up in every species asset
USTRUCT()
struct FEcoDrinkInstanceData
{
    GENERATED_BODY()

    float SecondsDrinking = 0.f;
};

USTRUCT(meta = (DisplayName = "Drink"))
struct FEcoAction_Drink : public FEcoAction
{
    GENERATED_BODY()

    // Thirst removed per second while drinking
    UPROPERTY(EditAnywhere, Category = "Drink", meta = (ClampMin = "0"))
    float ThirstReliefPerSecond = 0.2f;

    virtual const UScriptStruct* GetInstanceDataType() const override { return FEcoDrinkInstanceData::StaticStruct(); }

    virtual bool IsApplicable(const FEcoAgentContext& Context) const override
    {
        return Context.GetKnowledge().HasNearby(EcoTags::Resource_Water);
    }

    virtual EEcoActionStatus Tick(FEcoActionContext& Context, const float DeltaSeconds) const override
    {
        FEcoDrinkInstanceData& InstanceData = Context.GetInstanceData<FEcoDrinkInstanceData>();
        InstanceData.SecondsDrinking += DeltaSeconds;

        // Where Now comes from (world time or a simulation clock) is decided with the subsystem's clock.
        const double Now = Context.GetTimeSeconds();
        FEcoNeedState* const Thirst = Context.GetAgentState().FindNeed(EcoTags::Need_Thirst);
        Thirst->Reduce(ThirstReliefPerSecond * DeltaSeconds, Now);

        const bool bIsSatisfied = Thirst->GetValue(Now) <= 0.f;
        return bIsSatisfied ? EEcoActionStatus::Succeeded : EEcoActionStatus::Running;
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
    UPROPERTY(EditAnywhere, Category = "Identity")
    FGameplayTag SpeciesTag;

    // Needs and how they change over time
    UPROPERTY(EditAnywhere, Category = "Needs")
    TArray<FEcoNeedDefinition> Needs;

    // Goals and how needs score them
    UPROPERTY(EditAnywhere, Category = "Goals")
    TArray<FEcoGoalDefinition> Goals;

    // Actions available to this species, picked from every FEcoAction-derived struct
    UPROPERTY(EditAnywhere, Category = "Actions")
    TArray<TInstancedStruct<FEcoAction>> Actions;

    // Species tags this one eats
    UPROPERTY(EditAnywhere, Category = "Ecology")
    FGameplayTagContainer Diet;

    // Species tags this one flees from
    UPROPERTY(EditAnywhere, Category = "Ecology")
    FGameplayTagContainer Threats;

    // Lifespan, maturity, litter size
    UPROPERTY(EditAnywhere, Category = "Life")
    FEcoLifeCycle LifeCycle;
};
```
