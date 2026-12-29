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

/** What an action reports each time it is started or ticked. */
enum class EEcoActionStatus : uint8
{
	/** Still working, so it is ticked again next frame. */
	Running,

	/** Done, so the plan moves to its next action. */
	Succeeded,

	/** Cannot finish, so the plan fails. */
	Failed,

	/** Something outside the action ended it, so the plan stops, which is not a failure. */
	Interrupted,
};

/** How an action ended, as End is told. */
enum class EEcoActionEnd : uint8
{
	/** It succeeded. */
	Succeeded,

	/** It failed. */
	Failed,

	/**
	 * It was stopped before finishing: it was interrupted, the agent changed plan or was removed,
	 * its goal was met another way, or the plan could no longer be done.
	 */
	Aborted,
};

/** The result of starting or ticking an action, with the reason if it failed or was interrupted. */
struct ECOSIM_API FEcoActionResult
{
	/** Still working. */
	static FEcoActionResult Running();

	/** Done. */
	static FEcoActionResult Succeeded();

	/**
	 * Cannot finish, because of Reason, which must not be None.
	 * Until the action succeeds, or the agent's Failure Memory Seconds have passed,
	 * the agent uses it only if every other way to a goal also uses something that failed.
	 */
	static FEcoActionResult Failed(const FName Reason);

	/**
	 * Cannot finish on this target, because of Reason, but another target may do.
	 * For its Failure Memory Seconds, the agent tries this target last,
	 * after any other target and any other way to its goal.
	 * Use it only for a cause that lies with the target. For any other, or when unsure, use Failed,
	 * which is held against the action. For an action with no target, it is the same as Failed.
	 */
	static FEcoActionResult TargetFailed(const FName Reason);

	/**
	 * Something outside the action ended it, because of Reason, which must not be None.
	 * The plan stops, which is not a failure, and the agent plans again in the same update.
	 * It can start this action again at once, so use it only for a cause that does not last.
	 */
	static FEcoActionResult Interrupted(const FName Reason);

	/** Whether the action is running, or how it finished. */
	EEcoActionStatus Status = EEcoActionStatus::Running;

	/** Why it failed or was interrupted; None otherwise. */
	FName Reason;

	/** True if the cause of the failure lies with the target, as TargetFailed says. */
	bool bTargetFailed = false;
};

/** What an action can read and change while it runs on one agent. */
struct ECOSIM_API FEcoActionContext
{
	/** The agent running the action. */
	FEcoAgentState& State;

	/** The action's data for this agent, of the type GetInstanceDataType returns; empty if it needs none. */
	FInstancedStruct& InstanceData;

	/** The subsystem running the agent, where State.Handle names it. Null in tests without a world. */
	UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time in seconds. */
	double Now = 0.0;

	/** What moves the agent; null if it has none or it is gone. Valid only during this call, so never keep it. */
	IEcoLocomotion* Locomotion = nullptr;

	/**
	 * The target the action works on, which its plan holds for the action's Target Kinds.
	 * A default handle for an action with none. Find the target with Simulation's FindTarget.
	 * It stays the same while the action runs, unless AcceptsNewTarget is true:
	 * then it can be another one at any Tick, and at End.
	 * The target exists whenever Start or Tick is called.
	 * Once it is gone the plan ends instead, so End may find nothing.
	 * An action that uses up its target before its job is done returns Running:
	 * it is then aborted before its next call, and the agent goes for another target without its goal being held back.
	 */
	FEcoTargetHandle TargetHandle;

	/** Returns the instance data as T, which must be the type the action declared. */
	template <typename T>
	T& GetInstanceData() const
	{
		return InstanceData.GetMutable<T>();
	}
};

/** What an action can read to say what it costs now. It must change nothing, as the agent is only planning. */
struct ECOSIM_API FEcoActionCostContext
{
	/**
	 * The agent that is planning. The kinds of target that no goal has needed yet at this
	 * re-score read NotLookedFor in its TargetSelections, and their arrival facts are false.
	 */
	const FEcoAgentState& State;

	/** The target chosen for the action's Target Kinds; a default handle for an action with none. */
	FEcoTargetHandle TargetHandle;

	/** Straight-line distance from the agent to that target, in centimetres; 0 with no target. */
	double TargetDistance = 0.0;

	/** The subsystem running the agent, to find the target. Null in tests without a world. */
	const UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time in seconds. */
	double Now = 0.0;
};

/** What an action can read to say how good a target is. It must change nothing, nor add or remove targets. */
struct ECOSIM_API FEcoTargetPriorityContext
{
	/**
	 * The agent that is choosing. The kinds of target not looked for yet at this re-score
	 * read NotLookedFor in its TargetSelections, and their arrival facts are false.
	 */
	const FEcoAgentState& State;

	/**
	 * The target to rank, of one of the action's Target Kinds. It is within the agent's Sense Range,
	 * except that the target its plan already holds can be farther.
	 */
	const FEcoTarget& Target;

	/** The handle of Target. */
	FEcoTargetHandle TargetHandle;

	/** Straight-line distance from the agent to the target, in centimetres. */
	double Distance = 0.0;

	/** The subsystem running the agent. Null in tests without a world. */
	const UEcoSimSubsystem* Simulation = nullptr;

	/** Simulation time in seconds. */
	double Now = 0.0;
};

