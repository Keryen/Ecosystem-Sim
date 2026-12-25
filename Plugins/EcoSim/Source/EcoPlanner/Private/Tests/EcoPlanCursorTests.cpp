// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "EcoPlanCursor.h"
#include "EcoPlannerTests.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCursorTest_EmptyPlanIsCompleted, EcoPlannerTests::FTestBase, "EcoSim.Planner.Cursor.EmptyPlanIsCompleted", EcoPlannerTests::TestFlags)

bool FEcoPlanCursorTest_EmptyPlanIsCompleted::RunTest(const FString& Parameters)
{
	const FEcoPlanCursor NoPlan;
	const FEcoPlanCursor GoalAlreadyHolds{ FEcoPlanActionIndices() };

	TestTrue(TEXT("A cursor with no plan has nothing left to do"), NoPlan.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("So it has no current action"), NoPlan.GetCurrentAction(), static_cast<FEcoActionIndex>(INDEX_NONE));
	TestTrue(TEXT("An empty plan (the goal already holds) is completed at once"), GoalAlreadyHolds.GetProgress() == EEcoPlanProgress::Completed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCursorTest_StepsThroughActions, EcoPlannerTests::FTestBase, "EcoSim.Planner.Cursor.StepsThroughActions", EcoPlannerTests::TestFlags)

bool FEcoPlanCursorTest_StepsThroughActions::RunTest(const FString& Parameters)
{
	FEcoPlanActionIndices Plan;
	Plan.Append({ 4, 2, 7 });
	FEcoPlanCursor Cursor(Plan);

	TestTrue(TEXT("A plan with actions starts running"), Cursor.GetProgress() == EEcoPlanProgress::Running);
	TestEqual(TEXT("Its first action is current"), Cursor.GetCurrentAction(), 4);
	Cursor.Advance();
	TestEqual(TEXT("After it succeeds, the second action is current"), Cursor.GetCurrentAction(), 2);
	TestEqual(TEXT("At step 1 of 3"), Cursor.GetStep(), 1);
	Cursor.Advance();
	TestEqual(TEXT("Then the third"), Cursor.GetCurrentAction(), 7);
	Cursor.Advance();
	TestTrue(TEXT("After the last action succeeds, the plan is completed"), Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("With no current action"), Cursor.GetCurrentAction(), static_cast<FEcoActionIndex>(INDEX_NONE));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCursorTest_FailEndsThePlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Cursor.FailEndsThePlan", EcoPlannerTests::TestFlags)

bool FEcoPlanCursorTest_FailEndsThePlan::RunTest(const FString& Parameters)
{
	FEcoPlanActionIndices Plan;
	Plan.Append({ 1, 3 });
	FEcoPlanCursor Cursor(Plan);

	// Past the first step, so a step that fell back to 0 shows.
	Cursor.Advance();
	Cursor.Fail();

	TestTrue(TEXT("A failed action fails the plan"), Cursor.GetProgress() == EEcoPlanProgress::Failed);
	TestEqual(TEXT("A failed plan has no current action"), Cursor.GetCurrentAction(), static_cast<FEcoActionIndex>(INDEX_NONE));
	TestEqual(TEXT("It remembers the step that failed, for the debugger"), Cursor.GetStep(), 1);
	Cursor.Advance();
	TestTrue(TEXT("Advancing a failed plan does not revive it"), Cursor.GetProgress() == EEcoPlanProgress::Failed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCursorTest_FinishedPlanIgnoresMoreCalls, EcoPlannerTests::FTestBase, "EcoSim.Planner.Cursor.FinishedPlanIgnoresMoreCalls", EcoPlannerTests::TestFlags)

bool FEcoPlanCursorTest_FinishedPlanIgnoresMoreCalls::RunTest(const FString& Parameters)
{
	FEcoPlanActionIndices Plan;
	Plan.Add(5);
	FEcoPlanCursor Cursor(Plan);
	Cursor.Advance();

	Cursor.Advance();
	Cursor.Fail();

	TestTrue(TEXT("A completed plan stays completed: a late failure report does not change it"), Cursor.GetProgress() == EEcoPlanProgress::Completed);
	TestEqual(TEXT("And its step does not run past the end"), Cursor.GetStep(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoPlanCursorTest_KeepsWholePlan, EcoPlannerTests::FTestBase, "EcoSim.Planner.Cursor.KeepsWholePlan", EcoPlannerTests::TestFlags)

bool FEcoPlanCursorTest_KeepsWholePlan::RunTest(const FString& Parameters)
{
	FEcoPlanActionIndices Plan;
	Plan.Append({ 4, 2, 7 });
	FEcoPlanCursor Cursor(Plan);
	Cursor.Advance();

	// The steps already done stay listed, so a debugger can show the whole plan with the current step marked.
	TestTrue(TEXT("The plan's actions are listed in order, the finished step included"), TArray<FEcoActionIndex>(Cursor.GetActions()) == TArray<FEcoActionIndex>({ 4, 2, 7 }));
	TestTrue(TEXT("A cursor with no plan lists none"), FEcoPlanCursor().GetActions().IsEmpty());
	return true;
}

#endif
