// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanCursor.h"

FEcoPlanCursor::FEcoPlanCursor(const FEcoPlanActionIndices& Plan)
	: Actions(Plan)
	, Progress(Plan.IsEmpty() ? EEcoPlanProgress::Completed : EEcoPlanProgress::Running)
{
}

FEcoActionIndex FEcoPlanCursor::GetCurrentAction() const
{
	return Progress == EEcoPlanProgress::Running ? Actions[Step] : INDEX_NONE;
}

EEcoPlanProgress FEcoPlanCursor::GetProgress() const
{
	return Progress;
}

int32 FEcoPlanCursor::GetStep() const
{
	return Step;
}

TConstArrayView<FEcoActionIndex> FEcoPlanCursor::GetActions() const
{
	return Actions;
}

void FEcoPlanCursor::Advance()
{
	if (Progress != EEcoPlanProgress::Running)
	{
		return;
	}

	++Step;
	if (Step == Actions.Num())
	{
		Progress = EEcoPlanProgress::Completed;
	}
}

void FEcoPlanCursor::Fail()
{
	if (Progress == EEcoPlanProgress::Running)
	{
		Progress = EEcoPlanProgress::Failed;
	}
}
