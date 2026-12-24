// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_RelieveNeed.h"

#include "EcoAgentState.h"
#include "EcoNeedState.h"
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
		return FEcoActionResult::Failed(TEXT("NeedMissing"));
	}

	Context.GetInstanceData<FEcoRelieveNeedInstanceData>().RateBefore = NeedState->GetRate();
	NeedState->SetRate(-1.f / FMath::Max(SecondsToRelieve, MinSecondsToRelieve), Context.Now);
	return GetProgress(*NeedState, Context.Now);
}

FEcoActionResult FEcoAction_RelieveNeed::Tick(FEcoActionContext& Context, const float DeltaSeconds) const
{
	// Start found the need, and an agent's needs do not change while it lives.
	return GetProgress(*Context.State.FindNeed(Need), Context.Now);
}

void FEcoAction_RelieveNeed::End(FEcoActionContext& Context, const EEcoActionEnd How) const
{
	// Missing when Start failed for it.
	if (FEcoNeedState* const NeedState = Context.State.FindNeed(Need))
	{
		NeedState->SetRate(Context.GetInstanceData<FEcoRelieveNeedInstanceData>().RateBefore, Context.Now);
	}
}

FEcoActionResult FEcoAction_RelieveNeed::GetProgress(const FEcoNeedState& NeedState, const double Now) const
{
	return NeedState.GetValue(Now) <= DoneAt ? FEcoActionResult::Succeeded() : FEcoActionResult::Running();
}
