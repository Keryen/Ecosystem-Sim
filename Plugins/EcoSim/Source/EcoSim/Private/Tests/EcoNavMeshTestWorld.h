// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Components/BrushComponent.h"
#include "EcoSimTests.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Misc/AutomationTest.h"
#include "NavigationSystem.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "PhysicsEngine/BodySetup.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace EcoSimTests
{
	/**
	 * A test world with a square of flat ground, its top at height 0, a small island of ground beyond a gap no creature
	 * crosses, and a NavMesh built over both. The engine builds NavMeshes for levels made in the editor, so this follows
	 * what a level gives it: a NavMesh actor (generated at runtime, since a static one never builds in a game world), a
	 * bounds volume (sized by a collision box, since it has no editor brush) and a synchronous build once the navigation
	 * system has seen both.
	 */
	struct FNavMeshTestWorld
	{
		/** Half the side of the main ground square, in centimetres. */
		static constexpr double GroundHalfSize = 2000.0;

		/** Half the side of the island. */
		static constexpr double IslandHalfSize = 300.0;

		/** The gap between the ground and the island. */
		static constexpr double IslandGap = 600.0;

		/** The world's frame time, as a game running at 30 frames per second. */
		static constexpr float TickSeconds = 1.f / 30.f;

		/** Builds the world; Test expects the warning the engine's crowd manager logs when the world is torn down. */
		explicit FNavMeshTestWorld(FAutomationTestBase& Test)
			: TestWorld(ENavigation::System)
		{
			// Tearing the world down unregisters the NavMesh, and the crowd manager warns that it finds no other.
			Test.AddExpectedMessagePlain(TEXT("Unable to find RecastNavMesh instance while trying to create UCrowdManager instance"), ELogVerbosity::Warning, EAutomationExpectedMessageFlags::Contains, 1);

			UWorld& World = *TestWorld.World;
			UNavigationSystemV1* const Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
			check(Navigation);

			SpawnGround(World, FVector::ZeroVector, GroundHalfSize);
			SpawnGround(World, IslandCentre(), IslandHalfSize);

			ARecastNavMesh* const NavMesh = World.SpawnActorDeferred<ARecastNavMesh>(ARecastNavMesh::StaticClass(), FTransform::Identity);
			const FProperty* const RuntimeGeneration = FindFProperty<FProperty>(ANavigationData::StaticClass(), TEXT("RuntimeGeneration"));
			check(RuntimeGeneration);
			*RuntimeGeneration->ContainerPtrToValuePtr<ERuntimeGenerationType>(NavMesh) = ERuntimeGenerationType::Dynamic;
			NavMesh->SetConfig(Navigation->GetDefaultSupportedAgentConfig());
			NavMesh->FinishSpawning(FTransform::Identity);

			// The volume reports its bounds when it spawns, still empty; reporting again replaces that pending report.
			const double BoundsSize = (GroundHalfSize + IslandGap + IslandHalfSize * 2.0) * 2.0 + 400.0;
			ANavMeshBoundsVolume* const Bounds = World.SpawnActor<ANavMeshBoundsVolume>();
			UBrushComponent* const Brush = Bounds->GetBrushComponent();
			Brush->BrushBodySetup = NewObject<UBodySetup>(Brush);
			Brush->BrushBodySetup->AggGeom.BoxElems.Add(FKBoxElem(BoundsSize, BoundsSize, 600.0));
			Brush->UpdateBounds();
			Navigation->OnNavigationBoundsAdded(Bounds);

			// The navigation system registers the NavMesh and the bounds on its tick.
			Tick();
			Navigation->Build();
		}

		/** The centre of the island's top. */
		static FVector IslandCentre()
		{
			return FVector(GroundHalfSize + IslandGap + IslandHalfSize, 0.0, 0.0);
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
		 * Ticks the world one frame. A tick function runs at most once per engine frame and a test runs inside one, so
		 * this advances the frame counter as the engine's FTestWorldWrapper::TickTestWorld does.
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
		static void SpawnGround(UWorld& World, const FVector& TopCentre, const double HalfSize)
		{
			// Spawning registers its component, and a registered static component refuses a new mesh, so it is movable.
			AStaticMeshActor* const Ground = World.SpawnActor<AStaticMeshActor>(TopCentre - FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator);
			Ground->SetActorScale3D(FVector(HalfSize / 50.0, HalfSize / 50.0, 1.0));
			Ground->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
			Ground->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		}
	};
}

#endif
