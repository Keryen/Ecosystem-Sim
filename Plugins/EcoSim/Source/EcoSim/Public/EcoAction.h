// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "GameplayTagContainer.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetList.h"
#include "UObject/NameTypes.h"
#include "EcoAction.generated.h"

class IEcoLocomotion;
class UEcoSimSubsystem;
struct FEcoAgentState;

/** What a running action reports when it is started or ticked. */
enum class EEcoActionStatus : uint8
{
	/** Still working; tick it again next frame. */
	Running,

	/** Done; the plan moves to its next action. */
	Succeeded,

	/** Cannot finish; the plan fails. */
	Failed,
};

/** How an action ended, as passed to End. */
enum class EEcoActionEnd : uint8
{
	/** It succeeded. */
	Succeeded,

	/** It failed. */
	Failed,

	/**
	 * It was stopped before finishing: the agent changed goal or plan, or was removed,
	 * or its plan could no longer be done, as when its target no longer exists.
	 */
	Aborted,
};

/** A status and, for a failure, the reason the debugger shows. */
struct ECOSIM_API FEcoActionResult
{
	/** Still working. */
	static FEcoActionResult Running();

	/** Done. */
	static FEcoActionResult Succeeded();

	/** Cannot finish, because of Reason. Reason must not be None, so the debugger can always say why. */
	static FEcoActionResult Failed(const FName Reason);

	/**
	 * Cannot finish on this target, because of Reason, though another may do: for its Failed Target Seconds the agent
	 * tries this one last, after any other target and any other way to its goal.
	 * Only for a cause that lies with the target; for any other, or when unsure, use Failed,
	 * which the agent does not hold against the target. The same as Failed for an action with no target.
	 */
	static FEcoActionResult TargetFailed(const FName Reason);

	/** Running, succeeded or failed. */
	EEcoActionStatus Status = EEcoActionStatus::Running;

	/** Why it failed; None otherwise. */
	FName Reason;

	/** True when the cause of the failure lies with the target, as TargetFailed says. */
	bool bTargetFailed = false;
};

/** What an action may read and change while it runs on one agent. */
struct ECOSIM_API FEcoActionContext
{
	/** The agent running the action. */
	FEcoAgentState& State;

	/** The action's data for this agent, of the type its GetInstanceDataType returns; empty if it needs none. */
	FInstancedStruct& InstanceData;

	/**
	 * The subsystem running the agent, to find or remove agents
	 * (State.Handle names this one); null in world-free tests.
	 */
	UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time now, in seconds. */
	double Now = 0.0;

	/** What moves the agent; null if it has none or it is gone. Valid only during this call: never keep it. */
	IEcoLocomotion* Locomotion = nullptr;

	/**
	 * The target the action works on: the one its plan holds for the action's Target Kinds; a default handle
	 * for an action with none. Find the target through Simulation (FindTarget).
	 * It stays the same while the action runs, unless its AcceptsNewTarget is true:
	 * it can then be another at any Tick, and at End.
	 * It exists whenever Start or Tick is called: once it is gone, the plan ends instead, and End may find nothing.
	 * An action that uses up its target before its job is done returns Running: it is then aborted before its next
	 * call, and the agent goes for another target with its goal not held back.
	 */
	FEcoTargetHandle TargetHandle;

	/** The instance data as its type; the action must have declared that type. */
	template <typename T>
	T& GetInstanceData() const
	{
		return InstanceData.GetMutable<T>();
	}
};

/** What an action may read to say what it costs now. It must change nothing: the agent is only planning. */
struct ECOSIM_API FEcoActionCostContext
{
	/**
	 * The agent planning. The target selections of the kinds that no goal has needed yet at this re-score
	 * read NotLookedFor, and their arrival facts are false.
	 */
	const FEcoAgentState& State;

	/**
	 * The target chosen for the action's Target Kinds;
	 * a default handle for an action with none. Find it through Simulation.
	 */
	FEcoTargetHandle TargetHandle;

