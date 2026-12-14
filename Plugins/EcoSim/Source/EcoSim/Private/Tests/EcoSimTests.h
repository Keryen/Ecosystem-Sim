// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "AI/NavigationSystemBase.h"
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
	/** Whether a test world has a navigation system; it never has a NavMesh unless the test builds one. */
	enum class ENavigation : uint8
	{
		None,
		System
	};

	/** Any application context, product filter. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/**
	 * Every EcoSim test derives from this, through IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST: a warning the test did not
	 * expect (AddExpectedMessage) fails it, so a warning that fires when it shouldn't, or too often, is caught. Every
	 * EcoSim ensure comes with a warning each time its check fails (for FEcoActionResult::Failed, the executor's), so
	 * a test still sees the failure after the ensure has reported once. The warning can come from any system that
	 * logs while the test runs, so read its category in the log before blaming the test.
	 */
	class FTestBase : public FAutomationTestBase
	{
	public:
		using FAutomationTestBase::FAutomationTestBase;

		virtual bool ElevateLogWarningsToErrors() override
		{
			return true;
		}

		/** A project setting (Suppress Log Warnings in the automation settings) would otherwise drop every warning. */
		virtual bool SuppressLogWarnings() override
		{
			return false;
		}

		/**
		 * A project setting (Suppress Log Errors) would otherwise drop every error, the warnings elevated above included
		 * (AutomationTest.cpp, GetAutomationLogLevel).
		 */
		virtual bool SuppressLogErrors() override
		{
			return false;
		}
	};

	/**
	 * A game world that has begun play, with no game mode or map, destroyed when the helper goes out of scope.
	 * Setup and teardown follow CQTest's FActorTestSpawner; BeginPlay is routed through the world settings, as
	 * a game mode would, so actors spawned into it begin play at once. A navigation system is added as
	 * UEngine::LoadMap adds it, after InitializeActorsForPlay.
	 */
	struct FTestWorld
	{
		explicit FTestWorld(const ENavigation Navigation = ENavigation::None)
		{
			const FName WorldName = MakeUniqueObjectName(nullptr, UWorld::StaticClass(), NAME_None, EUniqueObjectNameOptions::GloballyUnique);
			FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
			World = UWorld::CreateWorld(EWorldType::Game, false, WorldName, GetTransientPackage());
			check(World);
			World->AddToRoot();
			WorldContext.SetCurrentWorld(World);
			World->InitializeActorsForPlay(FURL());
			if (Navigation == ENavigation::System)
			{
				FNavigationSystem::AddNavigationSystemToWorld(*World, FNavigationSystemRunMode::GameMode);
			}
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
