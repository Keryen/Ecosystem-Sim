// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAbilitySystem.h"

#include "AbilitySystemComponent.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Locomotion/EcoLocomotion.h"

namespace
{
	/** The creature's actor, the one its locomotion belongs to; null if it has no locomotion or no actor. */
	const AActor* FindActor(const FEcoActionContext& Context)
	{
		const UObject* const Locomotion = Cast<UObject>(Context.Locomotion);
		return Locomotion ? Locomotion->GetTypedOuter<AActor>() : nullptr;
	}
}

UAbilitySystemComponent* EcoAbilitySystem::Find(const FEcoActionContext& Context)
{
	return Context.State.ASC.Get();
}

FActiveGameplayEffectHandle EcoAbilitySystem::ApplyEffect(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect)
{
	if (!Effect)
	{
		return FActiveGameplayEffectHandle();
	}

	UAbilitySystemComponent* const ASC = Find(Context);
	if (!ASC)
	{
		// Designer data rather than a code error, so a warning without an ensure.
		const AActor* const Actor = Context.State.bWarnedNoAbilitySystem ? nullptr : FindActor(Context);
		if (Actor)
		{
			Context.State.bWarnedNoAbilitySystem = true;
			UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s had no Ability System Component when it began play, so %s is not applied; add the component, or clear the effect on the action."), *Actor->GetActorNameOrLabel(), *Effect->GetName());
		}

		return FActiveGameplayEffectHandle();
	}

	return ASC->BP_ApplyGameplayEffectToSelf(Effect, 1.f, ASC->MakeEffectContext());
}

void EcoAbilitySystem::RemoveEffect(const FEcoActionContext& Context, FActiveGameplayEffectHandle& Handle)
{
	// Reset first: removing it runs other systems' code, which must not find it still held here.
	const FActiveGameplayEffectHandle RemovedHandle = Handle;
	Handle = FActiveGameplayEffectHandle();

	// Through the creature's component, not the handle's:
	// the engine raises an ensure for a handle whose component is gone.
	UAbilitySystemComponent* const ASC = Find(Context);
	if (ASC && RemovedHandle.IsValid())
	{
		ASC->RemoveActiveGameplayEffect(RemovedHandle, 1);
	}
}
