// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#if WITH_TESTS

#include "AIController.h"
#include "NavAreas/NavArea_Default.h"
#include "NavFilters/NavigationQueryFilter.h"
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
UCLASS(Hidden)
class AEcoTestFilteredController : public AAIController
{
	GENERATED_BODY()

public:
	AEcoTestFilteredController()
	{
		DefaultNavigationFilterClass = UEcoTestNoDefaultAreaFilter::StaticClass();
	}
};

#endif
