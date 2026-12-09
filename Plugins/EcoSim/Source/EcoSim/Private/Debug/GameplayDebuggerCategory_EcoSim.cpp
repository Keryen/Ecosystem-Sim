// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Debug/GameplayDebuggerCategory_EcoSim.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "EcoAgentComponent.h"
#include "EcoSimSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayDebuggerTypes.h"

// Global and static: TArray's operator<< finds these by argument-dependent lookup, which searches the global namespace
// of the line types but not an anonymous one.
static FArchive& operator<<(FArchive& Ar, FEcoNeedDebugLine& Line)
{
	return Ar << Line.Name << Line.Value << Line.Urgency;
}

static FArchive& operator<<(FArchive& Ar, FEcoGoalDebugLine& Line)
{
	return Ar << Line.Name << Line.NeedName << Line.Urgency << Line.Weight << Line.Inertia << Line.Discouragement << Line.Score << Line.bIsCurrent << Line.bIsMet << Line.Planning;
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
	Ar << ActorName << bIsCreature << Info.Needs << Info.Goals << Info.SecondsToNextEvaluation;
	Ar << Info.PlanGoal << Info.PlanSteps << Info.CurrentStep << Info.NoPlanReason;
	Ar << Info.FailedGoal << Info.FailedAction << Info.FailureReason << Info.SecondsSinceFailure;
}

void FGameplayDebuggerCategory_EcoSim::CollectData(APlayerController* OwnerPC, AActor* DebugActor)
{
	DataPack = FRepData();
	if (!DebugActor)
	{
		return;
	}

	DataPack.ActorName = DebugActor->GetActorNameOrLabel();

	const UEcoAgentComponent* const Agent = DebugActor->FindComponentByClass<UEcoAgentComponent>();
	const UEcoSimSubsystem* const Simulation = DebugActor->GetWorld()->GetSubsystem<UEcoSimSubsystem>();
	const FEcoAgentState* const State = Agent && Simulation ? Simulation->FindAgent(Agent->GetAgentHandle()) : nullptr;
	if (State)
	{
		DataPack.bIsCreature = true;
		DataPack.Info = EcoDebug::DescribeAgent(*State, Simulation->GetTimeSeconds());
	}
}

void FGameplayDebuggerCategory_EcoSim::DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext)
{
	if (DataPack.ActorName.IsEmpty())
	{
		CanvasContext.Print(TEXT("{grey}Select a creature to see its needs, goals and plan."));
		return;
	}

	if (!DataPack.bIsCreature)
	{
		CanvasContext.Printf(TEXT("{yellow}%s{grey} is not an EcoSim creature (no Eco Agent component, or not playing)."), *DataPack.ActorName);
		return;
	}

	const FEcoAgentDebugInfo& Info = DataPack.Info;
	CanvasContext.Printf(TEXT("Creature: {yellow}%s"), *DataPack.ActorName);

	CanvasContext.Print(TEXT("{white}Needs  {grey}(value, urgency)"));
	for (const FEcoNeedDebugLine& Need : Info.Needs)
	{
		CanvasContext.Printf(TEXT("  {white}%s  {yellow}%.2f{grey}, {yellow}%.2f"), *Need.Name, Need.Value, Need.Urgency);
	}

	CanvasContext.Printf(TEXT("{white}Goals  {grey}(urgency x weight x inertia x discouragement = score; next re-score in %.2f s)"), Info.SecondsToNextEvaluation);
	for (const FEcoGoalDebugLine& Goal : Info.Goals)
	{
		// As in Subnautica 2's debugger: green for the goal being pursued, red for a score of 0, orange for scored but not chosen.
		const TCHAR* const Marker = Goal.bIsCurrent ? TEXT("{green}> ") : Goal.Score <= 0.f ? TEXT("{red}  ") : TEXT("{orange}  ");
		const FString Planning = Goal.Planning.IsEmpty() ? FString() : FString::Printf(TEXT("  {grey}(%s)"), *Goal.Planning);
		if (Goal.bIsMet)
		{
			CanvasContext.Printf(TEXT("%s%s  {grey}[%s]  met: every required fact holds = {yellow}0.00%s"), Marker, *Goal.Name, *Goal.NeedName, *Planning);
			continue;
		}

		CanvasContext.Printf(TEXT("%s%s  {grey}[%s]  %.2f x %.2f x %.2f x %.2f = {yellow}%.2f%s"),
			Marker, *Goal.Name, *Goal.NeedName, Goal.Urgency, Goal.Weight, Goal.Inertia, Goal.Discouragement, Goal.Score, *Planning);
	}

	if (Info.PlanSteps.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Plan  {red}none: %s"), *Info.NoPlanReason);
	}
	else
	{
		CanvasContext.Printf(TEXT("{white}Plan for {green}%s"), *Info.PlanGoal);
		for (int32 Step = 0; Step < Info.PlanSteps.Num(); ++Step)
		{
			// Green for the running step, grey for finished ones, white for those still to come.
			const TCHAR* const StepMarker = Step == Info.CurrentStep ? TEXT("{green}> ") : Step < Info.CurrentStep ? TEXT("{grey}  ") : TEXT("{white}  ");
			CanvasContext.Printf(TEXT("%s%s"), StepMarker, *Info.PlanSteps[Step]);
		}
	}

	if (!Info.FailedGoal.IsEmpty())
	{
		CanvasContext.Printf(TEXT("{white}Last failure  {orange}%s{grey}, %s, {yellow}%s{grey}, %.1f s ago"), *Info.FailedGoal, *Info.FailedAction, *Info.FailureReason, Info.SecondsSinceFailure);
	}
}

#endif
