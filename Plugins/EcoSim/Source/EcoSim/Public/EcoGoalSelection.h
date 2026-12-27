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

/** How a species chooses between its goals. */
USTRUCT()
struct ECOSIM_API FEcoGoalSelectionSettings
{
	GENERATED_BODY()

	/**
	 * How much the goal an agent is already pursuing is favoured:
	 * its score is multiplied by this, so a rival must beat it clearly before the agent switches.
	 * 1 means no favour; higher values make agents stick to what they do.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "1"))
	float CurrentGoalInertia = 1.25f;

	/**
	 * How close to the best score another goal must come to count as tied with it, as a share of that score, 0 to 1.
	 * An agent about to follow a new plan plans each tied goal and follows the plan that costs least in all,
	 * so the Costs of actions that serve different goals matter against each other. 0 always takes the best score.
	 * A tie never ends a plan by itself: only a goal that scores above the current one does.
	 * Keep it below 1 - 1 / Current Goal Inertia, or the agent can leave the goal it chose at the next re-score.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", ClampMax = "1"))
	float NearTieMargin = 0.1f;

	/**
	 * How much a goal is held back right after an action of its plan failed: its score is multiplied by this,
	 * then recovers over Discouragement Seconds. 0 blocks the goal at first; 1 does not hold it back.
	 * A goal the planner found no way to reach is not a failure and is not held back.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", ClampMax = "1"))
	float FailureDiscouragement = 0.1f;

	/**
	 * Seconds of simulation time for a goal to recover fully after a failure; until then, unless Failure Discouragement
	 * is 1, it cannot interrupt what the agent is doing, nor be the next one tried when another goal fails.
	 * 0 means failures are not held against the goal.
	 * Nor is one while the goal has another way to try, or another target after a failure because of one;
	 * for at most Failure Memory Seconds in a row.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0", Units = "Seconds"))
	float DiscouragementSeconds = 30.f;

	/**
	 * How often the agent re-scores its goals, in seconds of simulation time. Shorter reacts faster but costs more.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Goal Selection", meta = (ClampMin = "0.05", Units = "Seconds"))
	float EvaluationSeconds = 0.5f;
};

/** An agent's last failed plan, kept for the debugger until the next plan fails. */
struct ECOSIM_API FEcoPlanFailure
{
	/** The goal the plan served, as an index into the species' goals; INDEX_NONE until a plan fails. */
	int32 Goal = INDEX_NONE;

	/** The action that failed, as an index into the species' actions; INDEX_NONE until a plan fails. */
	FEcoActionIndex Action = INDEX_NONE;

	/** Why it failed, as the action reported it. */
	FName Reason;

	/** Simulation time of the failure. */
	double Time = 0.0;

	/** The target the action blamed for it (FEcoActionResult::TargetFailed); a default handle for none. */
	FEcoTargetHandle BlamedTargetHandle;
};

/**
 * The last time an agent's plan ended because one of its steps could no longer be done, kept for the debugger.
 * Either LostTargetAction or UnmetFact says why.
 */
struct ECOSIM_API FEcoStoppedPlan
{
	/** The goal the plan served, as an index into the species' goals; INDEX_NONE until a plan is stopped. */
	int32 Goal = INDEX_NONE;

	/** The action the plan was on, running or about to start, as an index into the species' actions. */
	FEcoActionIndex Action = INDEX_NONE;

	/** The action, that one or a later one, whose target no longer exists; INDEX_NONE if no target is the reason. */
	FEcoActionIndex LostTargetAction = INDEX_NONE;

	/** The fact that is not as an action still to start needs it, and which action; unset if no fact is the reason. */
	TOptional<FEcoUnmetFact> UnmetFact;

	/** Simulation time when the plan ended. */
	double Time = 0.0;
};

/** What one agent remembers about its goals between evaluations. */
struct ECOSIM_API FEcoGoalMemory
{
	/** Notes that Goal (an index into the species' goals) failed at Now; a later failure replaces an earlier one. */
	void RecordFailure(const int32 Goal, const double Now);

	/** Stops holding Goal's latest failure against it. It still waits to retry, unless LiftRetryWait is called too. */
	void LiftDiscouragement(const int32 Goal);

	/** Lets Goal be planned again at once after its latest failure; the next failure makes it wait again. */
	void LiftRetryWait(const int32 Goal);

