// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_GAMEPLAY_DEBUGGER_MENU

#include "EcoAgentDebug.h"
#include "GameplayDebuggerCategory.h"

class AActor;
class APlayerController;

/**
 * Gameplay Debugger category "EcoSim": the selected creature's needs (value and urgency) and its goals from the last
 * re-score, best first, with every factor behind each score and how planning went for each; the target chosen for
 * each set of kinds its actions name; its running plan with the current step and the costs, or why it has none;
 * its latest move; and its last failure and last lost target. Names are tags and action names, never raw ids.
 */
class FGameplayDebuggerCategory_EcoSim : public FGameplayDebuggerCategory
{
public:
	FGameplayDebuggerCategory_EcoSim();

	/** Gathers the selected creature's state on the authority. */
	virtual void CollectData(APlayerController* OwnerPC, AActor* DebugActor) override;

	/** Draws the gathered state on the viewing client. */
	virtual void DrawData(APlayerController* OwnerPC, FGameplayDebuggerCanvasContext& CanvasContext) override;

	/** Factory registered with the Gameplay Debugger. */
	static TSharedRef<FGameplayDebuggerCategory> MakeInstance();

private:
	/** What CollectData gathers and the debugger replicates to the viewer. */
	struct FRepData
	{
		/** Label of the selected actor; empty when nothing is selected. */
		FString ActorName;

		/** True if the selected actor is a creature in the EcoSim subsystem. */
		bool bIsCreature = false;

		/** The creature's needs, goals, plan and last failure. */
		FEcoAgentDebugInfo Info;

		/** Reads or writes the data for replication. */
		void Serialize(FArchive& Ar);
	};

	/** The latest gathered data. */
	FRepData DataPack;
};

#endif
