# C++ actions

An action is something an agent can do. Designers place actions on an agent and fill in their facts and cost (see the designer guide's [Actions](../designer/actions.md) page); this page is about writing a new action type in C++. Once it compiles, it appears in the type picker of the **Actions** list beside the built-in ones.

## Setting up

Your module needs `EcoSim` and `GameplayTags` in its `Build.cs` dependencies. An action type is a `USTRUCT` deriving from `FEcoAction`. It can live in any module that depends on EcoSim; it does not have to be in the plugin.

The picker lists every struct deriving from `FEcoAction`, but never `FEcoAction` itself. A struct written only as a base for other actions, or only for tests, should be declared `USTRUCT(meta = (Hidden))`, so designers can't pick it.

## A first action

Graze lowers a need while the agent eats, and succeeds once the need is low enough. The built-in **Relieve Need** already does this for designers, and Graze is a smaller version to learn from. Write your own when the action must do more than lower one need at a steady speed: use its target up, take an amount that depends on it, trigger an effect or an animation, or lower several needs at once.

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

It only overrides `Tick`: the base `Start` returns Running, so the action is ticked from the next frame, and the base `End` does nothing. The built-in **Wait** (`Actions/EcoAction_Wait.h`) is a second short example; it keeps per-agent data. **Relieve Need** (`Actions/EcoAction_RelieveNeed.h`) is a third: `Start` changes how fast the need changes and `End` changes it back, however the action ended.

If a designer lists the need's satisfied fact (`Fact.Fed`) in Graze's **Effects True**, **Done At** must be below that need's **Satisfied Threshold**, or Graze counts as failed when it succeeds (see [Log messages](#log-messages)). Lower the need in `Start` or `Tick`, before returning Succeeded: that check runs before `End`, so lowering it in `End` is too late.

## The lifecycle

The agent's plan is a list of actions run in order. For each one:

1. **`Start`** is called once, when the action's turn comes, if everything left of the plan can still be done: its targets exist, and each action's preconditions will hold when its turn comes. Being at the target is not checked again, so the agent may stand away from its target if either was moved. That is by design: it does the action where it stands. Do not fail because `Context.Locomotion->IsAt` says no, as it can be false right after a normal walk. Claim what the action needs here (a move, an effect), not earlier.
2. **`Tick`** is called once a frame, from the next frame on, while the action returns Running.
3. **`End`** is called once, however the action ended, with how it ended: Succeeded, Failed or Aborted. Release here anything Start or Tick claimed.

`Start` and `Tick` each return an `FEcoActionResult`:

| Result | What happens next |
|---|---|
| `Running()` | Ticked again next frame. |
| `Succeeded()` | `End(Succeeded)` runs, then the action's Effects True and Effects False apply to the agent's facts, and the next action starts in the same frame, if the rest of the plan can still be done; otherwise the plan ends there. So never leave anything for the next action to clean up. After the last one, the agent picks a goal again at once. If the action should have relieved a need and did not, it counts as failed instead, and gets `End(Failed)` (see `succeeded but left` under [Log messages](#log-messages)). |
| `Failed(Reason)` | `End(Failed)` runs, the plan fails, and the agent picks a goal again at once. It tries this action last, for every goal and target, for its **Failure Memory Seconds** (60 by default) or until the action succeeds (see [When an action fails](../designer/actions.md#when-an-action-fails)). If a way that uses nothing that failed leads to the goal, it takes that one at once; if not, the goal is held back for a while, 30 seconds by default, and the agent may later set off for the same target again. The debug view shows the reason under **Last failure** and **Failed actions**. |
| `TargetFailed(Reason)` | The same as `Failed(Reason)`, but the agent tries the action's target last instead of the action, so it can do the same at another target at once. The debug view shows it under **Failed targets**. For an action with no target it is the same as `Failed` (see [Working on a target](#working-on-a-target)). |
| `Interrupted(Reason)` | Something outside the action ended it, and it could go on if it started again. `End(Aborted)` runs and the plan stops, which is not a failure: nothing is remembered or held back, and the agent plans again at once, usually the same action. So return it only for a cause that does not last, or the agent starts and stops for as long as the cause does. The debug view shows the reason under **Last stopped plan**. |

A **reason** is a short name such as `NoPath` or `NeedMissing`, shown to designers in the debug view, so pick one a designer can act on. `Failed`, `TargetFailed` and `Interrupted` must always get one.

An action is **aborted** when the agent switches to a better goal that has a plan, when its goal is met some other way, when it is left for a cheaper plan or a later action of its plan can no longer be done (both only if its `AcceptsNewTarget` returns true), when the target it works on no longer exists (see [Working on a target](#working-on-a-target)), when it returns `Interrupted`, or when the agent is removed. It gets `End(Aborted)`, and that is all: no effects apply, and nothing counts as failed.

The action changes the world (moves the agent, lowers a need); the planner's facts become true only through an action's effects when it succeeds. Two other changes come on their own: a need turns its satisfied fact false when it reaches its threshold, and whether the agent is at its target follows where it stands. Do not write the agent's facts from an action.

## Per-agent data

One action struct serves every agent that uses it, so its methods are `const` and its properties are settings, the same for everyone. Anything that changes while it runs on one agent, such as when it started or what it targets, goes in an **instance data** struct, as in StateTree tasks:

```cpp
/** What one agent's Graze remembers while it runs. */
USTRUCT()
struct FMyGrazeInstanceData
{
	GENERATED_BODY()

	/** The tuft of grass shown in its mouth; weak, since it can be destroyed while the action runs. */
	TWeakObjectPtr<AActor> Tuft;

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
- **Actors**: `TWeakObjectPtr`, and check it in every `Tick`. Keeping an actor referenced does not stop it from being destroyed. If the action cannot go on without it, fail with a reason that names it. This is not for the action's target: find that through `Context.TargetHandle`, and don't fail when it is gone (see [Working on a target](#working-on-a-target)).
- **Other agents**: their `FEcoAgentHandle`, never a pointer (see [Other agents](#other-agents)).

## Time

`Context.Now` is the simulation time in seconds. It pauses with the game and follows time dilation. For anything that lasts a set time, compare `Context.Now` with a start time stored in instance data, as Wait does. Adding up `DeltaSeconds` works too, but drifts over long waits. `DeltaSeconds` suits rates, as in Graze.

## Moving the agent

An action moves its agent through `Context.Locomotion`, an `IEcoLocomotion` (`Locomotion/EcoLocomotion.h`), never through the AI controller or the movement component directly. It is null when the agent has no locomotion component, and becomes null once the component is destroyed (it is held weakly), so check it in every call and fail with `EcoMoveFailure::NoLocomotion`.

- **`MoveTo(Request)`** orders a move and returns its id. The request is a point (`Location`) or an actor to follow (`SetTargetActor`), with an optional `AcceptanceRadius` (unset uses the locomotion's default). Keep the id in instance data.
- **`GetStatus(Id)`** says where the move stands: Moving, Arrived, or Failed with a reason. Poll it in `Tick`; an ended move keeps its status until a newer order replaces it.
- **`Stop(Id)`** stops the move if it is still the running one. Call it in `End`, however the action ended: it ignores a move that has already ended, and a default id from an action that never ordered one.
- **`FindRandomReachablePoint(Radius)`** returns a point the agent can walk to, or the reason there is none.
- **`IsAt(Location)`** says whether the agent already stands there: a move with the default acceptance radius would arrive without a step. It is false when the locomotion cannot tell.
- **`CanReach(Location)`** says whether a path takes the agent to a point. EcoSim asks it when it chooses targets, and before an agent leaves one it is walking to.

Where the agent stands is not the locomotion's to say: read `Context.State.Location`, which EcoSim takes from the agent's actor once per update, after the running action's `Tick` (a Character's feet). It has no value for an agent that never had an actor, unless your code set it.

Go Home walks to a point set on the action, `Burrow`, and keeps the move's id in its instance data (see [Per-agent data](#per-agent-data)):

```cpp
// MyAction_GoHome.h
#pragma once

#include "EcoAction.h"
#include "Locomotion/EcoMoveTypes.h"
#include "MyAction_GoHome.generated.h"

/** What one agent's Go Home remembers while it runs. */
USTRUCT()
struct FMyGoHomeInstanceData
{
	GENERATED_BODY()

	/** The move Start ordered. */
	FEcoMoveId MoveId;
};

/** Walks to the burrow. */
USTRUCT(meta = (DisplayName = "Go Home"))
struct FMyAction_GoHome : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/** Where the burrow is, in the world. */
	UPROPERTY(EditAnywhere, Category = "Go Home")
	FVector Burrow = FVector::ZeroVector;
};
```

```cpp
// MyAction_GoHome.cpp
#include "MyAction_GoHome.h"

#include "Locomotion/EcoLocomotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(MyAction_GoHome)

const UScriptStruct* FMyAction_GoHome::GetInstanceDataType() const
{
	return FMyGoHomeInstanceData::StaticStruct();
}

FEcoActionResult FMyAction_GoHome::Start(FEcoActionContext& Context) const
{
	if (!Context.Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	FEcoMoveRequest Request;
	Request.Location = Burrow;
	Context.GetInstanceData<FMyGoHomeInstanceData>().MoveId = Context.Locomotion->MoveTo(Request);
	return FEcoActionResult::Running();
}

FEcoActionResult FMyAction_GoHome::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	if (!Context.Locomotion)
	{
		return FEcoActionResult::Failed(EcoMoveFailure::NoLocomotion);
	}

	const FEcoMoveStatus Status = Context.Locomotion->GetStatus(Context.GetInstanceData<FMyGoHomeInstanceData>().MoveId);
	switch (Status.State)
	{
	case EEcoMoveState::Moving:
		return FEcoActionResult::Running();
	case EEcoMoveState::Arrived:
		return FEcoActionResult::Succeeded();
	default:
		return FEcoActionResult::Failed(Status.FailureReason);
	}
}

void FMyAction_GoHome::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	if (Context.Locomotion)
	{
		Context.Locomotion->Stop(Context.GetInstanceData<FMyGoHomeInstanceData>().MoveId);
	}
}
```

- **Return `Interrupted` for a move that failed as `EcoMoveFailure::Interrupted`**, as Move To Target and Wander do: something else stopped the agent, so the action is not to blame.
- **Fail with the move's reason in any other case.** The standard reasons are in `EcoMoveFailure` (`Locomotion/EcoMoveTypes.h`); a locomotion can add its own, such as `EcoNavMeshFailure::OffNavMesh`. Passing the reason on lets the debug view say why. An action that picks its own points, as Wander does, can try another one after a reason that a new point may fix (`NoPath`, `Stuck`, `NoReachablePoint`), and fails at once on any other, including reasons you don't know. One that walks to its target does not retry: it blames the target (see [Walking to the target](#walking-to-the-target)).
- **Order once, then poll.** Every order replaces the running move and starts pathfinding again, so an action that orders a move every `Tick` keeps its agent from getting anywhere. The debug view's Move number climbs with every order, which shows it.
- **Ids belong to one locomotion.** Ask the locomotion that issued an id. `GetStatus` refuses a default id (asked before any order) and an id past the locomotion's latest (see [Log messages](#log-messages)), but an id from another locomotion below that is not detected: it reads one of this locomotion's moves.

**Wander** (`Actions/EcoAction_Wander.h`) is the full example: it queries points, retries some failures, and pauses on the simulation clock.

## Triggering effects and abilities

An action never drives the animation, sounds or other systems directly. It triggers a Gameplay Effect or an ability on its agent, picked by the designer, and those systems react to the tags it grants. Nothing in `FEcoAction` does this for you: each action decides what it triggers and when. The helpers are in `EcoAbilitySystem.h`:

- **`EcoAbilitySystem::ApplyEffect(Context, Effect)`** applies an effect and returns its handle. Keep the handle in instance data (an `FActiveGameplayEffectHandle`). The handle names no effect when the effect is None, when it is Instant, when the component refuses it, and when the agent has no Ability System Component, which the log warns about once per agent that has an actor.
- **`EcoAbilitySystem::RemoveEffect(Context, Handle)`** takes that effect back and resets the handle. If the effect stacks, it removes one stack; at a stack limit applying adds none, so an effect other systems also apply should have no limit. Call it in `End`, outside any check on the locomotion, so an aborted action leaves nothing behind. It ignores a handle already reset, an effect that has expired and an actor that is gone.
- **`EcoAbilitySystem::Find(Context)`** returns the agent's Ability System Component, or null, for anything else: activating an ability, sending a gameplay event. Whatever the action starts this way, it ends in `End`.

The component is found once, when the agent begins play, and is assumed to stay as long as the agent. The Eco Agent component does it; code that calls `UEcoSimSubsystem::AddAgent` itself passes it. An action that lasts a while should apply its effect when the behaviour really starts, as Move To Target does once its move is accepted, and Wander at each walk.

The planner knows nothing of effects and tags on the actor: what an action changes for planning stays in its **Effects True** and **Effects False**.

If your module uses the ability system's own types, add `GameplayAbilities` to its `Build.cs`.

## Working on a target

An action that works on a target names its kinds in `TargetKinds`, a tag container under `Target` that designers fill as **Target Kinds** (see the designer guide's [Targets](../designer/targets.md)). While the agent has chosen no target of those kinds, the planner leaves the action out, so a running action with Target Kinds always gets a target's handle.

`Context.TargetHandle` is that target's handle, an `FEcoTargetHandle` (`Targets/EcoTargetList.h`), filled by EcoSim before every `Start`, `Tick` and `End`; a default handle for an action with no Target Kinds. It is the target the agent's plan holds, and it stays the same while your action runs, unless your action accepts new targets (see [Walking to the target](#walking-to-the-target)).

```cpp
/** Eats a whole plant in one bite. */
USTRUCT(meta = (DisplayName = "Eat Plant"))
struct FMyAction_Eat : public FEcoAction
{
	GENERATED_BODY()

	virtual bool NeedsTarget() const override { return true; }
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;

	/** The need eating lowers. */
	UPROPERTY(EditAnywhere, Category = "Eat Plant", meta = (Categories = "Need"))
	FGameplayTag Need;

	/** How much of the need one plant removes, from 0 to 1. */
	UPROPERTY(EditAnywhere, Category = "Eat Plant", meta = (ClampMin = "0", ClampMax = "1"))
	float ReliefPerPlant = 0.5f;

	/** The action succeeds once the need is at or below this value. */
	UPROPERTY(EditAnywhere, Category = "Eat Plant", meta = (ClampMin = "0", ClampMax = "1"))
	float DoneAt = 0.f;
};
```

A designer links it to a walk as any action done at a target, by its **Target Kinds** (see [Walking to a target, then using it](../designer/actions.md#walking-to-a-target-then-using-it)).

```cpp
// Includes EcoAgentState.h, EcoSimSubsystem.h, GameFramework/Actor.h and Locomotion/EcoMoveTypes.h.
FEcoActionResult FMyAction_Eat::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	const FEcoTarget* const Food = Context.Simulation ? Context.Simulation->FindTarget(Context.TargetHandle) : nullptr;
	if (!Food)
	{
		// Only a guard, for a test without a world: EcoSim ends the plan before it calls Tick with the target gone.
		return FEcoActionResult::Failed(EcoMoveFailure::TargetGone);
	}

	FEcoNeedState* const Hunger = Context.State.FindNeed(Need);
	if (!Hunger)
	{
		return FEcoActionResult::Failed(TEXT("NeedMissing"));
	}

	Hunger->Reduce(ReliefPerPlant, Context.Now);

	// Destroying the actor removes its target, so Food must not be read after this.
	if (AActor* const Plant = Food->Actor.Get())
	{
		Plant->Destroy();
	}

	// Still hungry: Running, and the plan ends because its target is gone.
	return Hunger->GetValue(Context.Now) <= DoneAt ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}
```

- **`FindTarget`** (on `Context.Simulation`, the `UEcoSimSubsystem`) returns the target's `Kind`, `Location` and `Actor` (weak), or null once the target has been removed.
- **A target that disappears is not your action's failure.** EcoSim checks that the target exists before every `Start` and `Tick`. Once it is gone (its actor destroyed or streamed out, or removed by another agent's action), the plan ends instead: a started action gets `End(Aborted)`, the goal is not held back, and the agent chooses again at once. So `Start` and `Tick` find the target, unless your own call has just removed it, the action has no Target Kinds, or a test runs without a world. `End` may find nothing.
- **Using the target up.** If your action removes its target (destroys its actor, or calls `RemoveTarget`) and its job is done, return Succeeded. If its job is not done, return Running, not Failed: the plan then ends as above before the next `Tick`, and the agent goes for another target with its goal not held back. A target added from code without an `Actor` has nothing to destroy, so Eat Plant would need `RemoveTarget` for one. Such an action should be the last of its plan to name those kinds: a later one with the same kinds finds the target gone, and the plan ends there.
- **Say when the target is the problem.** Return `FEcoActionResult::TargetFailed(Reason)` when the cause lies with this target and another may do, as Move To Target does for `NoPath` and `Stuck`. The agent then tries that target last for its **Failure Memory Seconds**. Return `Failed(Reason)` for anything else (no locomotion, a missing need, a mistake in the action's setup), and when unsure: the next target would fail the same way, and blaming the targets one by one would hide the real problem. The agent then tries the action last, at every target.
- **Keep the handle, not the pointer.** The pointer can die when a target is added or removed, which other agents' actions do between two of your calls. Call `FindTarget` again in each call that needs the target.
- **Go to `Location`, not to the actor.** Agents go where the target is stored, and designers keep it current with **Update Location**. A move to the stored location shows a forgotten Update Location where the agent walks, instead of hiding it behind a correct arrival.
- **Actions share a target by naming the same set of kinds.** EcoSim chooses one target per different set, so a move and an eat that name the same kinds get the same handle. An action cannot read another set's target.
- **An action with Target Kinds is done at its target**: the planner puts a walk there before it, or leaves the walk out when the agent is already there. For one that works from wherever the agent stands, such as a call or a throw, override it: `virtual bool WorksFromAfar() const override { return true; }`. The agent still chooses its target as for any action, so the target must be within its **Sense Range** and somewhere it could walk to; EcoSim has no shorter range for one action.
- **An action type that cannot work without a target** overrides `NeedsTarget` to return true. The log then warns about one with no Target Kinds when its agent is added.
- **Targets from code.** Most targets come from an Eco Target component. `AddTarget` on the subsystem adds one without it, from an `FEcoTarget` with a `Kind`, a `Location` and, if something shows it, an `Actor`, and returns its handle. Your code then owns it: call `SetTargetLocation` when it moves, and `RemoveTarget` when it goes, as the target outlives its actor.
- **Tests without a world.** `Context.Simulation` is null there, and `Context.TargetHandle` is whatever the test sets when it builds the context by hand.

### Walking to the target

Designers have **Move To Target** for this (see [its section](../designer/actions.md#move-to-target)), so write a walk of your own only when it must do something else. Its code is the complete example of what follows: read `Start`, `Tick` and `End` in `EcoAction_MoveToTarget.cpp` (where its `Start` calls `EcoMoveEffect::Apply`, which is private to the plugin, call `EcoAbilitySystem::ApplyEffect`), rather than starting from Go Home, which walks to a fixed point and has no target. So that the planner knows that the action takes the agent to its target, override `GoesToTarget`, and `NeedsTarget` (above) to be warned when the action has no Target Kinds:

```cpp
bool FMyAction_Sneak::GoesToTarget() const
{
	return true;
}
```

When the action succeeds, the agent counts as at the target of its Target Kinds, and no longer at any other. At each goal re-score EcoSim checks it again with `IsAt`. So go to the target's `Location`, and leave the request's `AcceptanceRadius` unset: after a move that stops farther away, the agent no longer counts as there at the next re-score. Without the override, EcoSim takes your walk for an action done at the target, and the agent never uses it to get there.

- **Follow a target that is moved.** Designers move targets with **Update Location**. Keep the `Location` you ordered in instance data, and order a new move only when the target's differs, as Move To Target does. Otherwise the agent arrives at the old place.
- **Change to a better target on the way.** Override `AcceptsNewTarget` to return true, as Move To Target does, and read `Context.TargetHandle` at every `Tick` instead of keeping it: it can be another target at any `Tick`, and at `End`. If you order a new move whenever the target's `Location` differs, as above, there is nothing more to do. EcoSim decides when to change (see the designer guide's [Changing target on the way](../designer/targets.md#changing-target-on-the-way)). Without the override the action keeps the target its plan was made with, even if it starts much later. Only the first action of the plan that names the set decides, so leave it false for an action that uses its target: the agent must already stand there.
- **It can also be left early.** While an action whose `AcceptsNewTarget` returns true runs, EcoSim compares what is left of its plan with other ways to the same goal, and may change plan (see the designer guide's [Changing to a cheaper way](../designer/actions.md#changing-to-a-cheaper-way)). It also ends the plan if a later action can no longer be done ([When a plan can no longer be done](../designer/actions.md#when-a-plan-can-no-longer-be-done)). Your action then gets `End(Aborted)`, as when a better goal takes over, so stop there what you started.
- **Blame the target when the way to it fails.** Return `TargetFailed(Status.FailureReason)` for `NoPath` and `Stuck`, and `Failed` for every other reason, as Move To Target does. With `Failed` for all of them, as Go Home does because it has no target, the agent remembers the walk instead of the target: it tries any other way to its goal first, but without one it sets off for the same target again once the goal is tried again, even with others within reach.
- **The distance is not in its cost** unless you override `GetExtraCost`, **nor in its choice of target** unless you override `GetTargetPriority` (both below). Without the second, every target is equally good to the walk: the agent still goes to the nearest, but does not change to a nearer one on the way.

## What an action costs

The planner prefers the cheapest plan. An action costs its **Cost**, which designers set, plus what `GetExtraCost` returns, 0 unless you override it. Move To Target adds the distance to its target:

```cpp
float FEcoAction_MoveToTarget::GetExtraCost(const FEcoActionCostContext& Context) const
{
	return static_cast<float>(CostPerDistance * Context.TargetDistance);
}
```

The context gives the agent's `State`, the `TargetHandle` chosen for the action's Target Kinds and the straight-line `TargetDistance` to it in centimetres (0 with no target), `Simulation` (null in a test without a world) and `Now`. It is read-only: the agent is only planning.

- **Never return less than 0.** A lower value counts as 0, with a warning and an ensure.
- **Keep it cheap.** At each goal re-score it is asked for every action that can help with a goal the agent is about to plan, once however many of those goals can use it, and whether or not a search follows. The goal whose plan it keeps is not planned again: its actions are asked only while the agent is on its way, for the comparison with other plans.
- **Read the target only from the context**, never from the target selections in `State`. The agent looks for targets goal by goal, so those of other kinds may not be known yet, and on its way the context gives the target the plan holds, which may not be the one last chosen. The needs and the `Location` in `State` are safe to read. The same holds for `GetTargetPriority` below, where even the action's own kinds are still being chosen.
- **It is asked again while the action runs**, with the distance left to the target it is going to. Return what is still to be paid, as Move To Target does: with an answer that does not fall as the agent gets nearer, it can leave its walk for another way just before it arrives.
- **One answer serves every goal**, so it cannot depend on the goal or on the plan's other actions.
- **It is not asked** while the action is left out for lack of a target, or when its Cost is 0 or less, which no extra cost makes usable.
- **It is on the scale of Cost.** An extra 1 weighs as much as one more action with the default Cost. The [debug view](../debugging/debug-view.md) shows both parts of each action's cost.

## How good a target is

The agent chooses the target with the highest **priority** it can reach (see the designer guide's [What makes a target better](../designer/targets.md#what-makes-a-target-better)). An action says how good a target is for it by overriding `GetTargetPriority`, which returns 1 for every target unless overridden. Move To Target ranks by distance; an action that uses the target ranks by what the target gives:

```cpp
// In the header, which includes EcoPriorityCurve.h:
/** How good a plant is by the food it holds. */
UPROPERTY(EditAnywhere, Category = "Eat")
FEcoPriorityCurve PriorityByFood = { .InputRange = FFloatInterval(0.f, 10.f), .OutputRange = FFloatInterval(0.1f, 1.f) };

// In the .cpp file:
float FMyAction_Eat::GetTargetPriority(const FEcoTargetPriorityContext& Context) const
{
	const AMyPlant* const Plant = Cast<AMyPlant>(Context.Target.Actor.Get());
	return Plant ? PriorityByFood.Evaluate(Plant->Food) : 0.f; // Not a plant: comes last
}
```

`FEcoPriorityCurve` (`EcoPriorityCurve.h`) gives designers a curve type, an input range and an output range, and `Evaluate` turns a value into a priority. By default it maps 0 to 1 onto 0 to 1 in a straight line, so give it ranges that fit your value. For a distance the default gives every target from 1 cm on the same priority; Move To Target starts from Exponential Out, 100 to 2000 and 1 to 0.05. Any function that returns 0 or more works as well.

The context gives the `Target` to rank and its `TargetHandle`, the agent's `State`, the straight-line `Distance` to the target in centimetres, `Simulation` (null in a test without a world) and `Now`. It is read-only: change nothing, and add or remove no targets.

- **The priorities of every action with the same Target Kinds are multiplied**, as one target serves them all. With the walk's `Priority By Distance` and the eat above, a plant is ranked by its food for the distance. An action of another goal that names the same kinds counts too.
- **Only the ratio between two targets matters**, so 1 for every target leaves the choice to the other actions.
- **Never return less than 0.** A lower value counts as 0, with a warning and an ensure. A target at 0 comes after the others, but is still chosen when the agent can reach no other. It also loses its **Target Inertia**: 0 times anything is 0.
- **Keep it cheap.** It is asked for every target of those kinds within the Sense Range, at each goal re-score where the agent gets to a goal that can use them, and at each update while the locomotion cannot tell what it can reach.
- **It is asked about the target the plan holds at any distance**, also past the Sense Range, before the agent changes to another.
- **Priority or cost?** Priority chooses between targets of one set of kinds; it never reaches the planner. The planner compares ways to a goal by cost, each with the target already chosen for it. So a better target farther away makes its walk dearer. If it should also win against another way to the goal, return less from `GetExtraCost` for a better target; its context has that target's handle.

## Writing a locomotion

A locomotion moves agents some other way: flying, swimming, a crowd system. It is a component implementing `IEcoLocomotion`, in C++ only. The agent component takes the first component on its actor that implements the interface, when the agent begins play.

- **Ids and statuses.** Keep an `FEcoMoveTracker` (`Locomotion/EcoMoveTracker.h`): `Begin` in `MoveTo`, then `Arrive` or `Fail` when the move ends, and `GetStatus` passed straight through. It applies the rules every locomotion shares: a new order replaces the running one, which then reads `Replaced`, and an id the tracker never issued is refused with a warning and an ensure. Call `SetOwnerName` in `BeginPlay` so those warnings name the agent. `Arrive` and `Fail` return false when the move has already ended or been replaced, so a late result never changes a newer move.
- **`MoveTo`** must also end the old movement, since the tracker only keeps the records. If `HasTargetActor()` is true but `GetTargetActor()` is null, fail the move with `TargetGone`; do the same if the actor leaves play during the move. With `AcceptanceRadius` unset, use a default of your own. If something keeps the agent from moving, fail the move at once with a reason of your own, so a forgotten unlock shows.
- **`Stop`** calls `Tracker.Stop`, and halts the agent when that returns true. Without the halt, an aborted walk reads Stopped while the agent walks on.
- **`EndPlay`** fails a running move with `Interrupted` and halts the agent, since nobody tracks the move any more.
- **`GetLatestMove`** returns `Tracker.GetLatest()`. The debug view reads it.
- **`FindRandomReachablePoint`** must never return a point the agent would reach without a step. Actions such as Wander count every arrival as progress: a move that arrives where the agent stands resets their failure count, so the agent would stand still forever with nothing failing. Return no point instead, with `NoReachablePoint` or a reason of your own.
- **`CanReach`** answers whether a path takes the agent to a point, not how long it is. Return `Unreachable` with the point's reason (`NoPath`, or one of your own), and `CannotTell` with your reason when no point can be tested now (a setup problem, an agent standing where no path can start), so the caller stops at the first instead of testing every point. Both need a reason; an answer without one is refused with a warning and an ensure, and the debug view shows `MissingReason`. Keep it cheap: a caller may test several points in a row. Never add or remove targets from it: target selection calls it while going through them.
- **`IsAt`** answers whether a move to a point with your default arrival would arrive without a step. Use the same test as your `MoveTo`: if they disagree, an agent that has arrived reads as not there and walks again. Return false when you cannot tell, without a warning.
- **Reasons of your own** go in a namespace of `FName`s, as `EcoNavMeshFailure` does, with a comment that tells designers what to check: the debug view shows the name, and the guide's [Why a move fails](../designer/movement.md#why-a-move-fails) covers only the built-in ones. Actions fail at once on reasons they don't know.
- **Setup problems** (no controller, no navigation): fail the move at once with a reason, and warn once per agent and reason, as the NavMesh locomotion does.

The NavMesh locomotion (`Locomotion/EcoNavMeshLocomotionComponent.h`) is the full example.

**Your own AI controller.** The NavMesh locomotion moves through `AAIController::MoveTo`. A controller that overrides it must pass the request on unchanged and return what `Super::MoveTo` returns: the locomotion matches the returned id with the path-following component's current request. A controller that changes the request (allowing partial paths, another acceptance radius) makes EcoSim's arrival disagree with the engine's, and one that returns another id makes every move fail as Interrupted.

## Other agents

`Context.Simulation` is the `UEcoSimSubsystem` running the agent. It is null when an action runs in a test without a world, so check it before use. `Context.State.Handle` is this agent's handle.

- **Removing an agent.** `Context.Simulation->RemoveAgent(Handle)` is safe from any action call. A removed agent's running action gets `End(Aborted)` at once. If an action removes its own agent, its `End(Aborted)` runs right after the current call returns, never inside it, and the current call's result is ignored. If that call was `End` itself, `End` is not called again. An agent is removed once: if two foxes try to eat the same rabbit in one frame, the second `RemoveAgent` returns false.
- **Adding an agent with an actor.** Give the actor an Eco Agent component and let it do the rest: it adds the agent when it begins play, with the actor's locomotion and Ability System Component, and removes it when the actor ends play. It reads its properties once, at that moment, so fill them before you register it; changing them on an actor that is already playing does nothing:

  ```cpp
  // Rabbit already has its locomotion component.
  UEcoAgentComponent* const Agent = NewObject<UEcoAgentComponent>(Rabbit);
  Agent->Needs = RabbitNeeds;
  Agent->Goals = RabbitGoals;
  Agent->Actions = RabbitActions;
  Agent->RegisterComponent(); // Adds the agent now, or when Rabbit begins play if it has not yet
  ```
- **Adding an agent without the component.** `AddAgent(Definitions, Locomotion, ASC, Actor)` takes an `FEcoAgentDefinitions` (`EcoAgentState.h`) with the same fields as the component's properties, and optionally what moves the agent, its Ability System Component and the actor that shows it. The agent takes its location from that actor at each update, and keeps the last one when the actor goes. With no actor, set `Location` in the state `FindAgent` returns, once it finds the agent (see **When it exists** below); with neither, it chooses no targets (**NoLocation**). Your code then owns the agent: call `RemoveAgent` when its actor goes, or it lives on without one. The debug view finds agents through the Eco Agent component, so it cannot show this one.
- **When it exists.** `AddAgent` called from an action returns the new agent's handle at once, but the agent exists, and `FindAgent` finds it, only once the subsystem's update for this frame ends. The one exception is an `End` run by a `RemoveAgent` called outside the update: an agent it adds exists once that removal returns.
- **Giving it actions.** `Actions`, on the component and in the definitions, holds a copy of each action. Name the action's type in `Make`; without it, `Make(Graze)` can copy only the `FEcoAction` part, and the agent gets an action that does nothing:

  ```cpp
  FMyAction_Graze Graze;
  Graze.DoneAt = 0.1f;
  RabbitActions.Add(TInstancedStruct<FEcoAction>::Make<FMyAction_Graze>(Graze));
  ```
- **Reading an agent.** `FindAgent(Handle)` returns a pointer to use straight away. Do not keep it: it can be invalidated when agents are added. Keep the handle, and call `FindAgent` again next time. A handle to a removed agent finds nothing (nullptr), even if a new agent has reused its slot. From code outside an action, see [Reading an agent from code](reading-agents.md).

## What End cannot promise

`End` runs once for every action that started, while the world runs. Two cases miss it:

- **The world ends.** Normally an agent's actor ends play before the world shuts down, which removes the agent and ends its action as aborted. If the world shuts down without fully starting play, or for an agent with no actor (planned for large populations), the action gets no `End`. Do not rely on `End` to save state or undo changes outside the world.
- **A direct store removal.** `FEcoAgentStore::Remove` frees an agent without ending its action. Remove agents through `UEcoSimSubsystem::RemoveAgent`, which ends it first.

## Running plans from your own code

The subsystem runs every action of its agents, and has no way yet to run one from outside its update. Its store is private, and `FindAgent` only gives you a pointer outside any hold, where these calls are refused. So do not call `EcoPlanExecution::Tick`, `UpdatePlan` or `Abort` on the subsystem's agents. To stop one, use `RemoveAgent`.

On an `FEcoAgentStore` you own (in a test or a tool), call them inside `HoldChanges` (or `ForEach`). After `UpdatePlan`, call `StopPlanOnTheWay` and then `ChangeToCheaperPlan`, in that order: without the first, an agent walks on when a later action can no longer be done. Actions can add and remove agents, and only a hold keeps the store from changing under the call. Outside a hold they do nothing and log a warning (see below).

## Log messages

Warnings appear in the output log under `LogEcoSim` (the planner's under `LogEcoPlanner`), each time they happen. An *ensure* breaks into an attached debugger once per session in development builds and logs `Ensure condition failed` with a call stack; the warning beside it still appears every time.

| Message starts with | What it means | What to do |
|---|---|---|
| `EcoSim: <action> failed without a reason` (warning), with `EcoSim: an action failed without a reason` (*ensure*, from `FEcoActionResult::Failed`) | An action returned `Failed` or `TargetFailed` with no name, so the debug view cannot say why. | Pass a reason: `Failed(TEXT("NeedMissing"))`. |
| `EcoSim: action <action> costs <n>, so the planner never uses it`, with `EcoPlanner: action <action> costs <n> (its own cost), so this search never uses it; a cost must be above 0` (*ensure*, from the planner) | The action's Cost is 0 or less. The editor doesn't allow that (its minimum is 0.01), so it comes from a C++ default or from code setting it. | Give Cost a value above 0. |
| `EcoSim: action <action> returned an extra cost of <n>, which counts as 0` (warning, with an *ensure*) | The action's `GetExtraCost` returned a value below 0. | Return 0 or more (see [What an action costs](#what-an-action-costs)). |
| `EcoSim: action <action> gave a target a priority of <n>, which counts as 0` (warning, with an *ensure*) | The action's `GetTargetPriority` returned a value below 0. | Return 0 or more (see [How good a target is](#how-good-a-target-is)). |
| `EcoSim: action <action> needs a target but has no Target Kinds` | The action type's `NeedsTarget` returns true, but the action on this agent names no kinds, so it never gets a target. | Fill in the action's **Target Kinds**. |
| `EcoSim: goal <goal> has a Target Inertia of <n>, below 1, …` | Code gave a goal a Target Inertia below 1. The editor doesn't allow that. The agent can leave a target for a worse one. | Set it to 1 or more. |
| `EcoSim: goal <goal> has a Cheaper Plan Margin of <n>, …` | Code gave a goal a margin of 0 or less. The editor doesn't allow less than 0.1. It does not grow with each change, so the agent can keep turning between two ways. | Set it to 0.1 or more. |
| `EcoSim: Sense Range is <n> cm, below 0, …` | Code gave an agent a negative Sense Range. The editor doesn't allow that. It senses nothing, as with 0; there is no unlimited range. | Give it a range in centimetres, 0 or more. |
| `EcoSim: <action> succeeded but left <need> at …` | The action makes a need's satisfied fact true but returned Succeeded with the need still at or above its threshold. It counts as failed with the reason `NeedNotRelieved`; otherwise the agent would repeat it in a loop. | Run the action until the need is below its **Satisfied Threshold**, or remove the fact from its Effects True. |
| `EcoSim: an agent moved by a component of <actor> was added without an actor` (warning, with an *ensure*) | Code called `AddAgent` with a locomotion component but no actor, so the agent's location never follows it and it chooses targets from the wrong place, or none. It is still added. | Pass the actor as `AddAgent`'s last argument (see [Other agents](#other-agents)). |
| `EcoSim: <function> was called outside a hold on an agent of a store` (warning, with an *ensure*) | Code called a function that can run an agent's actions, such as `EcoPlanExecution::Tick`, without holding its store's changes. The call did nothing: the agent keeps its plan and its running action. | On a store you own, wrap the call in `HoldChanges`. Never run plans on the subsystem's agents yourself (see [Running plans from your own code](#running-plans-from-your-own-code)). |
| `EcoSim: the agent store's loop started inside another loop or a removal` (*ensure*) | `ForEach` was called on a store that was already looping or removing an agent. That loop was skipped, so it visited no agent. Only code that owns a store can cause this; the subsystem's own update never does. | Don't start a loop on a store from inside its own loop or removal. |
| `EcoSim: GetStatus was given move <n>, which <agent>'s locomotion never issued` (*ensure*; also `Stop`, and `Arrive` or `Fail` from a locomotion) | An action asked about a move before ordering one (a default id, `0`), or kept an id from another locomotion. `GetStatus` then reads Failed, `UnknownMove`. From `Arrive` or `Fail`, a locomotion lost its own move's id. | Order the move before polling it, and ask the locomotion that issued the id. |
| `EcoSim: <agent> had no Ability System Component when it began play, so <effect> is not applied` (warning) | An action applied an effect to an agent whose actor had no Ability System Component when it began play; one added later is not seen. The action goes on without it. It appears once per agent. | Add the component to the agent before it begins play, or clear the effect on the action. |
| `EcoSim: compared a plan whose target no longer exists, for <action>` (warning, with an *ensure*) | Code that runs plans itself called `ChangeToCheaperPlan` on a plan with a target gone. Nothing was compared. | Call `StopPlanOnTheWay` first (see [Running plans from your own code](#running-plans-from-your-own-code)). |
| `EcoSim: a plan reached action slot <n>, which is empty or missing` (*ensure*) | Should never happen: the planner never chooses an empty slot. The plan fails with the reason `MissingAction`. | Report it as a bug. |
| `EcoSim: an agent's needs (…), need definitions (…) and satisfied facts (…) do not line up` (*ensure*) | An agent's state was built without going through the subsystem (in a test, say), so its needs and their satisfied facts don't match. | Create agents with `AddAgent`. |
| `EcoSim: the locomotion of <agent> answered a reach test without a reason` (warning, with an *ensure*) | A locomotion returned `Unreachable` or `CannotTell` from `CanReach` with no reason. The answer still counts, and the debug view shows `MissingReason`. | Return a reason with every answer that is not `Reachable`, such as `NoPath` (see [Writing a locomotion](#writing-a-locomotion)). |
| `EcoSim: <agent> selected targets with no kind` (warning, with an *ensure*) | Code called `FEcoTargetList::Select` with an empty set of kinds, so no target was chosen. | Pass at least one kind, a tag under Target. |
| `EcoSim: a target with no kind was refused` (warning, with an *ensure*) | Code called `FEcoTargetList::Add` with an empty kind, so the target got no handle. Target components refuse an empty kind before adding, with their own warning. | Give the target a kind under Target. |

Warnings about an agent's data (an empty action entry, too many facts, a fact an action lists both ways, two starting facts in one exclusive group, a group's parent tag used as a fact, an action done at a target that no action goes to, a walk to where nothing is done, a goal driven by a missing need, a Near Tie Margin too wide for the inertia, a target component with no Kind) are written for designers and explained on the designer pages: [Actions](../designer/actions.md), [Goals](../designer/goals.md) and [Targets](../designer/targets.md). So are the messages about moves and Move Effects, which an action of your own can also cause: [Making an agent move](../designer/movement.md#messages-in-the-log).
