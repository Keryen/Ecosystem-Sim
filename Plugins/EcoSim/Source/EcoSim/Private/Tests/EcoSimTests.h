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
 * Helpers shared by all the EcoSim tests. Test data does not go here: it stays in the tests that use it.
 * They are defined only here because unity builds merge the test files, where copies would collide.
 */
namespace EcoSimTests
{
	/** Whether a test world has a navigation system. It has no NavMesh unless the test builds one. */
	enum class ENavigation : uint8
	{
		None,
		System
	};

	/** Runs in any application context, as a product test. */
	inline constexpr EAutomationTestFlags TestFlags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	/**
	 * Base of every EcoSim test, used through IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST.
	 * A warning that the test did not expect with AddExpectedMessage makes it fail.
	 * Every EcoSim ensure comes with a warning, so a failed check is noticed even
	 * after its ensure has fired once. For FEcoActionResult::Failed, the executor logs that warning.
	 * Any system that logs while the test runs can cause the failure, so check the category of the warning in the log.
	 */
	class FTestBase : public FAutomationTestBase
	{
	public:
		using FAutomationTestBase::FAutomationTestBase;

		virtual bool ElevateLogWarningsToErrors() override
		{
			return true;
		}

		/** Otherwise the project setting Suppress Log Warnings could hide warnings from the test. */
		virtual bool SuppressLogWarnings() override
		{
			return false;
		}

		/** Otherwise the project setting Suppress Log Errors could hide errors, elevated warnings included. */
		virtual bool SuppressLogErrors() override
		{
			return false;
		}

		/** For a test with a goal that nothing satisfies on purpose: expects the warning about it, once or more. */
		void ExpectGoalNoPlanCanReach()
		{
			AddExpectedMessagePlain(TEXT("so no plan can reach the goal"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 0);
		}
	};

	/**
	 * A game world that has begun play, without a game mode or a map. It is destroyed when this goes out of scope.
	 * Setup and teardown follow FActorTestSpawner from the engine's CQTest.
	 * BeginPlay goes through the world settings, as with a game mode, so actors spawned later begin play at once.
	 * The navigation system is added after InitializeActorsForPlay, as UEngine::LoadMap does.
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

		/** The world, valid while this object exists. */
		UWorld* World = nullptr;
	};
}

#endif