	/** The straight-line distance from the agent to that target, in centimetres; 0 with no target. */
	double TargetDistance = 0.0;

	/** The subsystem running the agent, to find the target (FindTarget); null in world-free tests. */
	const UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time now, in seconds. */
	double Now = 0.0;
};

/** What an action may read to say how good a target is. It must change nothing, and add or remove no targets. */
struct ECOSIM_API FEcoTargetPriorityContext
{
	/**
	 * The agent choosing. Its target selections and arrival facts are being renewed: at a goal re-score,
	 * those of a set of target kinds not looked for yet read NotLookedFor and false.
	 */
	const FEcoAgentState& State;

	/**
	 * The target to rank, one of the action's Target Kinds: one within the agent's Sense Range,
	 * or the one its plan holds, which can be farther by now.
	 */
	const FEcoTarget& Target;

	/** That target's handle. */
	FEcoTargetHandle TargetHandle;

	/** The straight-line distance from the agent to the target, in centimetres. */
	double Distance = 0.0;

	/** The subsystem running the agent; null in world-free tests. */
	const UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time now, in seconds. */
	double Now = 0.0;
};

/**
 * Something an agent can do. Stateless: one action struct serves every agent of a species, so its methods are
 * const and anything that changes while it runs lives in its instance data. The planner sees its facts and cost; the
 * executor calls Start once, Tick every frame while it reports Running, and End once however it ends while the world
 * runs. End is not guaranteed when the world ends, and a direct FEcoAgentStore::Remove never calls it. Hidden from the
 * editor's struct pickers, since on its own it does nothing; the actions derived from it are offered.
 */
USTRUCT(meta = (Hidden))
struct ECOSIM_API FEcoAction
{
	GENERATED_BODY()

	virtual ~FEcoAction() = default;

	/** Type of the data this action keeps per agent while it runs, or nullptr if it needs none. */
	virtual const UScriptStruct* GetInstanceDataType() const;

	/**
	 * Whether this action type cannot work without a target; false unless overridden. The log then warns
	 * about one with no Target Kinds when its agent is added, as it would never get a target.
	 */
	virtual bool NeedsTarget() const;

	/**
	 * Whether this action takes the agent to its target; false unless overridden. The planner counts that it ends
	 * with the agent at the target chosen for its Target Kinds, and no longer at any other. It must go to the target's
	 * Location, not to its actor.
	 */
	virtual bool GoesToTarget() const;

	/**
	 * Whether this action works on its target from wherever the agent stands; false unless overridden. Any other
	 * action with Target Kinds is done at its target, so the planner puts an action that goes there before it.
	 * Not asked of an action that goes to its target.
	 */
	virtual bool WorksFromAfar() const;

	/**
	 * A fact that is true while the agent stands at the target chosen for this action's Target Kinds; none unless
	 * overridden. The planner counts it among the action's true effects, and each selection sets it again.
	 * The action needs Target Kinds, or no selection sets it, and must go to the target's Location, not to its actor.
	 */
	virtual FGameplayTag GetArrivalFact() const;

	/**
	 * What this action adds to its Cost now; 0 unless overridden. Never below 0: a lower one counts as 0 and raises an
	 * ensure. Asked at a goal re-score that is about to plan a goal this action can serve, whether or not a search
	 * follows, so keep it cheap. Also asked there for the goal whose plan is kept, while the agent could leave that
	 * plan for a cheaper one: an action the plan uses is then asked about the target the plan holds,
	 * so the answer must fall as the action gets nearer its end.
	 * The answer serves every goal, so it cannot depend on the goal or on the plan's other actions.
	 * Not asked while the action is left out for lack of a target, nor when its Cost is 0 or less,
	 * which no extra cost makes usable.
	 */
	virtual float GetExtraCost(const FEcoActionCostContext& Context) const;

