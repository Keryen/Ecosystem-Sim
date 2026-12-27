// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/Array.h"
#include "Containers/ArrayView.h"
#include "EcoPlanCheck.h"
#include "EcoPlanTypes.h"
#include "Math/NumericLimits.h"
#include "Misc/Optional.h"
#include "Targets/EcoTargetList.h"
#include "UObject/NameTypes.h"
#include "UObject/ObjectMacros.h"
#include "EcoGoalSelection.generated.h"

struct FEcoAgentState;
struct FEcoGoalDefinition;
struct FEcoGoalMeans;
struct FEcoNeedDefinition;

/** How an agent chooses between its goals. */
USTRUCT()
struct ECOSIM_API FEcoGoalSelectionSettings
{
	GENERATED_BODY()

	/**
	 * How much the agent favours the goal it is already pursuing. That goal's score is multiplied by this,
	 * so another goal must beat it clearly. 1 means no favour, and higher values make the agent stick to what it does.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "1"))
	float CurrentGoalInertia = 1.25f;

	/**
	 * How close to the best score another goal must be to tie with it,
	 * as a share of that score, from 0 to 1. 0 always takes the best score.
	 * An agent about to follow a new plan plans every goal that ties and follows the plan that costs least,
	 * so the Costs of actions that serve different goals matter against each other.
	 * A tie never ends a plan by itself: only a goal that scores above the current one does.
	 * Keep it below 1 - 1 / Current Goal Inertia, or the agent can leave the goal it chose at the next re-score.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", ClampMax = "1"))
	float NearTieMargin = 0.1f;

	/**
	 * How much a goal is held back right after an action of its plan failed, from 0 to 1. Its score is multiplied
	 * by this, then recovers over Discouragement Seconds. 0 blocks the goal at first, and 1 does not hold it back.
	 * A goal that the planner found no way to reach has not failed, so it is not held back.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", ClampMax = "1"))
	float FailureDiscouragement = 0.1f;

	/**
	 * How long a goal takes to recover fully after a failure, in seconds of simulation time.
	 * Until then, it cannot interrupt what the agent is doing, nor be the next one tried
	 * when another goal fails, unless Failure Discouragement is 1. 0 never holds a goal back.
	 * A failure does not hold the goal back while the goal has another way to try,
	 * or another target if the failure was because of one.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", Units = "Seconds"))
	float DiscouragementSeconds = 30.f;

	/**
	 * How often the agent scores its goals again, in seconds of simulation time.
	 * At least 0.05. Lower values react faster but cost more.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0.05", Units = "Seconds"))
	float EvaluationSeconds = 0.5f;
};

/** An agent's last failed plan. */
struct ECOSIM_API FEcoPlanFailure
{
	/** The goal of the plan, as an index in the agent's goals; INDEX_NONE if no plan has failed. */
	int32 Goal = INDEX_NONE;

	/** The action that failed, as an index in the agent's actions; INDEX_NONE if no plan has failed. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why it failed, as the action reported it. */
	FName Reason;

	/** Simulation time of the failure. */
	double Time = 0.0;

	/** The target the action blamed (FEcoActionResult::TargetFailed); a default handle if none. */
	FEcoTargetHandle BlamedTargetHandle;
};

/**
 * The last plan of an agent that was stopped because one of its actions could no longer be done.
 * Either LostTargetAction or UnmetFact says why.
 */
struct ECOSIM_API FEcoStoppedPlan
{
	/** The goal of the plan, as an index in the agent's goals; INDEX_NONE if no plan has been stopped. */
	int32 Goal = INDEX_NONE;

	/** The action the plan was on, running or about to start, as an index in the agent's actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** The action, that one or a later one, whose target no longer exists; INDEX_NONE if that is not the reason. */
	FEcoActionIndex LostTargetAction = INDEX_NONE;

	/** The fact without the value an action needs, and which action needs it; unset if that is not the reason. */
	TOptional<FEcoUnmetFact> UnmetFact;

	/** Simulation time when the plan was stopped. */
	double Time = 0.0;
};

/** What an agent remembers about its goals between re-scores. Every Goal below is an index in the agent's goals. */
struct ECOSIM_API FEcoGoalMemory
{
	/** Records that Goal failed at Now. Replaces its earlier failure. */
	void RecordFailure(const int32 Goal, const double Now);

