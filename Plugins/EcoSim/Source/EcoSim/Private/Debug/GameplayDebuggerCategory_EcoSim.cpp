// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Debug/GameplayDebuggerCategory_EcoSim.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "EcoAgentComponent.h"
#include "EcoSimSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayDebuggerTypes.h"

namespace
{
	/** Prints the actions with their costs, as many per line as fit the screen, since Print never wraps. */
	void PrintActionCosts(FGameplayDebuggerCanvasContext& CanvasContext, const TArray<FEcoActionCostDebugLine>& Actions)
	{
		const float LineWidth = CanvasContext.Canvas.IsValid() ? CanvasContext.Canvas->ClipX - CanvasContext.CursorX : 0.f;
		FString Line;
		for (const FEcoActionCostDebugLine& Action : Actions)
		{
			const FString Entry = FString::Printf(TEXT("  {white}%s  {grey}%s"), *Action.Name, *Action.Cost);
			float Width = 0.f;
			float Height = 0.f;
			CanvasContext.MeasureString(Line + Entry, Width, Height);
			if (!Line.IsEmpty() && Width > LineWidth)
			{
				CanvasContext.Print(Line);
				Line.Reset();
			}

			Line += Entry;
		}

		CanvasContext.Print(Line);
	}
}

FGameplayDebuggerCategory_EcoSim::FGameplayDebuggerCategory_EcoSim()
{
	SetDataPackReplication<FRepData>(&DataPack);
}

TSharedRef<FGameplayDebuggerCategory> FGameplayDebuggerCategory_EcoSim::MakeInstance()
{
	return MakeShareable(new FGameplayDebuggerCategory_EcoSim());
}

void FGameplayDebuggerCategory_EcoSim::FRepData::Serialize(FArchive& Ar)
{
	Ar << ActorName << bIsAgent << Info;
}

void FGameplayDebuggerCategory_EcoSim::CollectData(APlayerController* OwnerPC, AActor* DebugActor)
{
	DataPack = FRepData();
	if (!DebugActor)
	{
		return;
	}

	DataPack.ActorName = DebugActor->GetActorNameOrLabel();

	const UEcoAgentComponent* const AgentComponent = DebugActor->FindComponentByClass<UEcoAgentComponent>();
	const UEcoSimSubsystem* const Simulation = DebugActor->GetWorld()->GetSubsystem<UEcoSimSubsystem>();
	const FEcoAgentState* const State = AgentComponent && Simulation ? Simulation->FindAgent(AgentComponent->GetAgentHandle()) : nullptr;
	if (State)
	{
		DataPack.bIsAgent = true;
		DataPack.Info = EcoDebug::DescribeAgent(*State, Simulation->GetTimeSeconds(), Simulation->GetTargets());
	}
}

