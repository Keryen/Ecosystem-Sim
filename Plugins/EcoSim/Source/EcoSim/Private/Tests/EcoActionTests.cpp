// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_Wait.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoGoalDefinition.h"
#include "EcoPriorityCurve.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "Misc/AutomationTest.h"
#include "StructUtils/InstancedStruct.h"
#include "Tests/EnsureScope.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_FailureWithoutReasonIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.FailureWithoutReasonIsReported", EcoSimTests::TestFlags)

bool FEcoActionTest_FailureWithoutReasonIsReported::RunTest(const FString& Parameters)
{
	// Handles only the missing-reason ensure, so any other still fails the test.
	// It fires once per session, so its count is not checked.
	const FEnsureScope MissingReason([](const FEnsureHandlerArgs& Args) { return FCString::Strstr(Args.Message, TEXT("without a reason")) != nullptr; });
	const FEcoActionResult Silent = FEcoActionResult::Failed(NAME_None);

	TestTrue(TEXT("A failure without a reason is reported but still fails, so the plan stops"), Silent.Status == EEcoActionStatus::Failed);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_BaseActionSucceedsOnFirstTick, EcoSimTests::FTestBase, "EcoSim.Actions.BaseActionSucceedsOnFirstTick", EcoSimTests::TestFlags)

