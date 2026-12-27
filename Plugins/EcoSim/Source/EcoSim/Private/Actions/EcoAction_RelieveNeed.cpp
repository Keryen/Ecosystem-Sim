// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_RelieveNeed.h"

#include "EcoAgentState.h"
#include "EcoNeedState.h"
#include "EcoSimLog.h"
#include "Math/UnrealMathUtility.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(EcoAction_RelieveNeed)

const UScriptStruct* FEcoAction_RelieveNeed::GetInstanceDataType() const
{
	return FEcoRelieveNeedInstanceData::StaticStruct();
}

FEcoActionResult FEcoAction_RelieveNeed::Start(FEcoActionContext& Context) const
{
	FEcoNeedState* const NeedState = Context.State.FindNeed(Need);
	if (!NeedState)
	{
		const FName Name = Label.IsNone() ? StaticStruct()->GetFName() : Label;
		UE_LOG(LogEcoSim, Warning, TEXT("EcoSim: action %s lowers %s, a need the creature does not have, so it fails; fix its Need tag to match one of the creature's needs, or add the need."), *Name.ToString(), *Need.ToString());
		return FEcoActionResult::Failed(TEXT("NeedMissing"));
	}

	Context.GetInstanceData<FEcoRelieveNeedInstanceData>().RateBefore = NeedState->GetRate();

	// The editor keeps the seconds above 0, but code can set 0, which relieves the need by the next frame.
	NeedState->SetRate(-1.f / FMath::Max(SecondsToRelieve, UE_KINDA_SMALL_NUMBER), Context.Now);
	return GetProgress(*NeedState, Context.Now);
}

FEcoActionResult FEcoAction_RelieveNeed::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	// Start found the need, and an agent's needs do not change while it lives.
	return GetProgress(*Context.State.FindNeed(Need), Context.Now);
}

void FEcoAction_RelieveNeed::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	// Start fails if the agent does not have the need, and End is still called.
	if (FEcoNeedState* const NeedState = Context.State.FindNeed(Need))
	{
		NeedState->SetRate(Context.GetInstanceData<FEcoRelieveNeedInstanceData>().RateBefore, Context.Now);
	}
}

FEcoActionResult FEcoAction_RelieveNeed::GetProgress(const FEcoNeedState& NeedState, const double Now) const
{
	return NeedState.GetValue(Now) <= DoneAt ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}
