// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Targets/EcoTargetComponent.h"
#include "EcoSimLog.h"
#include "EcoSimSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayTagsManager.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoTargetComponent)

UEcoTargetComponent::UEcoTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const FEcoTargetHandle& UEcoTargetComponent::GetTargetHandle() const
{
	return TargetHandle;
}

void UEcoTargetComponent::BeginPlay()
{
	Super::BeginPlay();

	// Designer data rather than a code error, so warnings without an ensure. A kind deleted from the project's tags still
	// loads with its old name, so a set Kind is also checked against the tags the project knows.
	if (!Kind.IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has no Kind, so it is not a target; pick a kind under Target."), *GetOwner()->GetActorNameOrLabel());
		return;
	}

	if (!UGameplayTagsManager::Get().RequestGameplayTag(Kind.GetTagName(), false).IsValid())
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has the Kind %s, which is not in the project's gameplay tags, so it is not a target."), *GetOwner()->GetActorNameOrLabel(), *Kind.ToString());
		return;
	}

	if (Value <= 0.f)
	{
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: the target component on %s has a Value of %.2f, so it is not a target; a Value is above 0."), *GetOwner()->GetActorNameOrLabel(), Value);
		return;
	}

	if (UEcoSimSubsystem* const Simulation = GetWorld()->GetSubsystem<UEcoSimSubsystem>())
	{
		TargetHandle = Simulation->AddTarget({ .Kind = Kind, .Location = GetOwner()->GetActorLocation(), .Value = Value, .Actor = GetOwner() });
	}
}

void UEcoTargetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// As for the agent component: a late EndPlay, after the world was cleaned up without ending play, finds no subsystem.
	UWorld* const World = GetWorld();
	if (UEcoSimSubsystem* const Simulation = World ? World->GetSubsystem<UEcoSimSubsystem>() : nullptr)
	{
		Simulation->RemoveTarget(TargetHandle);
	}

	TargetHandle = FEcoTargetHandle();

	Super::EndPlay(EndPlayReason);
}
