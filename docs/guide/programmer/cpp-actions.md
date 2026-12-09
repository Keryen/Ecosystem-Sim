# C++ actions

An action is something a creature can do. Designers place actions on a creature and fill in their facts and cost (see the designer guide's [Actions](../designer/actions.md) page); this page is about writing a new action type in C++. Once it compiles, it appears in the type picker of the **Actions** list beside the built-in ones.

## Setting up

Your module needs `EcoSim` and `GameplayTags` in its `Build.cs` dependencies. An action type is a `USTRUCT` deriving from `FEcoAction`. It can live in any module that depends on EcoSim; it does not have to be in the plugin.

The picker lists every struct deriving from `FEcoAction`, but never `FEcoAction` itself. A struct written only as a base for other actions, or only for tests, should be declared `USTRUCT(meta = (Hidden))`, so designers can't pick it.

## A first action

Graze lowers a need while the creature eats, and succeeds once the need is low enough:

```cpp
// MyAction_Graze.h
#pragma once

#include "EcoAction.h"
#include "GameplayTagContainer.h"
#include "MyAction_Graze.generated.h"

/** Eats on the spot, lowering a need until it is low enough. */
USTRUCT(meta = (DisplayName = "Graze"))
struct FMyAction_Graze : public FEcoAction
{
	GENERATED_BODY()

	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;

	/** The need eating lowers. */
	UPROPERTY(EditAnywhere, Category = "Graze", meta = (Categories = "Need"))
	FGameplayTag Need;

	/** How much of the need each second of eating removes, from 0 to 1. */
	UPROPERTY(EditAnywhere, Category = "Graze", meta = (ClampMin = "0"))
	float ReliefPerSecond = 0.1f;

	/** The action succeeds once the need is at or below this value. */
	UPROPERTY(EditAnywhere, Category = "Graze", meta = (ClampMin = "0", ClampMax = "1"))
	float DoneAt = 0.f;
};
```

```cpp
// MyAction_Graze.cpp
#include "MyAction_Graze.h"

#include "EcoAgentState.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(MyAction_Graze)

FEcoActionResult FMyAction_Graze::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	FEcoNeedState* const Hunger = Context.State.FindNeed(Need);
	if (!Hunger)
	{
		return FEcoActionResult::Failed(TEXT("NeedMissing"));
	}

	Hunger->Reduce(ReliefPerSecond * DeltaSeconds, Context.Now);
	return Hunger->GetValue(Context.Now) <= DoneAt ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}
```

It only overrides `Tick`: the base `Start` returns Running, so the action is ticked from the next frame, and the base `End` does nothing. The built-in **Wait** (`Actions/EcoAction_Wait.h`) is a second short example; it keeps per-creature data.

If a designer lists the need's satisfied fact (`Fact.Fed`) in Graze's **Effects True**, **Done At** must be below that need's **Satisfied Threshold**, or Graze counts as failed when it succeeds (see [Log messages](#log-messages)).

## The lifecycle

The creature's plan is a list of actions run in order. For each one:

1. **`Start`** is called once, when the action's turn comes. Bind what the action works on here (its target, its animation), not earlier.
2. **`Tick`** is called once a frame, from the next frame on, while the action returns Running.
3. **`End`** is called once, however the action ended, with how it ended: Succeeded, Failed or Aborted. Release here anything Start or Tick claimed.

`Start` and `Tick` each return an `FEcoActionResult`:

| Result | What happens next |
|---|---|
| `Running()` | Ticked again next frame. |
| `Succeeded()` | `End(Succeeded)` runs, then the action's Effects True and Effects False apply to the creature's facts, and the next action starts in the same frame. After the last one, the creature picks a goal again at once. |
| `Failed(Reason)` | `End(Failed)` runs, the plan fails, and the creature picks a goal again at once. The failed goal is held back for a while, and the debug view shows the reason as the creature's last failure. |

A **reason** is a short name such as `TargetGone` or `NoPath`, shown to designers in the debug view, so pick one a designer can act on. `Failed` must always get one.

An action is **aborted** when the creature switches to a better goal that has a plan, when its goal is met some other way, or when the creature is removed. It gets `End(Aborted)`, and that is all: no effects apply, and nothing counts as failed.

The action changes the world (moves the creature, lowers a need); the planner's facts become true only through an action's effects when it succeeds. The one other change is a need turning its satisfied fact false on its own when it reaches its threshold. Do not write the creature's facts from an action.

## Per-creature data

One action struct serves every creature that uses it, so its methods are `const` and its properties are settings, the same for everyone. Anything that changes while it runs on one creature, such as when it started or what it targets, goes in an **instance data** struct, as in StateTree tasks:

```cpp
/** What one creature's Graze remembers while it runs. */
USTRUCT()
struct FMyGrazeInstanceData
{
	GENERATED_BODY()

	/** The plant being eaten; weak, since the plant can be destroyed while the action runs. */
	TWeakObjectPtr<AActor> Plant;

	/** The eating animation, kept loaded while the action runs. */
	UPROPERTY()
	TObjectPtr<UAnimMontage> Montage;
};

const UScriptStruct* FMyAction_Graze::GetInstanceDataType() const
{
	return FMyGrazeInstanceData::StaticStruct();
}

// In Start, Tick or End:
FMyGrazeInstanceData& Data = Context.GetInstanceData<FMyGrazeInstanceData>();
```

- A fresh, default-constructed instance is made just before `Start` and dropped just after `End`. Nothing carries over from one run to the next.
- `GetInstanceData<T>()` must name the type `GetInstanceDataType` returns. An action that returns nullptr has no instance data and must not ask for it.
- **Assets** the action uses while it runs (a montage, a curve): an object pointer marked `UPROPERTY()`. EcoSim reports instance data to the garbage collector through its reflected properties, so an unmarked pointer is not seen and the object can be collected under the running action.
- **Actors**: `TWeakObjectPtr`, and check it in every `Tick`. Keeping an actor referenced does not stop it from being destroyed. If it is gone, fail with a reason such as `TargetGone`.
- **Other creatures**: their `FEcoAgentHandle`, never a pointer (see [Other creatures](#other-creatures)).

## Time

`Context.Now` is the simulation time in seconds. It pauses with the game and follows time dilation. For anything that lasts a set time, compare `Context.Now` with a start time stored in instance data, as Wait does. Adding up `DeltaSeconds` works too, but drifts over long waits. `DeltaSeconds` suits rates, as in Graze.

## Other creatures

`Context.Simulation` is the `UEcoSimSubsystem` running the creature. It is null when an action runs in a test without a world, so check it before use. `Context.State.Handle` is this creature's handle.

- **Removing a creature.** `Context.Simulation->RemoveAgent(Handle)` is safe from any action call. A removed creature's running action gets `End(Aborted)` at once. If an action removes its own creature, its `End(Aborted)` runs right after the current call returns, never inside it, and the current call's result is ignored. If that call was `End` itself, `End` is not called again. A creature is removed once: if two foxes try to eat the same rabbit in one frame, the second `RemoveAgent` returns false.
- **Adding a creature.** `AddAgent` called from an action returns the new creature's handle at once, but the creature exists, and `FindAgent` finds it, only once the subsystem's update for this frame ends. The one exception is an `End` run by a `RemoveAgent` called outside the update: a creature it adds exists once that removal returns.
- **Reading a creature.** `FindAgent(Handle)` returns a pointer to use straight away. Do not keep it: it can be invalidated when creatures are added. Keep the handle, and call `FindAgent` again next time. A handle to a removed creature finds nothing (nullptr), even if a new creature has reused its slot.

## What End cannot promise

`End` runs once for every action that started, while the world runs. Two cases miss it:

- **The world ends.** Normally a creature's actor ends play before the world shuts down, which removes the creature and ends its action as aborted. If the world shuts down without fully starting play, or for a creature with no actor (planned for large populations), the action gets no `End`. Do not rely on `End` to save state or undo changes outside the world.
- **A direct store removal.** `FEcoAgentStore::Remove` frees a creature without ending its action. Remove creatures through `UEcoSimSubsystem::RemoveAgent`, which ends it first.

## Running plans from your own code

The subsystem runs every action of its creatures, and has no way yet to run one from outside its update. Its store is private, and `FindAgent` only gives you a pointer outside any hold, which is the unprotected case described below. So do not call `EcoPlanExecution::Tick`, `UpdatePlan` or `Abort` on the subsystem's creatures. To stop one, use `RemoveAgent`.

On an `FEcoAgentStore` you own (in a test or a tool), call them inside `HoldChanges` (or `ForEach`). Actions can add and remove creatures, and only a hold keeps the store from changing under the call. Outside a hold, an action that removes its own creature is caught (see the warning below), but an action that adds a creature can move the running creature's data under it.

## Log messages

Warnings appear in the output log under `LogEcoSim`, each time they happen. An *ensure* breaks into an attached debugger once per session in development builds and logs `Ensure condition failed` with a call stack; *ensure only* means there is no `LogEcoSim` warning beside it.

| Message starts with | What it means | What to do |
|---|---|---|
| `EcoSim: <action> failed without a reason` (warning), with `EcoSim: an action failed without a reason` (*ensure*, from `FEcoActionResult::Failed`) | An action returned `Failed` with no name, so the debug view cannot say why. | Pass a reason: `Failed(TEXT("TargetGone"))`. |
| `EcoSim: action <action> costs <n>, so the planner never uses it`, with `EcoPlanner: action <action> has a cost of 0 or less and is never used` (*ensure*, from the planner) | The action's Cost is 0 or less. The editor doesn't allow that (its minimum is 0.01), so it comes from a C++ default or from code setting it. | Give Cost a value above 0. |
| `EcoSim: <action> succeeded but left <need> at …` | The action makes a need's satisfied fact true but returned Succeeded with the need still at or above its threshold. It counts as failed with the reason `NeedNotRelieved`; otherwise the creature would repeat it in a loop. | Run the action until the need is below its **Satisfied Threshold**, or remove the fact from its Effects True. |
| `EcoSim: a creature removed during its own action <action> outside a hold` (*ensure*) | Code ran an action on a store's creature outside a hold, and the action removed its own creature. The creature is kept until the next hold so the action's data stays valid. | Wrap the call in `HoldChanges`, and never run plans on the subsystem's creatures yourself (see [Running plans from your own code](#running-plans-from-your-own-code)). |
| `EcoSim: the creature store's loop started inside another loop or a removal` (*ensure*) | `ForEach` was called on a store that was already looping or removing a creature. That loop was skipped, so it visited no creature. Only code that owns a store can cause this; the subsystem's own update never does. | Don't start a loop on a store from inside its own loop or removal. |
| `EcoSim: a plan reached action slot <n>, which is empty or missing` (*ensure only*) | Should never happen: the planner never chooses an empty slot. The plan fails with the reason `MissingAction`. | Report it as a bug. |
| `EcoSim: a creature's needs (…), need definitions (…) and satisfied facts (…) do not line up` (*ensure only*) | A creature's state was built without going through the subsystem (in a test, say), so its needs and their satisfied facts don't match. | Create creatures with `AddAgent`. |

Warnings about a creature's data (an empty action entry, too many facts, two starting facts in one exclusive group, a goal driven by a missing need) are written for designers and explained on the designer pages: [Actions](../designer/actions.md) and [Goals](../designer/goals.md).
