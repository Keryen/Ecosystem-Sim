// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AIController.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Locomotion/EcoLocomotion.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Locomotion helpers shared by the test files that move creatures; one copy, since unity builds merge those files. */
namespace EcoSimTests
{
	/** A character at Location, possessed by an AI controller of ControllerClass, with a NavMesh locomotion. */
	inline UEcoNavMeshLocomotionComponent* SpawnWalker(UWorld& World, const FVector& Location = FVector::ZeroVector, const TSubclassOf<AAIController> ControllerClass = AAIController::StaticClass())
	{
		ACharacter* const Rabbit = World.SpawnActor<ACharacter>(Location, FRotator::ZeroRotator);
		World.SpawnActor<AAIController>(ControllerClass)->Possess(Rabbit);
		UEcoNavMeshLocomotionComponent* const Legs = NewObject<UEcoNavMeshLocomotionComponent>(Rabbit);
		Legs->RegisterComponent();
		return Legs;
	}

	/** Orders a move to Location. */
	inline FEcoMoveId MoveToPoint(IEcoLocomotion& Locomotion, const FVector& Location, const FGameplayTag Gait = FGameplayTag())
	{
		FEcoMoveRequest Request;
		Request.Location = Location;
		Request.Gait = Gait;
		return Locomotion.MoveTo(Request);
	}
}

#endif
