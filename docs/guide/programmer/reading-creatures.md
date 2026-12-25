# Reading a creature from code

Your own code may need to know how a creature is doing: a bar over its head that shows its hunger, a sound while it drinks, a count of the thirsty ones. This page shows how to get from an actor to the creature it shows, in C++. There are no Blueprint nodes for this yet.

To find out why a creature did something, you need no code: use the [debug view](../debugging/debug-view.md).

## From the actor to the creature

A creature's data lives in the EcoSim world subsystem, not on its actor. The actor's Eco Agent component holds a **handle** to it, and the subsystem finds the creature with that handle.

Your module needs `EcoSim`, `EcoPlanner` and `GameplayTags` in its `Build.cs` dependencies. Without `EcoPlanner`, reading the running action or a fact compiles but does not link.

```cpp
// Includes EcoAgentComponent.h, EcoAgentState.h, EcoSimSubsystem.h, Engine/World.h and GameFramework/Actor.h.

/** The creature that Actor shows, or nullptr if there is none now. Use it straight away and do not keep it. */
const FEcoAgentState* FindCreature(const AActor& Actor)
{
	const UEcoAgentComponent* const Agent = Actor.FindComponentByClass<UEcoAgentComponent>();
	const UEcoSimSubsystem* const Simulation = UWorld::GetSubsystem<UEcoSimSubsystem>(Actor.GetWorld());
	return Agent && Simulation ? Simulation->FindAgent(Agent->GetAgentHandle()) : nullptr;
}

/** How high Need is now, from 0 (satisfied) to 1 (desperate); unset if the creature does not have it. */
TOptional<float> GetNeedValue(const AActor& Actor, const FGameplayTag& Need)
{
	const FEcoAgentState* const Creature = FindCreature(Actor);
	const FEcoNeedState* const NeedState = Creature ? Creature->FindNeed(Need) : nullptr;
	if (!NeedState)
	{
		return {};
	}

	// Found, so the world has the subsystem.
	return NeedState->GetValue(Actor.GetWorld()->GetSubsystem<UEcoSimSubsystem>()->GetTimeSeconds());
}
```

- **Finding nothing is normal.** The handle is empty before the actor begins play and after it ends, and a creature added while the subsystem updates exists only once that update ends. Check the pointer every time.
- **Keep the handle, not the pointer.** The pointer can die when a creature is added or removed. If you read a creature every frame, keep its component or its handle and call `FindAgent` again.
- **A need's value depends on the time you ask for.** A need stores its last change and how fast it changes, and `GetValue` works out the rest. Always give it the subsystem's `GetTimeSeconds()`, which pauses with the game.

## Is it drinking?

The running action is an index into the creature's own list of actions. Look at the action's type and settings, not at its **Label**: a designer can rename that at any time.

```cpp
// Also includes Actions/EcoAction_RelieveNeed.h.

/** True while the creature that Actor shows runs a Relieve Need that lowers Need. */
bool IsRelieving(const AActor& Actor, const FGameplayTag& Need)
{
	const FEcoAgentState* const Creature = FindCreature(Actor);
	const int32 Action = Creature ? Creature->RunningPlan.Cursor.GetCurrentAction() : INDEX_NONE;
	if (Action == INDEX_NONE)
	{
		return false;
	}

	const FEcoAction_RelieveNeed* const Relief = Creature->Definitions.Actions[Action].GetPtr<FEcoAction_RelieveNeed>();
	return Relief && Relief->Need == Need;
}
```

An action type of your own can apply a Gameplay Effect while it runs instead, and the sound can follow its tag: see [Triggering effects and abilities](cpp-actions.md#triggering-effects-and-abilities).

## Every creature in the level

The subsystem has no list of its creatures. Go through the level's actors with `TActorIterator` and call `GetNeedValue` on each: it is unset for an actor that shows no creature. To count the thirsty ones, compare the value with the one you call thirsty, or with the need's own `SatisfiedThreshold` (in `Definitions.Needs`), where its **Satisfied Fact** turns false. This misses creatures that your code added without an actor.

## What you can read

With `Creature` from `FindCreature`:

| What | Where | Notes |
|---|---|---|
| A need's value | `Creature->FindNeed(Tag)->GetValue(Time)` | `FindNeed` returns nullptr if the creature does not have that need. |
| How urgent the need is | `Creature->Definitions.Needs[Index].GetUrgency(Value)` | The needs in `Creature->Needs` and `Creature->Definitions.Needs` are in the same order. |
| The goal it is pursuing | `Creature->RunningPlan.Goal` | An index into `Creature->Definitions.Goals`, whose `Tag` names the goal. `INDEX_NONE` while it has no plan. |
| The action it is doing | `Creature->RunningPlan.Cursor.GetCurrentAction()` | An index into `Creature->Definitions.Actions`, and into `Creature->Planning.Actions`, whose `DebugName` is the name the debug view shows. `INDEX_NONE` while it does nothing. |
| Whether a fact is true | `Creature->Planning.Facts.Get(Creature->Planning.Registry.Find(Tag))` | False for a fact that none of its actions and goals mentions. |
| Where it stands | `Creature->Location` | A `TOptional<FVector>`, taken from its actor at the creature's last update. |
| Its last failure | `Creature->GoalMemory.LastPlanFailure` | `Reason` is None if no plan has failed. It stays until the next failure, so compare its `Time` with now. |

## Read, don't write

Treat what you find as read-only, as the `const` in `FindCreature` does. The simulation expects needs and facts to change through actions: a thirst you lower from outside does not make the need's **Satisfied Fact** true, because only an action's effects do. To make a creature do or feel something, give it an action (see [C++ actions](cpp-actions.md)).
