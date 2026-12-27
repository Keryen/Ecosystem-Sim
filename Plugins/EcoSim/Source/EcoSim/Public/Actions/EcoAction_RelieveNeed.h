// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAction.h"
#include "GameplayTagContainer.h"
#include "EcoAction_RelieveNeed.generated.h"

struct FEcoNeedState;

/** What Relieve Need keeps for one agent while it runs. */
USTRUCT()
struct ECOSIM_API FEcoRelieveNeedInstanceData
{
	GENERATED_BODY()

	/** How fast the need changed per second before the action started. Restored when it ends. */
	float RateBefore = 0.f;
};

/**
 * Lowers one of the agent's needs steadily until it is low enough, then succeeds.
 * The need does not grow meanwhile, and what was relieved stays if the action is interrupted.
 * With Target Kinds it needs a target of those kinds, but it does not go there: another action does that before it.
 */
USTRUCT(meta = (DisplayName = "Relieve Need"))
struct ECOSIM_API FEcoAction_RelieveNeed : public FEcoAction
{
	GENERATED_BODY()

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/** The need this action lowers. The action fails if the agent does not have it. */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Relieve Need", meta = (Categories = "Need"))
	FGameplayTag Need;

	/**
	 * How long it takes to bring the need from 1 (desperate) to 0 (satisfied), in seconds of simulation time.
	 * At least 0.1. It takes less if the need starts lower, or if Done At is above 0.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Relieve Need", meta = (ClampMin = "0.1", Units = "Seconds"))
	float SecondsToRelieve = 5.f;

	/**
	 * Value of the need at which the action succeeds, from 0 (satisfied) to 1 (desperate).
	 * If Effects True has the need's Satisfied Fact, keep this clearly below the need's Satisfied Threshold.
	 * Above it, the action counts as failed. At it or just below, the agent repeats the action almost at once.
	 */
	UPROPERTY(EditAnywhere, Category = "EcoSim|Relieve Need", meta = (ClampMin = "0", ClampMax = "1"))
	float DoneAt = 0.f;

private:
	/** Returns Succeeded if the need is at Done At or below, and Running otherwise. */
	FEcoActionResult GetProgress(const FEcoNeedState& NeedState, const double Now) const;
};
