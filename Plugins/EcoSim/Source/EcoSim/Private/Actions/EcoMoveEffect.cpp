// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoMoveEffect.h"

#include "AbilitySystemComponent.h"
#include "EcoAbilitySystem.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoSimLog.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"

FActiveGameplayEffectHandle EcoMoveEffect::Apply(const FEcoActionContext& Context, const TSubclassOf<UGameplayEffect>& Effect)
{
	// The actor that the component acts for, as its owner can be another one.
	const UAbilitySystemComponent* const ASC = EcoAbilitySystem::Find(Context);
	const AActor* const AgentActor = ASC ? ASC->GetAvatarActor() : nullptr;
	const bool bEndsByItself = Effect && Effect->GetDefaultObject<UGameplayEffect>()->DurationPolicy != EGameplayEffectDurationType::Infinite;
	if (AgentActor && bEndsByItself && !Context.State.bWarnedMoveEffect)
	{
		Context.State.bWarnedMoveEffect = true;
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: %s's Move Effect %s is not Infinite, so its tags do not last as long as the walk; set its Duration Policy to Infinite."), *AgentActor->GetActorNameOrLabel(), *Effect->GetName());
	}

	return EcoAbilitySystem::ApplyEffect(Context, Effect);
}