void FGameplayDebuggerCategory_EcoSim::DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext)
{
	// The grey text cannot be read over light ground without a shadow.
	// Only while this category draws, as the others draw with the same context after it.
	FFontRenderInfo ShadowedText = CanvasContext.FontRenderInfo;
	ShadowedText.bEnableShadow = true;
	const TGuardValue<FFontRenderInfo> TextGuard(CanvasContext.FontRenderInfo, ShadowedText);

	if (DataPack.ActorName.IsEmpty())
	{
		CanvasContext.Print(TEXT("{grey}Select an agent to see its needs, goals and plan."));
		return;
	}

	if (!DataPack.bIsAgent)
	{
		CanvasContext.Printf(TEXT("{yellow}%s{grey} is not an EcoSim agent (no Eco Agent component, or not playing)."), *DataPack.ActorName);
		return;
	}

	const FEcoAgentDebugInfo& Info = DataPack.Info;
	CanvasContext.Printf(TEXT("Agent: {yellow}%s"), *DataPack.ActorName);

	CanvasContext.Print(TEXT("{white}Needs  {grey}(value, urgency)"));
	for (const FEcoNeedDebugLine& Need : Info.Needs)
	{
		CanvasContext.Printf(TEXT("  {white}%s  {yellow}%.2f{grey}, {yellow}%.2f"), *Need.Name, Need.Value, Need.Urgency);
	}

	CanvasContext.Printf(TEXT("{white}Goals  {grey}(urgency x weight x inertia x discouragement = score; next re-score in %.2f s)"), Info.SecondsToNextEvaluation);
	for (const FEcoGoalDebugLine& Goal : Info.Goals)
	{
		// Green for the goal the agent is pursuing, red for a score of 0, and orange for the others.
		const TCHAR* const Marker = Goal.bIsCurrent ? TEXT("{green}> ") : Goal.Score <= 0.f ? TEXT("{red}  ") : TEXT("{orange}  ");
		const FString Planning = Goal.Planning.IsEmpty() ? FString() : FString::Printf(TEXT("  {grey}(%s)"), *Goal.Planning);
		if (Goal.bIsMet)
		{
			CanvasContext.Printf(TEXT("%s%s  {grey}[%s]  met: every required fact holds = {yellow}0.00%s"), Marker, *Goal.Name, *Goal.NeedName, *Planning);
			continue;
		}

		const TCHAR* const Held = Goal.bIsUrgencyHeld ? TEXT(" (held)") : TEXT("");
		CanvasContext.Printf(TEXT("%s%s  {grey}[%s]  %.2f%s x %.2f x %.2f x %.2f = {yellow}%.2f%s"),
			Marker, *Goal.Name, *Goal.NeedName, Goal.Urgency, Held, Goal.Weight, Goal.Inertia, Goal.Discouragement, Goal.Score, *Planning);
	}

	if (Info.PlanSteps.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Plan  {red}none: %s"), *Info.NoPlanReason);
	}
	else
	{
		CanvasContext.Printf(TEXT("{white}Plan for {green}%s  {grey}(cost %.2f when made)"), *Info.PlanGoal, Info.PlanCost);
		if (!Info.TiedGoals.IsEmpty())
		{
			CanvasContext.Printf(TEXT("  {grey}Won a near tie with: {orange}%s"), *Info.TiedGoals);
		}

		for (int32 Step = 0; Step < Info.PlanSteps.Num(); ++Step)
		{
			// Green for the running action, grey for finished ones, and white for those still to come.
			const TCHAR* const StepMarker = Step == Info.CurrentStep ? TEXT("{green}> ") : Step < Info.CurrentStep ? TEXT("{grey}  ") : TEXT("{white}  ");
			CanvasContext.Printf(TEXT("%s%s  {grey}%s"), StepMarker, *Info.PlanSteps[Step].Name, *Info.PlanSteps[Step].Cost);
		}

		CanvasContext.Printf(TEXT("  {grey}At the last re-score: %s"), *Info.PlanComparison);
		if (!Info.OtherPlan.IsEmpty())
		{
			// On its own line, as a long plan can fill one.
			CanvasContext.Printf(TEXT("    {grey}other way: %s"), *Info.OtherPlan);
		}
	}

	if (!Info.Targets.IsEmpty())
	{
		// While retrying, the sets looked for are selected again at every update, not only at re-scores.
		const TCHAR* const When = Info.bRetryingSelection ? TEXT("those looked for are selected again at each update, as the locomotion cannot tell") : TEXT("chosen at the last re-score");
		CanvasContext.Printf(TEXT("{white}Targets  {grey}(sense range %.1f m; %s)"), Info.SenseRange / 100.f, When);
		for (const FEcoTargetDebugLine& Target : Info.Targets)
		{
			// First, in cyan, whether the agent is at its target of the set, either the one last chosen or the plan's.
			// Then the last selection: green if it chose a target,
			// red if it found none, and grey if none was looked for.
			// Last, the target the plan holds, which is the one that actions use.
			const TCHAR* const Color = Target.bChosen ? TEXT("{green}") : Target.bLookedFor ? TEXT("{red}") : TEXT("{grey}");
			const FString PlanPart = Target.bPlanHoldsSelection ? FString(TEXT("  {grey}(plan)"))
				: Target.PlanTarget.IsEmpty() ? FString() : FString::Printf(TEXT("{grey}; plan holds {yellow}%s"), *Target.PlanTarget);
			const TCHAR* const AtTarget = Target.bIsAtTarget ? TEXT(" {cyan}(at its target)") : TEXT("");
			CanvasContext.Printf(TEXT("  {white}%s%s  %s%s%s"), *Target.Kinds, AtTarget, Color, *Target.Selection, *PlanPart);

			if (!Target.SwitchedFrom.IsEmpty())
			{
				CanvasContext.Printf(TEXT("    {white}Last switch  {orange}%s{grey} to {green}%s{grey}, %s, %.1f s ago"), *Target.SwitchedFrom, *Target.SwitchedTo, *Target.SwitchReason, Target.SecondsSinceSwitch);
			}
		}
	}

	if (!Info.FailedTargets.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Failed targets  {grey}(each tried last for %.0f s, longer while its goal is pursued)"), Info.FailureMemorySeconds);
		for (const FEcoFailedTargetDebugLine& Failed : Info.FailedTargets)
		{
			CanvasContext.Printf(TEXT("  {orange}%s{grey}, %s, {yellow}%s{grey}, %.1f s ago"), *Failed.Target, *Failed.Action, *Failed.Reason, Failed.SecondsSinceFailure);
		}
	}

	if (!Info.FailedActions.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Failed actions  {grey}(each tried last until it succeeds or for %.0f s, longer while its goal is pursued)"), Info.FailureMemorySeconds);
		for (const FEcoFailedActionDebugLine& Failed : Info.FailedActions)
		{
			CanvasContext.Printf(TEXT("  {orange}%s{grey}, {yellow}%s{grey}, %.1f s ago"), *Failed.Action, *Failed.Reason, Failed.SecondsSinceFailure);
		}
	}

	// The id shows when a new order replaces the last one, which may not be visible in how the agent moves.
	if (Info.MoveId == 0)
	{
		CanvasContext.Printf(TEXT("{white}Move  {grey}%s"), *Info.MoveStatus);
	}
	else
	{
		CanvasContext.Printf(TEXT("{white}Move {yellow}%u  {white}%s"), Info.MoveId, *Info.MoveStatus);
	}

	if (!Info.FailedGoal.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Last failure  {orange}%s{grey}, %s, {yellow}%s{grey}, %.1f s ago"), *Info.FailedGoal, *Info.FailedAction, *Info.FailureReason, Info.SecondsSinceFailure);
	}

	if (!Info.StoppedGoal.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Last stopped plan  {orange}%s{grey} at %s, {yellow}%s{grey}, %.1f s ago"), *Info.StoppedGoal, *Info.StoppedAction, *Info.StopReason, Info.SecondsSinceStopped);
	}

	if (!Info.ChangedPlanGoal.IsEmpty())
	{
		// On three lines, as each plan can fill one.
		CanvasContext.Printf(TEXT("{white}Last change of plan  {orange}%s{grey}, %s, %.1f s ago"), *Info.ChangedPlanGoal, *Info.ChangedPlanReason, Info.SecondsSinceChangedPlan);
		CanvasContext.Printf(TEXT("  {grey}from {orange}%s"), *Info.ChangedPlanFrom);
		CanvasContext.Printf(TEXT("  {grey}to {green}%s"), *Info.ChangedPlanTo);
	}

	// At the end because it is the longest list and the least needed, so it is what runs off the screen.
	if (!Info.OtherActions.IsEmpty())
	{
		CanvasContext.Print(TEXT("{white}Other actions  {grey}(for the plan's goal; cost when the plan was made)"));
		PrintActionCosts(CanvasContext, Info.OtherActions);
	}
}

#endif