	/** Ends Goal's row of lifted failures, so its next failure starts a new one; a discouragement it has stays. */
	void EndFailureRow(const int32 Goal);

	/**
	 * Seconds from the first to Now of Goal's failures in a row, its latest one and the lifted ones before it;
	 * 0 for a goal that never failed or whose row was ended.
	 */
	double GetSecondsFailing(const int32 Goal, const double Now) const;

	/**
	 * Goal's discouragement at Now: Settings.FailureDiscouragement
	 * right after a failure, rising in a straight line back to 1; 1 once lifted.
	 */
	float GetDiscouragement(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * True while Goal's discouragement is below 1: it failed less
	 * than Settings.DiscouragementSeconds before Now, unless it was lifted or Settings.FailureDiscouragement is 1.
	 */
	bool IsDiscouraged(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * True while Goal failed less than one re-score interval before Now, unless LiftRetryWait was called since: it is
	 * not planned again until the next regular re-score, so a goal that keeps failing at once cannot be retried every frame.
	 */
	bool IsWaitingToRetry(const int32 Goal, const double Now, const FEcoGoalSelectionSettings& Settings) const;

	/**
	 * Notes that the search for Goal found no plan (Status: any but Found) while the agent
	 * believed Facts, with the actions flagged in LeftOutActions left out, as in FEcoPlanRequest::LeftOutActions.
	 * Costs are the search's, one per action, as in FEcoPlanRequest::Costs.
	 */
	void RecordNoPlan(const int32 Goal, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs,
		const EEcoPlanSearchStatus Status);

	/**
	 * How Goal's last search without a plan ended, if a new one could not find a plan either; unset otherwise.
	 * That is so while the agent believes the same Facts and leaves out the same actions and, after a search that
	 * ran out of nodes, while Costs are the same too: other costs might let that one reach a plan.
	 * Only the facts and actions of Means, what a plan for Goal can use, are compared.
	 * No other changes whether there is a plan, only how soon a search finds it,
	 * so one that ran out of nodes might have ended differently.
	 */
	TOptional<EEcoPlanSearchStatus> FindNoPlan(const int32 Goal, const FEcoGoalMeans& Means, const FEcoWorldState& Facts, const TArray<bool>& LeftOutActions, const TConstArrayView<float> Costs) const;

	/** Index of the goal the agent is pursuing, which gets the inertia bonus; INDEX_NONE if none. */
	int32 CurrentGoal = INDEX_NONE;

	/** The agent's last failed plan. Goals that had no plan are not recorded here: their score entries say so. */
	FEcoPlanFailure LastPlanFailure;

	/**
	 * The agent's last plan that could no longer be done. Apart from LastPlanFailure, as it is no failure:
	 * the goal is not discouraged, and the last failure may still explain one that is.
	 */
	FEcoStoppedPlan LastStoppedPlan;

private:
	/** Marks a goal that never failed: so far in the past that the discouragement formula already gives 1. */
	static constexpr double NeverFailed = TNumericLimits<double>::Lowest();

	/** A goal's latest failure. */
	struct FGoalFailure
	{
		/** Simulation time of the failure. */
		double Time = NeverFailed;

		/** Simulation time of the first failure of its row: this one, or the first of the lifted ones before it. */
		double RowStart = NeverFailed;

		/** False once its discouragement was lifted. */
		bool bDiscourages = true;

		/** False once its wait to retry was lifted. */
		bool bMustWait = true;
	};

	/** Each goal's latest failure, by goal index; grows only up to the highest goal that failed. */
	TArray<FGoalFailure> LastFailures;

	/**
	 * A goal's last search that found no plan: what it searched with and how it ended.
	 */
	struct FNoPlanSearch
	{
		/** What the agent believed when the search ran. */
		FEcoWorldState Facts;

		/** The actions left out of the search. */
		TArray<bool> LeftOutActions;

		/**
		 * The cost of each action, when the search ran out of nodes;
		 * empty for the other endings, which no cost changes.
		 */
		TArray<float> Costs;

		/** Any status but Found; unset while the goal never lacked a plan. */
		TOptional<EEcoPlanSearchStatus> Status;
	};

	/** Each goal's last search without a plan, by goal index; grows only up to the highest goal that lacked one. */
	TArray<FNoPlanSearch> NoPlanSearches;
};

/** Why planning passed over a goal at a re-score without searching for it, for the debugger. */
enum class EEcoGoalSkip : uint8
{
	/**
	 * Not skipped: it was searched, or not reached (it scored 0, or a better goal had a plan and this one
	 * does not tie with it or ranks below the running plan's goal), or it is the running plan's goal,
	 * which is never searched.
	 */
	None,

	/**
	 * Its last search found no plan and nothing it depended on has changed (FEcoGoalMemory::FindNoPlan),
	 * so it was not searched again; PlanStatus repeats that result.
	 */
	NothingChanged,

	/** It failed less than one re-score interval ago and its wait was not lifted (FEcoGoalMemory::LiftRetryWait). */
	WaitingToRetry,

	/** It failed recently, so it may not take over from the plan the agent follows, or from one that has just failed. */
	HeldBackWhileBusy,
};

/** One goal's score and the factors behind it, kept so the debugger can show why a goal won or lost. */
struct ECOSIM_API FEcoGoalScore
{
	/** Index into the species' goals. */
	int32 Goal = INDEX_NONE;

	/**
	 * The goal's urgency from its driving need, 0 to 1 (1 for a goal with no need);
	 * for the running plan's goal, at least FEcoRunningPlan::HeldUrgency.
	 */
	float Urgency = 0.f;

	/** The goal's weight. */
	float Weight = 0.f;

	/** The inertia factor: CurrentGoalInertia for the current goal, otherwise 1. */
	float Inertia = 1.f;

	/** The discouragement factor from recent failures, 0 to 1. */
	float Discouragement = 1.f;

	/** Urgency × Weight × Inertia × Discouragement, or 0 when the goal is met. */
	float Score = 0.f;

	/**
	 * True when the goal requires at least one fact and all of them hold: there is nothing left to do, so it scores 0.
	 */
	bool bIsMet = false;

	/** True when Urgency is the running plan's held urgency because the need's own has fallen below it. */
	bool bIsUrgencyHeld = false;

	/**
	 * How planning for the goal ended at this re-score,
	 * or at its last search when Skip is NothingChanged, for the debugger; unset otherwise.
	 */
	TOptional<EEcoPlanSearchStatus> PlanStatus;

	/** Why planning passed over the goal at this re-score without searching, for the debugger. */
	EEcoGoalSkip Skip = EEcoGoalSkip::None;
};

/** Every goal's score, best first: the order in which goals are tried when a plan cannot be found. */
struct ECOSIM_API FEcoGoalEvaluation
{
	/** One entry per goal, highest score first; equal scores keep the goals' order. */
	TArray<FEcoGoalScore> Ranked;
};

namespace EcoGoals
{
	/**
	 * Scores every goal of an agent at Now and ranks them, best first, into OutEvaluation. Deterministic. Reuses
	 * OutEvaluation's memory, so re-scoring the same agent allocates nothing after the first time.
	 */
	ECOSIM_API void Evaluate(const TConstArrayView<FEcoGoalDefinition> Goals, const TConstArrayView<FEcoNeedDefinition> NeedDefinitions,
		const FEcoAgentState& State, const FEcoGoalMemory& Memory, const FEcoGoalSelectionSettings& Settings, const double Now,
		FEcoGoalEvaluation& OutEvaluation);

	/** The best-ranked goal scoring above 0, or INDEX_NONE if none does. */
	ECOSIM_API int32 ChooseGoal(const FEcoGoalEvaluation& Evaluation);

	/** Whether the agent's re-score is due at Now. */
	ECOSIM_API bool IsDue(const FEcoAgentState& State, const double Now);

	/**
	 * If the agent's re-score is due at Now: scores its goals, keeps the evaluation, pursues the chosen goal and
	 * schedules the next re-score one interval later. Returns whether it re-scored.
	 */
	ECOSIM_API bool UpdateIfDue(FEcoAgentState& State, const double Now);

	/** Makes the agent's re-score due at Now, so the next UpdateIfDue re-scores it, for when its plan ends. */
	ECOSIM_API void RequestEvaluation(FEcoAgentState& State, const double Now);

	/**
	 * Delay before a new agent's first re-score, within one interval, so agents added together re-score at
	 * different moments. Slot is the agent's slot in the store; consecutive slots land far apart.
	 */
	ECOSIM_API double GetFirstEvaluationDelay(const int32 Slot, const float Interval);
}
