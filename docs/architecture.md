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
| EcoPlanner | Runtime; Core, CoreUObject, GameplayTags (no Engine) | Facts, actions, A* search, plan cache. Unit-tested without a world |
| EcoSim | Runtime | Agent component, world subsystem, data assets, base actions, Gameplay Debugger category |
| EcoSimEditor | Editor | Asset validators, asset actions, population graphs |
| EcoSample | Sample content | Plants, rabbits, foxes and their specific actions |

## Who extends what

- **Designer**: creates a species asset, picks needs, goals and actions, tunes curves and relations. No code.
- **Gameplay programmer**: derives from `FEcoAction`, a need or a goal. The new struct appears in every species asset.
- **Framework (me)**: planner, executor, ecosystem, simulation tiers.

## Rules

- Planner thinks in discrete facts; needs are continuous and only drive goal choice.
- Actions are stateless: const methods, per-agent data in instance data.
- Ecological state in subsystem-owned structs; actors are views.
- Movement only through IEcoLocomotion.
- Agents updated by the subsystem on a budget, not per-actor Tick.
- Every decision explainable in the debugger.
- Population control is a safety net only.

## Code sketches (not final; the fact representation is settled in M1)

```cpp
// EcoAction.h  (sketch: the exact fact representation is settled in M1)
// Stateless definition stored in the species asset; per-agent data lives in instance data.
USTRUCT()
struct ECOSIM_API FEcoAction
{
    GENERATED_BODY()

    virtual ~FEcoAction() = default;

    // Facts that must hold before the planner can choose this action
    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer Preconditions;

    // Facts this action makes true
    UPROPERTY(EditAnywhere, Category = "Planning")
    FGameplayTagContainer Effects;

    // Base planning cost before context adjustments
    UPROPERTY(EditAnywhere, Category = "Planning", meta = (ClampMin = "0"))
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

        FEcoNeed& Thirst = Context.GetNeeds().Get(EcoTags::Need_Thirst);
        Thirst.Reduce(ThirstReliefPerSecond * DeltaSeconds);

        const bool bIsSatisfied = Thirst.IsSatisfied();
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