bool FEcoActionTest_BaseActionSucceedsOnFirstTick::RunTest(const FString& Parameters)
{
	const FEcoAction Instant;
	FEcoAgentState Rabbit;
	FInstancedStruct NoData;
	FEcoActionContext Context{ Rabbit, NoData, nullptr, 0.0 };

	TestNull(TEXT("The base action needs no data while it runs"), Instant.GetInstanceDataType());
	TestTrue(TEXT("Starting it reports Running"), Instant.Start(Context).Status == EEcoActionStatus::Running);
	TestTrue(TEXT("Its first tick succeeds: an action with no behaviour of its own completes at once"), Instant.Tick(Context, 0.1f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_FailureCarriesItsReason, EcoSimTests::FTestBase, "EcoSim.Actions.FailureCarriesItsReason", EcoSimTests::TestFlags)

bool FEcoActionTest_FailureCarriesItsReason::RunTest(const FString& Parameters)
{
	const FEcoActionResult Gone = FEcoActionResult::Failed(TEXT("TargetGone"));
	const FEcoActionResult Done = FEcoActionResult::Succeeded();

	TestTrue(TEXT("A failure reports Failed"), Gone.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("And says why, for the debugger"), Gone.Reason, FName(TEXT("TargetGone")));
	TestFalse(TEXT("Without blaming the target"), Gone.bTargetFailed);
	TestTrue(TEXT("A success has no reason"), Done.Reason.IsNone());

	const FEcoActionResult Blocked = FEcoActionResult::TargetFailed(TEXT("NoPath"));
	TestTrue(TEXT("A failure of the target is a failure that blames it"), Blocked.Status == EEcoActionStatus::Failed && Blocked.bTargetFailed);
	TestEqual(TEXT("With its reason too"), Blocked.Reason, FName(TEXT("NoPath")));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_WaitSucceedsAfterItsSeconds, EcoSimTests::FTestBase, "EcoSim.Actions.WaitSucceedsAfterItsSeconds", EcoSimTests::TestFlags)

bool FEcoActionTest_WaitSucceedsAfterItsSeconds::RunTest(const FString& Parameters)
{
	FEcoAction_Wait Rest;
	Rest.Seconds = 2.f;

	FInstancedStruct Data;
	Data.InitializeAs(Rest.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 10.0 };

	TestTrue(TEXT("Waiting keeps its start time in per-creature data"), Data.IsValid());
	TestTrue(TEXT("Starting a wait reports Running"), Rest.Start(Context).Status == EEcoActionStatus::Running);
	Context.Now = 11.0;
	TestTrue(TEXT("One second in, it is still waiting"), Rest.Tick(Context, 1.f).Status == EEcoActionStatus::Running);
	Context.Now = 12.0;
	TestTrue(TEXT("After its two seconds, it succeeds"), Rest.Tick(Context, 1.f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_WaitOfZeroSecondsSucceedsAtStart, EcoSimTests::FTestBase, "EcoSim.Actions.WaitOfZeroSecondsSucceedsAtStart", EcoSimTests::TestFlags)

bool FEcoActionTest_WaitOfZeroSecondsSucceedsAtStart::RunTest(const FString& Parameters)
{
	FEcoAction_Wait Blink;
	Blink.Seconds = 0.f;

	FInstancedStruct Data;
	Data.InitializeAs(Blink.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 5.0 };

	TestTrue(TEXT("A wait of 0 seconds succeeds as soon as it starts"), Blink.Start(Context).Status == EEcoActionStatus::Succeeded);
	return true;
}

#if WITH_METADATA

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_PickersOfferOnlyRealActions, EcoSimTests::FTestBase, "EcoSim.Actions.PickersOfferOnlyRealActions", EcoSimTests::TestFlags)

bool FEcoActionTest_PickersOfferOnlyRealActions::RunTest(const FString& Parameters)
{
	// The editor's struct pickers skip any struct with Hidden metadata (SInstancedStructPicker.cpp).
	static const FName Hidden(TEXT("Hidden"));

	TestTrue(TEXT("The base action, which does nothing, is hidden from every picker"), FEcoAction::StaticStruct()->HasMetaData(Hidden));
	TestTrue(TEXT("So is the test action, which the editor compiles"), FEcoTestAction::StaticStruct()->HasMetaData(Hidden));
	TestTrue(TEXT("And its instance data"), FEcoTestActionInstanceData::StaticStruct()->HasMetaData(Hidden));
	TestFalse(TEXT("Wait is offered: a child does not inherit its base's Hidden"), FEcoAction_Wait::StaticStruct()->HasMetaData(Hidden));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_FactPickersOfferOnlyFacts, EcoSimTests::FTestBase, "EcoSim.Actions.FactPickersOfferOnlyFacts", EcoSimTests::TestFlags)

bool FEcoActionTest_FactPickersOfferOnlyFacts::RunTest(const FString& Parameters)
{
	// The editor's tag pickers show only the tags under a property's Categories metadata, or every tag without it.
	const auto TestOffersOnlyFacts = [this](const UScriptStruct* const Struct, const FName Name)
	{
		const FProperty* const Property = Struct->FindPropertyByName(Name);
		TestEqual(FString::Printf(TEXT("%s offers only tags under Fact"), *Name.ToString()), Property ? Property->GetMetaData(TEXT("Categories")) : FString(), FString(TEXT("Fact")));
	};

	TestOffersOnlyFacts(FEcoAction::StaticStruct(), GET_MEMBER_NAME_CHECKED(FEcoAction, PreconditionsTrue));
	TestOffersOnlyFacts(FEcoAction::StaticStruct(), GET_MEMBER_NAME_CHECKED(FEcoAction, PreconditionsFalse));
	TestOffersOnlyFacts(FEcoAction::StaticStruct(), GET_MEMBER_NAME_CHECKED(FEcoAction, EffectsTrue));
	TestOffersOnlyFacts(FEcoAction::StaticStruct(), GET_MEMBER_NAME_CHECKED(FEcoAction, EffectsFalse));
	TestOffersOnlyFacts(FEcoGoalDefinition::StaticStruct(), GET_MEMBER_NAME_CHECKED(FEcoGoalDefinition, RequiredFacts));
	return true;
}

#endif

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoActionTest_PriorityCurveMapsItsRanges, EcoSimTests::FTestBase, "EcoSim.Actions.PriorityCurveMapsItsRanges", EcoSimTests::TestFlags)

bool FEcoActionTest_PriorityCurveMapsItsRanges::RunTest(const FString& Parameters)
{
	FEcoPriorityCurve Curve{ .InputRange = FFloatInterval(100.f, 300.f), .OutputRange = FFloatInterval(2.f, 6.f) };
	TestEqual(TEXT("The output's Min goes with the input's Min"), Curve.Evaluate(100.f), 2.f);
	TestEqual(TEXT("Its Max with the input's Max"), Curve.Evaluate(300.f), 6.f);
	TestEqual(TEXT("A straight line between them"), Curve.Evaluate(150.f), 3.f);
	TestEqual(TEXT("Below the input, the output's Min"), Curve.Evaluate(-50.f), 2.f);
	TestEqual(TEXT("Above it, the output's Max"), Curve.Evaluate(5000.f), 6.f);

	Curve.OutputRange = FFloatInterval(6.f, 2.f);
	TestEqual(TEXT("With Min above Max, the priority falls"), Curve.Evaluate(150.f), 5.f);
	TestEqual(TEXT("Down to Max"), Curve.Evaluate(5000.f), 2.f);

	Curve.CurveType = EAlphaBlendOption::ExpOut;
	TestTrue(TEXT("Exponential Out changes most near the input's Min"), Curve.Evaluate(150.f) < 4.f && Curve.Evaluate(150.f) > 2.f);
	Curve.CurveType = EAlphaBlendOption::ExpIn;
	TestTrue(TEXT("Exponential In changes most near its Max"), Curve.Evaluate(250.f) > 4.f && Curve.Evaluate(250.f) < 6.f);
	TestTrue(TEXT("Every curve type meets both ends"), Curve.Evaluate(100.f) == 6.f && Curve.Evaluate(300.f) == 2.f);

	Curve.CurveType = EAlphaBlendOption::CircularIn;
	TestTrue(TEXT("And stays at them outside the input range"), Curve.Evaluate(-5000.f) == 6.f && Curve.Evaluate(5000.f) == 2.f);

	// Volatile, so the compiler does not work the range out in advance
	// and report the division by 0 that Evaluate avoids.
	const volatile float Step = 200.f;
	Curve.InputRange = FFloatInterval(Step, Step);
	TestTrue(TEXT("An input range of one value steps there"), Curve.Evaluate(199.f) == 6.f && Curve.Evaluate(200.f) == 2.f);
	return true;
}

#endif
