// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

/**
 * Generic helpers shared by all EcoSim tests; never test data, which lives inside each test.
 * Defined once here because unity builds merge test files, where per-file copies collide.
 */
namespace EcoSimTests
{
	/** Any application context, product filter. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/**
	 * A game world that has begun play, with no game mode or map, destroyed when the helper goes out of scope.
	 * Setup and teardown follow CQTest's FActorTestSpawner; BeginPlay is routed through the world settings, as
	 * a game mode would, so actors spawned into it begin play at once.
	 */
	struct FTestWorld
	{
		FTestWorld()
		{
			const FName WorldName = MakeUniqueObjectName(nullptr, UWorld::StaticClass(), NAME_None, EUniqueObjectNameOptions::GloballyUnique);
			FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
			World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage());
			check(World);
			World->AddToRoot();
			WorldContext.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			World->BeginPlay();
			World->GetWorldSettings()->NotifyBeginPlay();
		}

		~FTestWorld()
		{
			World->EndPlay(EEndPlayReason::LevelTransition);
			GEngine->ShutdownWorldNetDriver(World);
			World->DestroyWorld(true);
			World->SetPhysicsScene(nullptr);
			GEngine->DestroyWorldContext(World);
			World->RemoveFromRoot();
		}

		FTestWorld(const FTestWorld&) = delete;
		FTestWorld& operator=(const FTestWorld&) = delete;

		/** The world; valid for the helper's lifetime. */
		UWorld* World = nullptr;
	};
}

#endif
