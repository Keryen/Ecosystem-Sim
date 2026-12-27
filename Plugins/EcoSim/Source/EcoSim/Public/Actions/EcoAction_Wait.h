// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAction.h"
#include "EcoAction_Wait.generated.h"

/** What Wait keeps for one agent while it runs. */
USTRUCT()
struct ECOSIM_API FEcoWaitInstanceData
{
	GENERATED_BODY()

	/** Simulation time when the wait started. */
	double StartTime = 0.0;
};

/** Does nothing for a while, then succeeds. */
USTRUCT(meta = (DisplayName = "Wait"))
struct ECOSIM_API FEcoAction_Wait : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;

	/** How long to wait before succeeding, in seconds of simulation time. 0 succeeds at once. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Wait", meta = (ClampMin = "0", Units = "Seconds"))
	float Seconds = 2.f;
};
