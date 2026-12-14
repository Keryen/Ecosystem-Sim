// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

// Test classes are Hidden: the class viewer and the class dropdown both leave out hidden classes, while HideDropdown
// only keeps a class out of the dropdown (SClassViewer.cpp, SPropertyEditorClass.cpp).

#include "AIController.h"
#include "NavAreas/NavArea.h"
#include "NavAreas/NavArea_Default.h"
#include "NavFilters/NavigationQueryFilter.h"
#include "Navigation/PathFollowingComponent.h"
#include "EcoTestNavigation.generated.h"

/** A navigation filter that excludes the default area, so no path crosses ordinary NavMesh. */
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

/** An AI controller whose default navigation filter excludes the default area, as a designer could set it. */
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

/** A navigation area of the tests' own, marking a patch of the test ground that a filter can exclude. */
UCLASS(Hidden)
class UEcoTestPatchArea : public UNavArea
{
	GENERATED_BODY()
};

/** A navigation filter that excludes the test patch, as a designer could keep creatures out of an area. */
UCLASS(Hidden)
class UEcoTestNoPatchFilter : public UNavigationQueryFilter
{
	GENERATED_BODY()

public:
	UEcoTestNoPatchFilter()
	{
		FNavigationFilterArea NoPatch;
		NoPatch.AreaClass = UEcoTestPatchArea::StaticClass();
		NoPatch.bIsExcluded = true;
		Areas.Add(NoPatch);
	}
};

/** An AI controller whose default navigation filter excludes the test patch. */
UCLASS(Hidden, NotBlueprintable)
class AEcoTestPatchAvoidingController : public AAIController
{
	GENERATED_BODY()

public:
	AEcoTestPatchAvoidingController()
	{
		DefaultNavigationFilterClass = UEcoTestNoPatchFilter::StaticClass();
	}
};

/** An AI controller whose MoveTo hands back no path, as a project's own controller overriding it could. */
UCLASS(Hidden, NotBlueprintable)
class AEcoTestPathHidingController : public AAIController
{
	GENERATED_BODY()

public:
	virtual FPathFollowingRequestResult MoveTo(const FAIMoveRequest& MoveRequest, FNavPathSharedPtr* OutPath = nullptr) override
	{
		return Super::MoveTo(MoveRequest);
	}
};

#endif