/**
 * Something an agent can do. One action serves every agent that has it in its list,
 * so it keeps no state: its methods are const, and what changes while it runs is in its instance data.
 * The planner reads its facts and its cost. When a plan reaches the action, Start is called once,
 * Tick every frame while it reports Running, and End once, however it ended.
 * End may not be called when the world ends, and is not called by a direct FEcoAgentStore::Remove.
 * Hidden from the editor's struct pickers, as it does nothing on its own. They offer the actions derived from it.
 */
USTRUCT(meta = (Hidden))
struct ECOSIM_API FEcoAction
{
	GENERATED_BODY()

	virtual ~FEcoAction() = default;

	/** Returns the type of the data the action keeps per agent while it runs, or nullptr if it needs none. */
	virtual const UScriptStruct* GetInstanceDataType() const;

	/**
	 * True if this type of action cannot work without a target; false by default.
	 * If it has no Target Kinds, the log warns when its agent is added, as it would never get a target.
	 */
	virtual bool NeedsTarget() const;

	/**
	 * True if this action takes the agent to its target; false by default.
	 * It must go to the target's Location, not to its actor.
	 * The planner then counts that the action ends with the agent at that target, and no longer at any other.
	 */
	virtual bool GoesToTarget() const;

	/**
	 * True if this action works on its target from wherever the agent stands;
	 * false by default. Not asked of an action that goes to its target.
	 * Any other action with Target Kinds is done at its target,
	 * so the planner puts an action that goes there before it.
	 */
	virtual bool WorksFromAfar() const;

	/**
	 * Returns what this action adds to its Cost in the current situation;
	 * 0 by default. A value below 0 counts as 0 and raises an ensure.
	 * Asked at goal re-scores, before planning a goal this action can serve, so keep it cheap.
	 * The answer serves every goal, so it cannot depend on the goal or on the plan's other actions.
	 * Also asked while the agent could leave its plan for a cheaper one.
	 * An action of that plan gets the target the plan holds, so the answer must fall as the action gets nearer its end.
	 * Not asked while the action lacks the target it needs,
	 * or if its Cost is 0 or less, as the planner cannot use it then.
	 */
	virtual float GetExtraCost(const FEcoActionCostContext& Context) const;

	/**
	 * Returns how good a target is for this action; 1 by default. A value below 0 counts as 0 and raises an ensure.
	 * The agent chooses the target with the highest priority that it can reach,
	 * and the nearest if several are equal. Only the ratio between two priorities matters.
	 * At 0 a target comes last, but is still chosen if no other can be reached.
	 * Actions with the same Target Kinds share one target, so their priorities for it are multiplied. Targets that
	 * failed recently (FEcoActionResult::TargetFailed) come after all others, ranked among themselves the same way.
	 * Asked for every target of these kinds within Sense Range, at goal re-scores
	 * and at every update while the locomotion cannot tell what it can reach, so keep it cheap.
	 * Also asked for the target the agent is going to, at any distance,
	 * before it changes to another. Not asked if the action's Cost is 0 or less.
	 */
	virtual float GetTargetPriority(const FEcoTargetPriorityContext& Context) const;

	/**
	 * True if this action can change to another target of its kinds after its plan was made; false by default.
	 * Meant for actions that go to their target.
	 * They must read Context.TargetHandle at each Tick instead of keeping it.
	 * The target changes at a goal re-score. Before the action starts, it becomes the one just chosen.
	 * While the action runs, it changes only to one better by more than the goal's Target Inertia,
	 * or if the current one is out of reach. A target that failed recently is worse than any that did not.
	 * Only the first action of a plan with these Target Kinds is asked,
	 * so the later ones keep the target the agent went to.
	 * If true, a re-score can also abort the action early: when a later action of its plan can no longer be done,
	 * or for another plan for the same goal that is clearly cheaper (the goal's Cheaper Plan Margin)
	 * or that uses nothing that failed recently.
	 */
	virtual bool AcceptsNewTarget() const;

	/** Called once when the action begins. Return Running to be ticked, or finish at once. */
	virtual FEcoActionResult Start(FEcoActionContext& Context) const;

	/** Called every frame while the action reports Running. The base version succeeds on its first tick. */
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const;

	/**
	 * Called once when the action ends, however it ended. Release here anything the action took.
	 * It may not be called when the world ends,
	 * and is not called by a direct FEcoAgentStore::Remove. UEcoSimSubsystem::RemoveAgent does call it.
	 */
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const;

	/** Name shown in the debugger, to tell apart two actions of the same type. */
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
	 * How costly this action is for the planner, which prefers the cheapest plan, also between goals
	 * that tie (see Near Tie Margin). Must be above 0. Some types of action add to it depending on the situation.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Planning", meta = (ClampMin = "0.01"))
	float Cost = 1.f;

	/**
	 * The kinds of target this action works on, as tags under Target. Leave it empty if the action needs no target.
	 * Before planning a goal this action can serve, the agent chooses a target of one of these kinds,
	 * or of a kind under one of them, that is within its Sense Range and that it can reach. It takes the nearest,
	 * unless an action with these kinds ranks targets in another way. The tag Target itself matches every kind.
	 * While no target is chosen, the planner does not use this action.
	 * The action is done at its target, so the agent also needs a Move To Target with the same kinds to get there.
	 * Only the types of action that go to their target, or work on it from afar, do not need one.
	 * One target is chosen for each different set of kinds,
	 * so give the same set to actions that must work on the same target.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Target", meta = (Categories = "Target"))
	FGameplayTagContainer TargetKinds;
};
