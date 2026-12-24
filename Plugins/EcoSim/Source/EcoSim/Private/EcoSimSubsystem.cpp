// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoSimSubsystem.h"
#include "Components/ActorComponent.h"
#include "EcoAgentUpdate.h"
#include "EcoSimLog.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoSimSubsystem)

FEcoAgentHandle UEcoSimSubsystem::AddAgent(const FEcoAgentDefinitions& Definitions, IEcoLocomotion* const Locomotion, UAbilitySystemComponent* const ASC, const AActor* const Actor)
{
	const UActorComponent* const Component = Cast<UActorComponent>(Locomotion);
	if (Component && !Actor)
	{
		const FString Message = FString::Printf(TEXT("EcoSim: an agent moved by a component of %s was added without an actor, so its location does not follow it; pass the actor to AddAgent."), *GetNameSafe(Component->GetOwner()));
		UE_LOG(LogEcoSim, Warning, TEXT("%s"), *Message);
		ensureMsgf(false, TEXT("%s"), *Message);
	}

	return Agents.Add(Definitions, GetTimeSeconds(), Locomotion, ASC, Actor);
}

bool UEcoSimSubsystem::RemoveAgent(const FEcoAgentHandle Handle)
{
	return EcoAgentUpdate::Remove(Agents, Handle, GetTimeSeconds(), this);
}

FEcoAgentState* UEcoSimSubsystem::FindAgent(const FEcoAgentHandle Handle)
{
	return Agents.Find(Handle);
}

const FEcoAgentState* UEcoSimSubsystem::FindAgent(const FEcoAgentHandle Handle) const
{
	return Agents.Find(Handle);
}

FEcoTargetHandle UEcoSimSubsystem::AddTarget(const FEcoTarget& Target)
{
	return Targets.Add(Target);
}

bool UEcoSimSubsystem::RemoveTarget(const FEcoTargetHandle& Handle)
{
	return Targets.Remove(Handle);
}

bool UEcoSimSubsystem::SetTargetLocation(const FEcoTargetHandle& Handle, const FVector& Location)
{
	return Targets.SetLocation(Handle, Location);
}

const FEcoTarget* UEcoSimSubsystem::FindTarget(const FEcoTargetHandle& Handle) const
{
	return Targets.Find(Handle);
}

#if WITH_ECOSIM_DEBUG
const FEcoTargetList& UEcoSimSubsystem::GetTargets() const
{
	return Targets;
}
#endif

double UEcoSimSubsystem::GetTimeSeconds() const
{
	return GetWorld()->GetTimeSeconds();
}

void UEcoSimSubsystem::Tick(const float DeltaTime)
{
	Super::Tick(DeltaTime);

	const double Now = GetTimeSeconds();
	Agents.ForEach([this, Now, DeltaTime](FEcoAgentState& State) { EcoAgentUpdate::Tick(State, PlanScratch, Now, DeltaTime, this, &Targets); });
}

void UEcoSimSubsystem::AddReferencedObjects(UObject* InThis, FReferenceCollector& Collector)
{
	Super::AddReferencedObjects(InThis, Collector);
	CastChecked<UEcoSimSubsystem>(InThis)->Agents.AddReferencedObjects(Collector);
}

TStatId UEcoSimSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UEcoSimSubsystem, STATGROUP_Tickables);
}

bool UEcoSimSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}
