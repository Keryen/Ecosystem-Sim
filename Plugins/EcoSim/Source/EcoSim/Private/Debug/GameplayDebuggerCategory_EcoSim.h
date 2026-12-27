// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "EcoAgentDebug.h"
#include "GameplayDebuggerCategory.h"

class AActor;
class APlayerController;

/**
 * The EcoSim category of the Gameplay Debugger. For the selected agent, it shows its needs, its goals with the factors
 * behind each score, its targets, its running plan with costs, its latest move, and its last failure and changes.
 */
class FGameplayDebuggerCategory_EcoSim : public FGameplayDebuggerCategory
{
public:
	FGameplayDebuggerCategory_EcoSim();

	/** Gathers the state of the selected agent on the server. */
	virtual void CollectData(APlayerController* OwnerPC, AActor* DebugActor) override;

	/** Draws that state for the viewer. */
	virtual void DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext) override;

	/** Creates the category for the Gameplay Debugger. */
	static TSharedRef<FGameplayDebuggerCategory> MakeInstance();

private:
	/** What CollectData gathers. The debugger replicates it to the viewer. */
	struct FRepData
	{
		/** Label of the selected actor; empty if none is selected. */
		FString ActorName;

		/** True if the selected actor is an agent in the EcoSim subsystem. */
		bool bIsCreature = false;

		/** The description of the agent. */
		FEcoAgentDebugInfo Info;

		/** Reads or writes the data for replication. */
		void Serialize(FArchive& Ar);
	};

	/** The latest gathered data. */
	FRepData DataPack;
};

#endif
