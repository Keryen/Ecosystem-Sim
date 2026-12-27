# Reading an agent from code

Your own code may need to know how an agent is doing: a bar over its head that shows its hunger, a sound while it drinks, a count of the thirsty ones. This page shows how to get from an actor to the agent it shows, in C++. There are no Blueprint nodes for this yet.

To find out why an agent did something, you need no code: use the [debug view](../debugging/debug-view.md).

## From the actor to the agent

An agent's data lives in the EcoSim world subsystem, not on its actor. The actor's Eco Agent component holds a **handle** to it, and the subsystem finds the agent with that handle.

Your module needs `EcoSim`, `EcoPlanner` and `GameplayTags` in its `Build.cs` dependencies. Without `EcoPlanner`, reading the running action or a fact compiles but does not link.

```cpp
// Includes EcoAgentComponent.h, EcoAgentState.h, EcoSimSubsystem.h, Engine/World.h and GameFramework/Actor.h.

/** The agent that Actor shows, or nullptr if there is none now. Use it straight away and do not keep it. */
const FEcoAgentState* FindAgentOf(const AActor& Actor)
{
	const UEcoAgentComponent* const Component = Actor.FindComponentByClass<UEcoAgentComponent>();
	const UEcoSimSubsystem* const Simulation = UWorld::GetSubsystem<UEcoSimSubsystem>(Actor.GetWorld());
	return Component && Simulation ? Simulation->FindAgent(Component->GetAgentHandle()) : nullptr;
}

/** How high Need is now, from 0 (satisfied) to 1 (desperate); unset if the agent does not have it. */
TOptional<float> GetNeedValue(const AActor& Actor, const FGameplayTag& Need)
{
	const FEcoAgentState* const Agent = FindAgentOf(Actor);
	const FEcoNeedState* const NeedState = Agent ? Agent->FindNeed(Need) : nullptr;
	if (!NeedState)
	{
		return {};
	}

	// Found, so the world has the subsystem.
	return NeedState->GetValue(Actor.GetWorld()->GetSubsystem<UEcoSimSubsystem>()->GetTimeSeconds());
}
```

- **Finding nothing is normal.** The handle is empty before the actor begins play and after it ends, and an agent added while the subsystem updates exists only once that update ends. Check the pointer every time.
- **Keep the handle, not the pointer.** The pointer can die when an agent is added or removed. If you read an agent every frame, keep its component or its handle and call `FindAgent` again.
- **A need's value depends on the time you ask for.** A need stores its last change and how fast it changes, and `GetValue` works out the rest. Always give it the subsystem's `GetTimeSeconds()`, which pauses with the game.

## Is it drinking?

The running action is an index into the agent's own list of actions. Look at the action's type and settings, not at its **Label**: a designer can rename that at any time.

```cpp
// Also includes Actions/EcoAction_RelieveNeed.h.

/** True while the agent that Actor shows runs a Relieve Need that lowers Need. */
bool IsRelieving(const AActor& Actor, const FGameplayTag& Need)
{
	const FEcoAgentState* const Agent = FindAgentOf(Actor);
	const int32 Action = Agent ? Agent->RunningPlan.Cursor.GetCurrentAction() : INDEX_NONE;
	if (Action == INDEX_NONE)
	{
		return false;
	}

	const FEcoAction_RelieveNeed* const Relief = Agent->Definitions.Actions[Action].GetPtr<FEcoAction_RelieveNeed>();
	return Relief && Relief->Need == Need;
}
```

An action type of your own can apply a Gameplay Effect while it runs instead, and the sound can follow its tag: see [Triggering effects and abilities](cpp-actions.md#triggering-effects-and-abilities).

## Every agent in the level

The subsystem has no list of its agents. Go through the level's actors with `TActorIterator` and call `GetNeedValue` on each: it is unset for an actor that shows no agent. To count the thirsty ones, compare the value with the one you call thirsty, or with the need's own `SatisfiedThreshold` (in `Definitions.Needs`), where its **Satisfied Fact** turns false. This misses agents that your code added without an actor.

## What you can read

With `Agent` from `FindAgentOf`:

| What | Where | Notes |
|---|---|---|
| A need's value | `Agent->FindNeed(Tag)->GetValue(Time)` | `FindNeed` returns nullptr if the agent does not have that need. |
| How urgent the need is | `Agent->Definitions.Needs[Index].GetUrgency(Value)` | The needs in `Agent->Needs` and `Agent->Definitions.Needs` are in the same order. |
| The goal it is pursuing | `Agent->RunningPlan.Goal` | An index into `Agent->Definitions.Goals`, whose `Tag` names the goal. `INDEX_NONE` while it has no plan. |
| The action it is doing | `Agent->RunningPlan.Cursor.GetCurrentAction()` | An index into `Agent->Definitions.Actions`, and into `Agent->Planning.Actions`, whose `DebugName` is the name the debug view shows. `INDEX_NONE` while it does nothing. |
| Whether a fact is true | `Agent->Planning.Facts.Get(Agent->Planning.Registry.Find(Tag))` | False for a fact that none of its actions and goals mentions. |
| Where it stands | `Agent->Location` | A `TOptional<FVector>`, taken from its actor at the agent's last update. |
| Its last failure | `Agent->GoalMemory.LastPlanFailure` | `Reason` is None if no plan has failed. It stays until the next failure, so compare its `Time` with now. |

## Read, don't write

Treat what you find as read-only, as the `const` in `FindAgentOf` does. The simulation expects needs and facts to change through actions: a thirst you lower from outside does not make the need's **Satisfied Fact** true, because only an action's effects do. To make an agent do or feel something, give it an action (see [C++ actions](cpp-actions.md)).
