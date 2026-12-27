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
	/** Runs only in the editor, as a product test: the ground is an engine mesh that cooked builds may not have. */
	inline constexpr EAutomationTestFlags NavMeshWorldTestFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

	/** What the test ground has besides plain NavMesh. */
	enum class ENavMeshTestGround : uint8
	{
		/** Plain NavMesh only. */
		Plain,

		/** Also a patch of the engine's obstacle area beside the centre of the ground. A filter can exclude it. */
		WithPatch,

		/**
		 * Also a strip of the engine's obstacle area across the whole ground,
		 * beyond where agents start. An agent whose filter excludes that area cannot cross it.
		 */
		WithStrip,

		/** Also a platform too high to climb, with its own NavMesh. Its top is at PlatformTop. */
		WithPlatform,
	};

	/**
	 * A test world with a flat square of ground at height 0,
	 * a small island beyond a gap that no agent can cross, and a NavMesh over both.
	 * The navigation system gets what a level would give it: ground, a NavMesh of the project's class and generation
	 * (static or dynamic), and a bounds volume. A collision box sizes the volume, since it has no editor brush.
	 * It relies on these default navigation settings: NavMeshes are created automatically and built everywhere
	 * instead of only around invokers, there is one supported agent, and the crowd manager is the default one.
	 * If the settings leave the ground without NavMesh, the test fails with an error that says so.
	 */
	struct FNavMeshTestWorld
	{
		/** Half the side of the main ground, in centimetres. */
		static constexpr double GroundHalfSize = 2000.0;

		/** Half the side of the island, in centimetres. */
		static constexpr double IslandHalfSize = 300.0;

		/** The gap between the ground and the island, in centimetres. */
		static constexpr double IslandGap = 600.0;

		/** Half the side of the patch, in centimetres. */
		static constexpr double PatchHalfSize = 500.0;

		/** Half the width of the strip, in centimetres. It is as long as the ground. */
		static constexpr double StripHalfWidth = 150.0;

		/** Half the side of the platform, in centimetres. */
		static constexpr double PlatformHalfSize = 300.0;

		/** Seconds per frame, as in a game that runs at 30 frames per second. */
		static constexpr float TickSeconds = 1.f / 30.f;

		/** Builds the world. Adds an error to Test if the NavMesh is not as described above. */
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

			// The volume reported its bounds when it spawned, still empty. Reporting them again replaces that report.
			const double BoundsSize = (GroundHalfSize + IslandGap + IslandHalfSize * 2.0) * 2.0 + 400.0;
			ANavMeshBoundsVolume* const Bounds = World.SpawnActor<ANavMeshBoundsVolume>();
			UBrushComponent* const Brush = Bounds->GetBrushComponent();
			Brush->BrushBodySetup = NewObject<UBodySetup>(Brush);
			Brush->BrushBodySetup->AggGeom.BoxElems.Add(FKBoxElem(BoundsSize, BoundsSize, 600.0));
			Brush->UpdateBounds();
			Navigation->OnNavigationBoundsAdded(Bounds);

			// The NavMesh that a level would have saved. In a game world, a static one builds only
			// if it is flagged for an initial build, as UNavigationSystemV1::SpawnMissingNavigationData does.
			const FNavDataConfig& Agent = Navigation->GetDefaultSupportedAgentConfig();
			ANavigationData* const NavMesh = World.SpawnActorDeferred<ANavigationData>(Agent.GetNavDataClass<ANavigationData>(), FTransform::Identity);
			NavMesh->SetConfig(Agent);
			if (NavMesh->GetRuntimeGenerationMode() == ERuntimeGenerationType::Static)
			{
				NavMesh->MarkRequiresInitialRebuild();
			}
			NavMesh->FinishSpawning(FTransform::Identity);

			// The navigation system registers the NavMesh and the bounds when it ticks.
			Tick();
			Navigation->Build();

			FNavLocation OnGround;
			if (!Navigation->ProjectPointToNavigation(FVector::ZeroVector, OnGround))
			{
				Test.AddError(TEXT("The test world's ground has no NavMesh. The NavMesh world tests assume default navigation settings: NavMeshes created automatically and built everywhere, not only around invokers."));
			}

			// If the NavMesh did not mark the area, a test with a filter that excludes it would pass and prove nothing.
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

		/** Restores the frame counter, as the engine's FTestWorldWrapper does when its world ends. */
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

		/** The centre of the patch's top. The patch starts 2 m from the centre of the ground, where agents start. */
		static FVector PatchCentre()
		{
			return FVector(200.0 + PatchHalfSize, 0.0, 0.0);
		}

		/** The centre of the strip's top. The strip is 10 m from the centre of the ground, where agents start. */
		static FVector StripCentre()
		{
			return FVector(1000.0, 0.0, 0.0);
		}

		/** The centre of the platform's top. */
		static FVector PlatformTop()
		{
			return FVector(1000.0, 0.0, 200.0);
		}

		/** Ticks the world until Done returns true or MaxSeconds of game time pass. Returns true if Done did. */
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
		 * Ticks the world one frame.
		 * A tick function runs at most once per engine frame, and a whole test runs inside one,
		 * so this advances the frame counter as FTestWorldWrapper::TickTestWorld does.
		 * Garbage collection can then run at the end of any tick, so never use a destroyed object after a tick.
		 */
		void Tick() const
		{
			TestWorld.World->Tick(LEVELTICK_All, TickSeconds);
			++GFrameCounter;
		}

		/** The world, with a navigation system. */
		FTestWorld TestWorld;

	private:
		/** Spawns a square of ground, its top centred on TopCentre. It is a 1 m engine cube, scaled flat. */
		static void SpawnGround(FAutomationTestBase& Test, UWorld& World, const FVector& TopCentre, const double HalfSize)
		{
			UStaticMesh* const Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
			if (!Cube)
			{
				Test.AddError(TEXT("The engine's cube mesh (/Engine/BasicShapes/Cube) did not load, so the test world has no ground."));
				return;
			}

			// Movable, because spawning registers the component and a registered static one rejects a new mesh.
			AStaticMeshActor* const Ground = World.SpawnActor<AStaticMeshActor>(TopCentre - FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator);
			Ground->SetActorScale3D(FVector(HalfSize / 50.0, HalfSize / 50.0, 1.0));
			Ground->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Ground->GetStaticMeshComponent()->SetStaticMesh(Cube);
		}

		/**
		 * Spawns a rectangle of the obstacle area centred on Centre.
		 * It is a nav modifier sized by its failsafe box, since its actor has no collision.
		 * It uses an engine area because the navigation system registers every area class,
		 * and NavMeshes save that list. An area class made for tests would end up in it.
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
