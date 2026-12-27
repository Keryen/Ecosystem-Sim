// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoAbilitySystem.h"

#include "AbilitySystemComponent.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"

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
		// A mistake in designer data, not in code, so it warns without an ensure.
		const AActor* const Actor = Context.State.Actor.Get();
		if (Actor && !Context.State.bWarnedNoAbilitySystem)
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
	// Reset first: removing the effect runs other systems' code, which must not find the handle still held here.
	const FActiveGameplayEffectHandle RemovedHandle = Handle;
	Handle = FActiveGameplayEffectHandle();

	// Uses the agent's component, not the handle's, as the engine raises an ensure if the handle's component is gone.
	UAbilitySystemComponent* const ASC = Find(Context);
	if (ASC && RemovedHandle.IsValid())
	{
		ASC->RemoveActiveGameplayEffect(RemovedHandle, 1);
	}
}
