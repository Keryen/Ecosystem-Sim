// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "EcoAction.h"
#include "GameplayTagContainer.h"
#include "EcoAction_RelieveNeed.generated.h"

struct FEcoNeedState;

/** What one agent's Relieve Need remembers while it runs. */
USTRUCT()
struct ECOSIM_API FEcoRelieveNeedInstanceData
{
	GENERATED_BODY()

	/** How fast the need changed per second before the action started, given back when it ends. */
	float RateBefore = 0.f;
};

/**
 * Lowers one of the agent's needs steadily until it is low enough, then succeeds. The need does not grow meanwhile,
 * and what was relieved stays if the action is interrupted. With Target Kinds it needs a target of those kinds,
 * but it does not go there: another action before it does.
 */
USTRUCT(meta = (DisplayName = "Relieve Need"))
struct ECOSIM_API FEcoAction_RelieveNeed : public FEcoAction
{
	GENERATED_BODY()

	/** Shortest time to relieve the code accepts, in seconds; matches the editor's ClampMin on SecondsToRelieve. */
	static constexpr float MinSecondsToRelieve = 0.1f;

	virtual const UScriptStruct* GetInstanceDataType() const override;
	virtual FEcoActionResult Start(FEcoActionContext& Context) const override;
	virtual FEcoActionResult Tick(FEcoActionContext& Context, const float DeltaSeconds) const override;
	virtual void End(FEcoActionContext& Context, const EEcoActionEnd How) const override;

	/** The need this action lowers, one of the agent's own; the action fails if the agent does not have it. */
	UPROPERTY(EditAnywhere, Category = "Relieve Need", meta = (Categories = "Need"))
	FGameplayTag Need;

	/**
	 * Seconds of simulation time to bring the need from 1 (desperate) to 0 (satisfied).
	 * A need that starts lower, or a Done At above 0, takes a part of it.
	 */
	UPROPERTY(EditAnywhere, Category = "Relieve Need", meta = (ClampMin = "0.1", Units = "Seconds"))
	float SecondsToRelieve = 5.f;

	/**
	 * Value of the need at which the action succeeds, from 0 (satisfied) to 1 (desperate). Keep it below the need's
	 * Satisfied Threshold when Effects True has the need's Satisfied Fact, or the action counts as failed.
	 */
	UPROPERTY(EditAnywhere, Category = "Relieve Need", meta = (ClampMin = "0", ClampMax = "1"))
	float DoneAt = 0.f;

private:
	/** Succeeded once the need is at Done At or below, Running until then. */
	FEcoActionResult GetProgress(const FEcoNeedState& NeedState, const double Now) const;
};
