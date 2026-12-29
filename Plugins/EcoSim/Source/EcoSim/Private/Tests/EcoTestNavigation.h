// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

// Test classes are Hidden, which keeps them out of both the class viewer and the class dropdown.
// HideDropdown only keeps them out of the dropdown (SClassViewer.cpp, SPropertyEditorClass.cpp).

#include "AIController.h"
#include "NavAreas/NavArea_Default.h"
#include "NavAreas/NavArea_Obstacle.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "Navigation/PathFollowingComponent.h"
#include "EcoTestNavigation.generated.h"

/** A navigation filter that excludes the default area, so no path can cross ordinary NavMesh. */
UCLASS(Hidden)
class UEcoTestNoDefaultAreaFilter : public UNavigationQueryFilter
{
	GENERATED_BODY()

public:
	UEcoTestNoDefaultAreaFilter()
	{
		FNavigationFilterArea NoDefault;
		NoDefault.AreaClass = UNavArea_Default::StaticClass();
		NoDefault.bIsExcluded = true;
		Areas.Add(NoDefault);
	}
};

/** An AI controller whose default navigation filter excludes the default area. */
UCLASS(Hidden, NotBlueprintable)
class AEcoTestFilteredController : public AAIController
{
	GENERATED_BODY()

public:
	AEcoTestFilteredController()
	{
		DefaultNavigationFilterClass = UEcoTestNoDefaultAreaFilter::StaticClass();
	}
};

/** A navigation filter that excludes the engine's obstacle area. */
UCLASS(Hidden)
class UEcoTestNoObstacleFilter : public UNavigationQueryFilter
{
	GENERATED_BODY()

public:
	UEcoTestNoObstacleFilter()
	{
		FNavigationFilterArea NoObstacle;
		NoObstacle.AreaClass = UNavArea_Obstacle::StaticClass();
		NoObstacle.bIsExcluded = true;
		Areas.Add(NoObstacle);
	}
};

/** An AI controller whose default navigation filter excludes the obstacle area. */
UCLASS(Hidden, NotBlueprintable)
class AEcoTestObstacleAvoidingController : public AAIController
{
	GENERATED_BODY()

public:
	AEcoTestObstacleAvoidingController()
	{
		DefaultNavigationFilterClass = UEcoTestNoObstacleFilter::StaticClass();
	}
};

/** An AI controller whose moves end inside the call that starts them, as a path update can make them. */
UCLASS(Hidden, NotBlueprintable)
class AEcoTestEndingController : public AAIController
{
	GENERATED_BODY()

public:
	virtual FPathFollowingRequestResult MoveTo(const FAIMoveRequest& MoveRequest, FNavPathSharedPtr* OutPath = nullptr) override
	{
		const FPathFollowingRequestResult Result = Super::MoveTo(MoveRequest, OutPath);
		StopMovement();
		return Result;
	}
};

#endif
