// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Components/BrushComponent.h"
#include "Components/SceneComponent.h"
#include "EcoSimTests.h"
#include "EcoTestNavigation.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/AutomationTest.h"
#include "NavigationData.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavModifierComponent.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EcoSimTests
{
	/** Editor only, product filter: the test ground is an engine mesh that cooked builds may not contain. */
	inline constexpr EAutomationTestFlags NavMeshWorldTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** What the test ground holds besides plain NavMesh. */
	enum class ENavMeshTestGround : uint8
	{
		/** Plain NavMesh only. */
		Plain,

		/** Also a patch of the engine's obstacle area beside the ground's centre, which a filter can exclude. */
		WithPatch,

		/**
		 * Also a strip of the engine's obstacle area across the whole ground,
		 * past where agents start, which an agent whose filter excludes the area cannot cross.
		 */
		WithStrip,

		/** Also a platform too high to climb, its top at PlatformTop, with NavMesh of its own. */
		WithPlatform,
	};

	/**
	 * A test world with a square of flat ground, its top at height 0, a small island of ground beyond a gap
	 * no agent crosses, and a NavMesh built over both. It gives the navigation system what a level gives it:
	 * ground, a NavMesh of the project's class and generation, static or dynamic,
	 * and a bounds volume (sized by a collision box, since it has no editor brush); then it builds.
	 * Assumes the engine's default navigation settings in what matters here: NavMeshes created automatically, built
	 * everywhere rather than only around invokers, one supported agent, and the default crowd manager. Settings that
	 * leave the ground without NavMesh fail the test with an error that says so.
	 */
	struct FNavMeshTestWorld
	{
		/** Half the side of the main ground square, in centimetres. */
		static constexpr double GroundHalfSize = 2000.0;

		/** Half the side of the island. */
		static constexpr double IslandHalfSize = 300.0;

		/** The gap between the ground and the island. */
		static constexpr double IslandGap = 600.0;

		/** Half the side of the patch, in centimetres. */
		static constexpr double PatchHalfSize = 500.0;

		/** Half the width of the strip, in centimetres; it runs the ground's full length. */
		static constexpr double StripHalfWidth = 150.0;

		/** Half the side of the platform, in centimetres. */
		static constexpr double PlatformHalfSize = 300.0;

		/** The world's frame time, as a game running at 30 frames per second. */
		static constexpr float TickSeconds = 1.f / 30.f;

		/** Builds the world; Test expects the warning the engine's crowd manager logs when the world is torn down. */
		explicit FNavMeshTestWorld(FAutomationTestBase& Test, const ENavMeshTestGround Ground = ENavMeshTestGround::Plain)
			: TestWorld(ENavigation::System)
			, CachedFrameCounter(GFrameCounter)
		{
			UWorld& World = *TestWorld.World;
			UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
			if (!Navigation)
			{
				Test.AddError(TEXT("The test world has no navigation system; check the project's navigation system class."));
				return;
			}

			SpawnGround(Test, World, FVector::ZeroVector, GroundHalfSize);
			SpawnGround(Test, World, IslandCentre(), IslandHalfSize);
			if (Ground == ENavMeshTestGround::WithPatch)
			{
				SpawnObstacleArea(World, PatchCentre(), FVector2D(PatchHalfSize, PatchHalfSize));
			}
			else if (Ground == ENavMeshTestGround::WithStrip)
			{
				SpawnObstacleArea(World, StripCentre(), FVector2D(StripHalfWidth, GroundHalfSize + 100.0));
			}
			else if (Ground == ENavMeshTestGround::WithPlatform)
			{
				SpawnGround(Test, World, PlatformTop(), PlatformHalfSize);
			}

			// The volume reports its bounds when it spawns, still empty; reporting again replaces that pending report.
			const double BoundsSize = (GroundHalfSize + IslandGap + IslandHalfSize * 2.0) * 2.0 + 400.0;
			ANavMeshBoundsVolume* const Bounds = World.SpawnActor<ANavMeshBoundsVolume>();
			UBrushComponent* const Brush = Bounds->GetBrushComponent();
			Brush->BrushBodySetup = NewObject<UBodySetup>(Brush);
			Brush->BrushBodySetup->AggGeom.BoxElems.Add(FKBoxElem(BoundsSize, BoundsSize, 600.0));
			Brush->UpdateBounds();
			Navigation->OnNavigationBoundsAdded(Bounds);

			// The NavMesh a level would have saved, of the project's class and generation.
			// A static one builds in a game world only when flagged for an initial build,
			// as UNavigationSystemV1::SpawnMissingNavigationData flags it.
			const FNavDataConfig& Agent = Navigation->GetDefaultSupportedAgentConfig();
			ANavigationData* const NavMesh = World.SpawnActorDeferred<ANavigationData>(Agent.GetNavDataClass<ANavigationData>(), FTransform::Identity);
			NavMesh->SetConfig(Agent);
			if (NavMesh->GetRuntimeGenerationMode() == ERuntimeGenerationType::Static)
			{
				NavMesh->MarkRequiresInitialRebuild();
			}
			NavMesh->FinishSpawning(FTransform::Identity);

			// The navigation system registers the NavMesh and the bounds on its tick.
			Tick();
			Navigation->Build();

			FNavLocation OnGround;
			if (!Navigation->ProjectPointToNavigation(FVector::ZeroVector, OnGround))
			{
				Test.AddError(TEXT("The test world's ground has no NavMesh. The NavMesh world tests assume default navigation settings: NavMeshes created automatically and built everywhere, not only around invokers."));
			}

			// An area the NavMesh left unmarked would let a test
			// of a filter that excludes it pass without showing anything.
			if (Ground == ENavMeshTestGround::WithPatch || Ground == ENavMeshTestGround::WithStrip)
			{
				const ARecastNavMesh* const Recast = Cast<ARecastNavMesh>(NavMesh);
				FNavLocation InArea;
				const FVector AreaCentre = Ground == ENavMeshTestGround::WithPatch ? PatchCentre() : StripCentre();
				const bool bMarked = Recast && Navigation->ProjectPointToNavigation(AreaCentre, InArea)
					&& static_cast<int32>(Recast->GetPolyAreaID(InArea.NodeRef)) == Recast->GetAreaID(UNavArea_Obstacle::StaticClass());
				if (!bMarked)
				{
					Test.AddError(TEXT("The test world's obstacle area is not marked on its NavMesh; the tests that use it assume a Recast NavMesh."));
				}
			}
		}

		/**
		 * Puts the frame counter back where it was, as the engine's FTestWorldWrapper does when its test world ends.
		 */
		~FNavMeshTestWorld()
		{
			GFrameCounter = CachedFrameCounter;
		}

		FNavMeshTestWorld(const FNavMeshTestWorld&) = delete;
		FNavMeshTestWorld& operator=(const FNavMeshTestWorld&) = delete;

		/** The centre of the island's top. */
		static FVector IslandCentre()
		{
			return FVector(GroundHalfSize + IslandGap + IslandHalfSize, 0.0, 0.0);
		}

		/** The centre of the patch's top: it starts 2 m from the ground's centre, where agents start. */
		static FVector PatchCentre()
		{
			return FVector(200.0 + PatchHalfSize, 0.0, 0.0);
		}

		/** The centre of the strip's top: it crosses the ground 10 m from its centre, where agents start. */
		static FVector StripCentre()
		{
			return FVector(1000.0, 0.0, 0.0);
		}

		/** The centre of the platform's top. */
		static FVector PlatformTop()
		{
			return FVector(1000.0, 0.0, 200.0);
		}

		/** Ticks the world until Done returns true or MaxSeconds of game time pass; returns whether Done did. */
		bool TickUntil(const TFunctionRef<bool()> Done, const double MaxSeconds) const
		{
			for (double Elapsed = 0.0; Elapsed < MaxSeconds; Elapsed += TickSeconds)
			{
				if (Done())
				{
					return true;
				}
				Tick();
			}
			return Done();
		}

		/** Ticks the world for this much game time. */
		void TickFor(const double Seconds) const
		{
			TickUntil([] { return false; }, Seconds);
		}

		/**
		 * Ticks the world one frame. A tick function runs at most once per engine frame and a test runs inside one,
		 * so this advances the frame counter, as the engine's FTestWorldWrapper::TickTestWorld does.
		 * Garbage collection, also once per frame at the end of UWorld::Tick,
		 * can then run between two ticks: never use an object destroyed before a tick after it.
		 */
		void Tick() const
		{
			TestWorld.World->Tick(LEVELTICK_All, TickSeconds);
			++GFrameCounter;
		}

		/** The world; it builds on the navigation option of the plain test world. */
		FTestWorld TestWorld;

	private:
		/** A square of ground with its top centred on TopCentre: a 1 m engine cube, scaled flat. */
		static void SpawnGround(FAutomationTestBase& Test, UWorld& World, const FVector& TopCentre, const double HalfSize)
		{
			UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			if (!Cube)
			{
				Test.AddError(TEXT("The engine's cube mesh (/Engine/BasicShapes/Cube) did not load, so the test world has no ground."));
				return;
			}

			// Spawning registers its component, and a registered static component refuses a new mesh, so it is movable.
			AStaticMeshActor* const Ground = World.SpawnActor<AStaticMeshActor>(TopCentre - FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator);
			Ground->SetActorScale3D(FVector(HalfSize / 50.0, HalfSize / 50.0, 1.0));
			Ground->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Ground->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}

		/**
		 * A rectangle of the obstacle area centred on Centre: a nav modifier sized by its failsafe box,
		 * since its actor has no collision. Test code adds no area class of its own:
		 * the navigation system registers every area class and NavMeshes save the list.
		 */
		static void SpawnObstacleArea(UWorld& World, const FVector& Centre, const FVector2D& HalfSize)
		{
			AActor* const Area = World.SpawnActor<AActor>();
			USceneComponent* const Root = NewObject<USceneComponent>(Area);
			Area->SetRootComponent(Root);
			Root->RegisterComponent();
			Area->SetActorLocation(Centre);

			UNavModifierComponent* const Modifier = NewObject<UNavModifierComponent>(Area);
			Modifier->AreaClass = UNavArea_Obstacle::StaticClass();
			Modifier->FailsafeExtent = FVector(HalfSize.X, HalfSize.Y, 100.0);
			Modifier->RegisterComponent();
		}

		/** The engine's frame counter when the world was built. */
		uint64 CachedFrameCounter;
	};
}

#endif