	/**
	 * How good a target is for this action; the agent chooses the target with the highest priority it can reach.
	 * 1 unless overridden, which leaves the choice to others: the priorities of every action with the same Target Kinds
	 * are multiplied, as one target serves them all, and equal ones go to the nearest. Only the ratio between two
	 * targets matters. At 0 a target comes last, but is still chosen when no other can be reached. Targets that failed
	 * recently (FEcoActionResult::TargetFailed) come after all others, ranked among themselves the same way.
	 * Never below 0: a lower one counts as 0 and raises an ensure.
	 * Asked for every target of the kinds within Sense Range, at a goal re-score that looks for them and at each update
	 * while the locomotion cannot tell what it can reach, so keep it cheap. Asked again about the target the agent
	 * is going to, at any distance, before it changes to another. Not asked when the action's Cost is 0 or less.
	 */
	virtual float GetTargetPriority(const FEcoTargetPriorityContext& Context) const;

	/**
	 * Whether this action can change to a better target of its kinds after its plan was made; false unless overridden.
	 * Suits an action that goes to its target, not one that uses it. The target changes at a goal re-score:
	 * before the action starts, to the one just chosen; while it runs, only to one better by more than
	 * the goal's Target Inertia, or when the current one is out of reach. One that failed recently
	 * (FEcoActionResult::TargetFailed) is worse than any that did not.
	 * The action must read Context.TargetHandle at each Tick instead of keeping it.
	 * Only the first action of a plan with the same Target Kinds decides, so a target the agent went to stays.
	 * An action that returns true can also end early, as aborted, at a goal re-score: when a later action of its plan
	 * can no longer be done, or for a clearly cheaper plan for the same goal (the goal's Cheaper Plan Margin).
	 */
	virtual bool AcceptsNewTarget() const;

	/** Called once when the action begins. Return Running to be ticked, or finish at once. */
	virtual FEcoActionResult Start(FEcoActionContext& Context) const;

	/** Called every frame while the action reports Running. The base action succeeds on its first tick. */
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const;

	/**
	 * Called once when the action ends, however it ends while the world runs:
	 * release anything it claimed here. Not guaranteed when the world ends,
	 * nor called after a direct FEcoAgentStore::Remove (EcoAgentUpdate::Remove calls it).
	 */
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const;

	/** Name shown in the debugger, for telling apart two actions of the same type. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Action")
	FName Label;

	/**
	 * Facts that must be true when this action starts. Once it runs, they can change.
	 * If one is also in Preconditions False, the planner never uses the action.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (Categories = "Fact"))
	FGameplayTagContainer PreconditionsTrue;

	/**
	 * Facts that must be false when this action starts. Once it runs, they can change.
	 * If one is also in Preconditions True, the planner never uses the action.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (Categories = "Fact"))
	FGameplayTagContainer PreconditionsFalse;

	/**
	 * Facts this action makes true when it succeeds. If one is a need's satisfied fact, the action must bring that need
	 * below its Satisfied Threshold, or it counts as failed.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (Categories = "Fact"))
	FGameplayTagContainer EffectsTrue;

	/** Facts this action makes false when it succeeds. A fact also in Effects True ends up true. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (Categories = "Fact"))
	FGameplayTagContainer EffectsFalse;

	/**
	 * How costly the planner considers this action; it prefers the cheapest plan. Must be above 0.
	 * Some action types add to it depending on the situation.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (ClampMin = "0.01"))
	float Cost = 1.f;

	/**
	 * The kinds of target this action works on, tags under Target; empty for an action with no target.
	 * When the agent is about to plan a goal this action can serve, it chooses a target whose kind is one of these
	 * or under one of them, within its Sense Range, that it can reach: the nearest, unless an action with these kinds
	 * ranks targets otherwise. Target itself matches every kind.
	 * While no target is chosen, the planner leaves this action out.
	 * The action is done at that target, so the agent needs a Move To Target with the same set to get there.
	 * A target is chosen for each different set, so actions that must work on the same target name the same set.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Target", meta = (Categories = "Target"))
	FGameplayTagContainer TargetKinds;
};