	/** Stops holding Goal's last failure against it. It still waits to retry, unless EndFailureRow is called too. */
	void LiftDiscouragement(const int32 Goal);

	/**
	 * Ends Goal's row of failures: the goal can be planned again at once,
	 * and its next failure starts a new row. Does nothing while the goal is discouraged.
	 */
	void EndFailureRow(const int32 Goal);

	/**
	 * Returns the seconds from the first failure of Goal's row to Now.
	 * The row is its last failure and the lifted ones before it. 0 if the goal never failed or its row was ended.
	 */
	double GetSecondsFailing(const int32 Goal, const double Now) const;

	/**
	 * Returns Goal's discouragement at Now, a factor of its score: Settings.FailureDiscouragement right
	 * after a failure, then rising in a straight line to 1. It is 1 once the failure is lifted.
	 */
	float GetDiscouragement(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * True while Goal's discouragement is below 1: it failed less than Settings.DiscouragementSeconds ago,
	 * the failure was not lifted and Settings.FailureDiscouragement is not 1.
	 */
	bool IsDiscouraged(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * True if Goal failed less than one re-score interval ago, unless EndFailureRow was called since.
	 * The goal is not planned again until then, so one that fails at once is not retried every frame.
	 */
	bool IsWaitingToRetry(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * Records that a search for Goal found no plan and ended with Status, which cannot be Found.
	 * The other parameters are what the search was given, as in FEcoPlanRequest.
	 */
	void RecordNoPlan(const int32 Goal, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs,
		const EEcoPlanSearchStatus Status);

	/**
	 * Returns how Goal's last search without a plan ended,
	 * if a new search could not find a plan either; unset otherwise.
	 * That is so while the facts and the left-out actions are the same. After a search that ran out of nodes,
	 * the costs must be the same too, as other costs might let it reach a plan.
	 * Only the facts and actions in Means are compared, as a plan for Goal can use no others. The others can
	 * still change how soon a search finds a plan, so one that ran out of nodes might have ended differently.
	 */
	TOptional<EEcoPlanSearchStatus> FindNoPlan(const int32 Goal, const FEcoGoalMeans& Means, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs) const;

	/** The goal the agent is pursuing, which gets the inertia; INDEX_NONE if none. */
	int32 CurrentGoal = INDEX_NONE;

	/** The agent's last failed plan. A goal for which no plan was found is not recorded here. */
	FEcoPlanFailure LastPlanFailure;

	/**
	 * The agent's last stopped plan. It is no failure: it neither discourages the goal nor replaces LastPlanFailure.
	 */
	FEcoStoppedPlan LastStoppedPlan;

private:
	/** Time of a goal that never failed: so long ago that its discouragement is 1. */
	static constexpr double NeverFailed = TNumericLimits<double>::Lowest();

	/** The last failure of a goal. */
	struct FGoalFailure
	{
		/** Simulation time of the failure. */
		double Time = NeverFailed;

		/** Simulation time of the first failure of its row: this one, or the first of the lifted ones before it. */
		double RowStart = NeverFailed;

		/** False once the failure has been lifted. */
		bool bDiscourages = true;
	};

	/** The last failure of each goal, by goal index. Only as long as the highest index that has failed. */
	TArray<FGoalFailure> LastFailures;

	/** The last search for a goal that found no plan: what it was given and how it ended. */
	struct FNoPlanSearch
	{
		/** The facts the agent believed. */
		FEcoWorldState Facts;

		/** The actions left out of the search. */
		TArray<bool> LeftOutActions;

		/** The cost of each action, if the search ran out of nodes. Empty otherwise, as costs do not matter then. */
		TArray<float> Costs;

		/** Any status but Found. Unset if no search for the goal has ended without a plan. */
		TOptional<EEcoPlanSearchStatus> Status;
	};

	/** The last search without a plan of each goal, by goal index. Only as long as the highest index that has one. */
	TArray<FNoPlanSearch> NoPlanSearches;
};

/** Why a re-score did not search for a plan for a goal. */
enum class EEcoGoalSkip : uint8
{
	/**
	 * Not skipped: a plan was searched for, or it is the goal of the running plan,
	 * which is not searched again, or planning did not get to the goal.
	 * Planning does not get to a goal that scores 0. Once a better goal has a plan,
	 * it does not get either to one that does not tie with it, or that ranks below the goal of the running plan.
	 */
	None,

	/** Nothing its last search without a plan depended on has changed (FindNoPlan). PlanStatus repeats that result. */
	NothingChanged,

	/** It failed less than one re-score interval ago (FEcoGoalMemory::IsWaitingToRetry). */
	WaitingToRetry,

	/** It failed recently, so it cannot replace the plan the agent follows, or one that has just failed. */
	HeldBackWhileBusy,
};

/** The score of one goal and the factors it comes from. */
struct ECOSIM_API FEcoGoalScore
{
	/** The goal, as an index in the agent's goals. */
	int32 Goal = INDEX_NONE;

	/**
	 * How urgent the goal is, from 0 to 1; 1 for a goal with no need.
	 * For the goal of the running plan, it is at least FEcoRunningPlan::HeldUrgency.
	 */
	float Urgency = 0.f;

	/** The goal's weight. */
	float Weight = 0.f;

	/** CurrentGoalInertia for the goal the agent is pursuing, 1 for the others. */
	float Inertia = 1.f;

	/** The factor from a recent failure, from 0 to 1 (FEcoGoalMemory::GetDiscouragement). */
	float Discouragement = 1.f;

	/** Urgency × Weight × Inertia × Discouragement, or 0 when the goal is met. */
	float Score = 0.f;

	/** True if the goal requires at least one fact and all of them hold, so nothing is left to do and it scores 0. */
	bool bIsMet = false;

	/** True if Urgency is the one the running plan holds, because the need's own is lower. */
	bool bIsUrgencyHeld = false;

	/** How the search for a plan ended at this re-score, or the last one if Skip is NothingChanged; unset otherwise. */
	TOptional<EEcoPlanSearchStatus> PlanStatus;

	/** Why no plan was searched for at this re-score. */
	EEcoGoalSkip Skip = EEcoGoalSkip::None;
};

/** The score of every goal at one re-score. */
struct ECOSIM_API FEcoGoalEvaluation
{
	/** One entry per goal, best first, the order in which goals are planned. Equal scores keep the goals' order. */
	TArray<FEcoGoalScore> Ranked;
};

namespace EcoGoals
{
	/**
	 * Scores every goal of an agent at Now and ranks them in OutEvaluation,
	 * best first. The same input always gives the same ranking.
	 * Reuses OutEvaluation's memory, so scoring the same agent again allocates nothing.
	 */
	ECOSIM_API void Evaluate(const TConstArrayView<FEcoGoalDefinition> Goals, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions,
		const FEcoAgentState& State, const FEcoGoalMemory& Memory, const FEcoGoalSelectionSettings& Settings, const double Now,
		FEcoGoalEvaluation& OutEvaluation);

	/** Returns the best goal that scores above 0, or INDEX_NONE if none does. */
	ECOSIM_API int32 ChooseGoal(const FEcoGoalEvaluation& Evaluation);

	/** True if the agent's re-score is due at Now. */
	ECOSIM_API bool IsDue(const FEcoAgentState& State, const double Now);

	/**
	 * If the agent's re-score is due at Now, scores its goals, keeps the result,
	 * pursues the best goal and schedules the next re-score one interval later. Returns true if it re-scored.
	 */
	ECOSIM_API bool UpdateIfDue(FEcoAgentState& State, const double Now);

	/** Makes the agent's re-score due at Now, so the next UpdateIfDue does it. */
	ECOSIM_API void RequestEvaluation(FEcoAgentState& State, const double Now);

	/**
	 * Returns the delay before a new agent's first re-score, shorter than Interval,
	 * so that agents added together re-score at different moments.
	 * Slot is the agent's slot in the store. Consecutive slots get very different delays.
	 */
	ECOSIM_API double GetFirstEvaluationDelay(const int32 Slot, const float Interval);
}
