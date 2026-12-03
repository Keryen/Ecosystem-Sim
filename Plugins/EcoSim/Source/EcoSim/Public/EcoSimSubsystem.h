// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "Containers/ArrayView.h"
#include "EcoAgentStore.h"
#include "Subsystems/WorldSubsystem.h"
#include "EcoSimSubsystem.generated.h"

struct FEcoNeedDefinition;

/** Owns the ecological state of one game world: every creature's data, kept apart from the actors that show it. */
UCLASS()
class ECOSIM_API UEcoSimSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Adds a creature whose needs start from NeedDefinitions now, and returns its handle. */
	FEcoAgentHandle AddAgent(const TConstArrayView<FEcoNeedDefinition> NeedDefinitions);

	/** Removes the creature; false if the handle finds nothing. */
	bool RemoveAgent(const FEcoAgentHandle& Handle);

	/** The creature's state, or nullptr if the handle finds nothing. Valid until the next AddAgent. */
	FEcoAgentState* FindAgent(const FEcoAgentHandle& Handle);
	const FEcoAgentState* FindAgent(const FEcoAgentHandle& Handle) const;

	/**
	 * The simulation's current time in seconds. For now the world's game time, which pauses with the game and follows
	 * time dilation; the one place to change if the simulation gets its own clock.
	 */
	double GetTimeSeconds() const;

protected:
	/** Only game and PIE worlds simulate; editor and preview worlds get no subsystem. */
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** Every creature in this world. */
	FEcoAgentStore Agents;
};
