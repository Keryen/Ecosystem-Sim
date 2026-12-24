// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "AIController.h"
#include "Actions/EcoAction_MoveToTarget.h"
#include "Actions/EcoAction_Wander.h"
#include "EcoAction.h"
#include "EcoAgentPlanning.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoGoalDefinition.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoNeedDefinition.h"
#include "EcoSimSubsystem.h"
#include "EcoSimTests.h"
#include "EcoTestAction.h"
#include "EcoTestEffect.h"
#include "EcoTestLocomotion.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "NativeGameplayTags.h"
#include "Navigation/PathFollowingComponent.h"
#include "StructUtils/InstancedStruct.h"
#include "Targets/EcoTargetList.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_Plant, "Target.Test.MoveToTarget.Plant");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_Water, "Target.Test.MoveToTarget.Water");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_AtFood, "Fact.Test.MoveToTarget.AtFood");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_AtWater, "Fact.Test.MoveToTarget.AtWater");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_GoalEat, "Goal.Test.MoveToTarget.Eat");
	UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_MoveToTargetTest_Hunger, "Need.Test.MoveToTarget.Hunger");
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_WalksToTheStoredLocation, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.WalksToTheStoredLocation", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_WalksToTheStoredLocation::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// The actor stands at the world's origin, away from where its target is stored.
	const FVector Stored(300.0, 200.0, 0.0);
	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = Stored, .Actor = TestWorld.World->SpawnActor<AActor>() });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAction_MoveToTarget GoToFood;
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Clover };

	TestTrue(TEXT("Starting reports Running"), GoToFood.Start(Context).Status == EEcoActionStatus::Running);
	if (!TestEqual(TEXT("Start orders the move at once"), Legs->Requests.Num(), 1))
	{
		return true;
	}

	const FEcoMoveRequest& Order = Legs->Requests[0];
	TestEqual(TEXT("To where the target is stored"), Order.Location, Stored);
	TestFalse(TEXT("Not to its actor"), Order.HasTargetActor());
	TestFalse(TEXT("Arrival uses the locomotion's default radius"), Order.AcceptanceRadius.IsSet());

	TestTrue(TEXT("On its way, it keeps running"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Running);
	TestTrue(TEXT("However long the walk"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Running);
	Legs->Arrive(Legs->Moves[0]);
	TestTrue(TEXT("Arriving succeeds"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Succeeded);
	TestEqual(TEXT("With one order for the whole walk"), Legs->Requests.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ANewTargetGetsANewMove, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ANewTargetGetsANewMove", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ANewTargetGetsANewMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoTargetHandle Dandelion = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(0.0, 500.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAction_MoveToTarget GoToFood;
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Clover };
	GoToFood.Start(Context);

	Context.TargetHandle = Dandelion;
	TestTrue(TEXT("Given another target on its way, it keeps running"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Running);
	if (!TestEqual(TEXT("And orders a second move"), Legs->Requests.Num(), 2))
	{
		return true;
	}

	TestEqual(TEXT("To the new target"), Legs->Requests[1].Location, FVector(0.0, 500.0, 0.0));
	GoToFood.Tick(Context, 0.1f);
	TestEqual(TEXT("Once only"), Legs->Requests.Num(), 2);
	Legs->Arrive(Legs->Moves[1]);
	TestTrue(TEXT("It succeeds when the second move arrives"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_AMovedTargetGetsANewMove, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.AMovedTargetGetsANewMove", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_AMovedTargetGetsANewMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// Stored at the world's origin first, which must get its order like any other place.
	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector::ZeroVector });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAction_MoveToTarget GoToFood;
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Clover };
	GoToFood.Start(Context);

	// As when its actor moves and calls Update Location: the handle stays the same.
	Simulation->SetTargetLocation(Clover, FVector(300.0, 900.0, 0.0));
	TestTrue(TEXT("When its target is moved on its way, it keeps running"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Running);
	if (!TestEqual(TEXT("And orders a second move"), Legs->Requests.Num(), 2))
	{
		return true;
	}

	TestEqual(TEXT("To where the target is stored now"), Legs->Requests[1].Location, FVector(300.0, 900.0, 0.0));
	GoToFood.Tick(Context, 0.1f);
	TestEqual(TEXT("Once only"), Legs->Requests.Num(), 2);
	Legs->Arrive(Legs->Moves[1]);
	TestTrue(TEXT("It succeeds when the second move arrives"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Succeeded);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_FailsWithTheReason, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.FailsWithTheReason", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_FailsWithTheReason::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoTargetHandle Eaten = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(500.0, 0.0, 0.0) });
	Simulation->RemoveTarget(Eaten);
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAction_MoveToTarget GoToFood;
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;

	FEcoActionContext Rooted{ Rabbit, Data, Simulation, 0.0, nullptr, Clover };
	TestEqual(TEXT("With no locomotion it fails, saying so"), GoToFood.Start(Rooted).Reason, EcoMoveFailure::NoLocomotion);
	GoToFood.End(Rooted, EEcoActionEnd::Failed);

	FEcoActionContext Aimless{ Rabbit, Data, Simulation, 0.0, Legs.Get() };
	TestFalse(TEXT("Having nothing to walk with is not the target's fault"), GoToFood.Start(Rooted).bTargetFailed);
	TestEqual(TEXT("With no target it fails, saying so"), GoToFood.Start(Aimless).Reason, EcoMoveFailure::NoTarget);

	FEcoActionContext TooLate{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Eaten };
	TestEqual(TEXT("A target that no longer exists fails it too, if it is ever called with one"), GoToFood.Start(TooLate).Reason, EcoMoveFailure::TargetGone);
	FEcoActionContext NoWorld{ Rabbit, Data, nullptr, 0.0, Legs.Get(), Clover };
	TestEqual(TEXT("With no subsystem to find its target in, it fails the same way"), GoToFood.Start(NoWorld).Reason, EcoMoveFailure::TargetGone);
	TestEqual(TEXT("None of these orders a move"), Legs->Requests.Num(), 0);

	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Clover };
	GoToFood.Start(Context);
	if (!TestEqual(TEXT("With all three it orders one"), Legs->Moves.Num(), 1))
	{
		return true;
	}

	Legs->Fail(Legs->Moves[0], EcoMoveFailure::Stuck);
	const FEcoActionResult Blocked = GoToFood.Tick(Context, 0.1f);
	TestTrue(TEXT("A move that fails fails the action"), Blocked.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With the move's reason"), Blocked.Reason, EcoMoveFailure::Stuck);
	TestTrue(TEXT("Blaming the target it got stuck on the way to"), Blocked.bTargetFailed);
	TestEqual(TEXT("And no second try"), Legs->Requests.Num(), 1);

	Data.InitializeAs(GoToFood.GetInstanceDataType());
	Legs->Refusal = EcoMoveFailure::NoPath;
	const FEcoActionResult Refused = GoToFood.Start(Context);
	TestTrue(TEXT("A move refused as it is ordered fails the action in the same call"), Refused.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With the refusal's reason"), Refused.Reason, EcoMoveFailure::NoPath);
	TestTrue(TEXT("Blaming the target no path leads to"), Refused.bTargetFailed);

	Data.InitializeAs(GoToFood.GetInstanceDataType());
	Legs->Refusal = EcoMoveFailure::Interrupted;
	const FEcoActionResult Interrupted = GoToFood.Start(Context);
	TestTrue(TEXT("A move something else ended fails the action without blaming the target"), Interrupted.Status == EEcoActionStatus::Failed && !Interrupted.bTargetFailed);

	for (const FName Reason : { EcoNavMeshFailure::OffNavMesh, EcoNavMeshFailure::MovementLocked })
	{
		Data.InitializeAs(GoToFood.GetInstanceDataType());
		Legs->Refusal = Reason;
		const FEcoActionResult OfTheAgent = GoToFood.Start(Context);
		TestTrue(TEXT("So does a move refused because of the agent"), OfTheAgent.Status == EEcoActionStatus::Failed && !OfTheAgent.bTargetFailed && OfTheAgent.Reason == Reason);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_EndStopsItsMove, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.EndStopsItsMove", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_EndStopsItsMove::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FEcoAction_MoveToTarget GoToFood;
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs.Get(), Clover };
	GoToFood.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return true;
	}

	// As when the target is lost: End finds nothing under its handle.
	Simulation->RemoveTarget(Clover);
	GoToFood.End(Context, EEcoActionEnd::Aborted);

	TestEqual(TEXT("Ending the action stops the move it ordered, though its target is gone"), Legs->Stops, Legs->Moves);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_MoveEffectLastsTheWalk, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.MoveEffectLastsTheWalk", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_MoveEffectLastsTheWalk::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UEcoSimSubsystem* const Simulation = TestWorld.World->GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	UAbilitySystemComponent& ASC = EcoSimTests::SpawnWithAbilitySystem(*this, *TestWorld.World);
	UEcoFakeLocomotion* const Legs = NewObject<UEcoFakeLocomotion>(ASC.GetOwner());
	const auto CountEffects = [&ASC] { return ASC.GetGameplayEffectCount(UEcoTestMoveEffect::StaticClass(), nullptr); };
	const FEcoTargetHandle Clover = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(300.0, 0.0, 0.0) });
	FEcoAction_MoveToTarget GoToFood;
	GoToFood.MoveEffect = UEcoTestMoveEffect::StaticClass();
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState Rabbit;
	Rabbit.ASC = &ASC;
	FEcoActionContext Context{ Rabbit, Data, Simulation, 0.0, Legs, Clover };

	Legs->Refusal = EcoMoveFailure::NoPath;
	GoToFood.Start(Context);
	TestEqual(TEXT("A refused move applies no effect: the creature never walks"), CountEffects(), 0);
	GoToFood.End(Context, EEcoActionEnd::Failed);

	Legs->Refusal = NAME_None;
	Legs->bArrivesAtOnce = true;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	GoToFood.Start(Context);
	TestEqual(TEXT("Nor does a creature already at its target"), CountEffects(), 0);
	GoToFood.End(Context, EEcoActionEnd::Succeeded);

	Legs->bArrivesAtOnce = false;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	GoToFood.Start(Context);
	TestEqual(TEXT("Setting off applies the effect"), CountEffects(), 1);
	TestTrue(TEXT("So the creature has the tag it grants"), ASC.HasMatchingGameplayTag(TAG_EffectTest_Walking));
	Simulation->SetTargetLocation(Clover, FVector(300.0, 900.0, 0.0));
	GoToFood.Tick(Context, 0.1f);
	TestEqual(TEXT("Turning to a new destination does not apply it again"), CountEffects(), 1);

	Legs->Arrive(Legs->GetLatestMove());
	TestTrue(TEXT("It arrives"), GoToFood.Tick(Context, 0.1f).Status == EEcoActionStatus::Succeeded);
	GoToFood.End(Context, EEcoActionEnd::Succeeded);
	TestEqual(TEXT("Arriving takes the effect away"), CountEffects(), 0);
	TestFalse(TEXT("And its tag with it"), ASC.HasMatchingGameplayTag(TAG_EffectTest_Walking));

	// As when the agent's locomotion is destroyed while it walks.
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	GoToFood.Start(Context);
	TestEqual(TEXT("Another walk applies it again"), CountEffects(), 1);
	Context.Locomotion = nullptr;
	GoToFood.End(Context, EEcoActionEnd::Aborted);
	TestEqual(TEXT("An interrupted walk takes it away too"), CountEffects(), 0);

	Context.Locomotion = Legs;
	GoToFood.MoveEffect = UEcoTestTimedEffect::StaticClass();

	// The component can belong to another actor than the agent it acts for.
	AActor* const Body = TestWorld.World->SpawnActor<AActor>();
	ASC.InitAbilityActorInfo(ASC.GetOwner(), Body);
	AddExpectedMessagePlain(FString::Printf(TEXT("%s's Move Effect EcoTestTimedEffect is not Infinite"), *Body->GetActorNameOrLabel()), ELogVerbosity::Warning);
	for (int32 Walk = 0; Walk < 2; ++Walk)
	{
		Data.InitializeAs(GoToFood.GetInstanceDataType());
		GoToFood.Start(Context);
		TestEqual(TEXT("An effect that ends by itself is applied, and the log warns once per creature"), ASC.GetGameplayEffectCount(UEcoTestTimedEffect::StaticClass(), nullptr), 1);
		GoToFood.End(Context, EEcoActionEnd::Aborted);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_DistanceAddsToItsCost, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.DistanceAddsToItsCost", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_DistanceAddsToItsCost::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit;
	const FEcoActionCostContext Near{ .State = Rabbit, .TargetDistance = 500.0 };
	const FEcoActionCostContext Far{ .State = Rabbit, .TargetDistance = 2000.0 };

	FEcoAction_MoveToTarget GoToFood;
	TestEqual(TEXT("By default, 5 m add half a point"), GoToFood.GetExtraCost(Near), 0.5f);
	TestEqual(TEXT("And 20 m add two"), GoToFood.GetExtraCost(Far), 2.f);
	GoToFood.CostPerDistance = 0.01f;
	TestEqual(TEXT("The designer sets how much each centimetre adds"), GoToFood.GetExtraCost(Near), 5.f);
	GoToFood.CostPerDistance = 0.f;
	TestEqual(TEXT("At 0, distance adds nothing"), GoToFood.GetExtraCost(Far), 0.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_NearerTargetsRankHigher, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.NearerTargetsRankHigher", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_NearerTargetsRankHigher::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit;
	const FEcoTarget Clover;
	FEcoAction_MoveToTarget GoToFood;
	const auto PriorityAt = [&](const double Distance) { return GoToFood.GetTargetPriority({ .State = Rabbit, .Target = Clover, .Distance = Distance }); };

	TestTrue(TEXT("Nearer is better up to the default Sense Range"), PriorityAt(100.0) > PriorityAt(200.0) && PriorityAt(200.0) > PriorityAt(1000.0) && PriorityAt(1000.0) > PriorityAt(2000.0));
	TestTrue(TEXT("Half as far beats the default Target Inertia"), PriorityAt(500.0) > FEcoGoalDefinition().TargetInertia * PriorityAt(1000.0));
	TestEqual(TEXT("Within a metre, every target is as good"), PriorityAt(0.0), PriorityAt(100.0));
	GoToFood.CostPerDistance = 0.f;
	TestTrue(TEXT("Whatever distance costs, nearer is better"), PriorityAt(250.0) > PriorityAt(500.0));
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_TheCurveSetsThePriority, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.TheCurveSetsThePriority", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_TheCurveSetsThePriority::RunTest(const FString& Parameters)
{
	const FEcoAgentState Rabbit;
	const FEcoTarget Clover;
	FEcoAction_MoveToTarget GoToFood;
	const auto PriorityAt = [&](const double Distance) { return GoToFood.GetTargetPriority({ .State = Rabbit, .Target = Clover, .Distance = Distance }); };

	GoToFood.PriorityByDistance = { .InputRange = FFloatInterval(0.f, 1000.f), .OutputRange = FFloatInterval(4.f, 2.f) };
	TestEqual(TEXT("The curve set on the action gives the priority of the distance"), PriorityAt(500.0), 3.f);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_NoTargetKindsIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.NoTargetKindsIsReported", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_NoTargetKindsIsReported::RunTest(const FString& Parameters)
{
	FEcoAction_MoveToTarget GoToFood;
	GoToFood.Label = TEXT("GoToFood");
	GoToFood.TargetKinds.AddTag(TAG_MoveToTargetTest_Plant);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoToFood));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_Wander>());
	FEcoAgentPlanning Planning;

	// A warning the test does not expect fails it, so this build must log none.
	Planning.Build(Rabbit);

	FEcoAction_MoveToTarget GoNowhere;
	GoNowhere.Label = TEXT("GoNowhere");
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoNowhere));

	// An empty tag names no kind, so a set of only empty tags is no set.
	FEcoAction_MoveToTarget GoAstray;
	GoAstray.Label = TEXT("GoAstray");
	GoAstray.TargetKinds.AddTagFast(FGameplayTag());
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoAstray));
	AddExpectedMessagePlain(TEXT("action GoNowhere needs a target but has no Target Kinds"), ELogVerbosity::Warning);
	AddExpectedMessagePlain(TEXT("action GoAstray needs a target but has no Target Kinds"), ELogVerbosity::Warning);
	Planning.Build(Rabbit);
	return true;
}

namespace
{
	/** A Move To Target to targets of Kind, with this arrival fact. */
	FEcoAction_MoveToTarget MakeMoveTo(const FGameplayTag& Kind, const FGameplayTag& ArrivalFact)
	{
		FEcoAction_MoveToTarget Move;
		Move.TargetKinds.AddTag(Kind);
		Move.ArrivalFact = ArrivalFact;
		return Move;
	}
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ArrivalFactIsAnEffect, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ArrivalFactIsAnEffect", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ArrivalFactIsAnEffect::RunTest(const FString& Parameters)
{
	// The move to the water also lists its fact as an effect, which changes nothing.
	FEcoAction_MoveToTarget GoToWater = MakeMoveTo(TAG_MoveToTargetTest_Water, TAG_MoveToTargetTest_AtWater);
	GoToWater.EffectsTrue.AddTag(TAG_MoveToTargetTest_AtWater);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoToWater));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, FGameplayTag())));
	Rabbit.ExclusiveFactGroups.AddTag(TAG_MoveToTargetTest_AtFood.GetTag().RequestDirectParent());
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);

	const FEcoFactId AtFood = Planning.Registry.Find(TAG_MoveToTargetTest_AtFood);
	const FEcoFactId AtWater = Planning.Registry.Find(TAG_MoveToTargetTest_AtWater);
	TestTrue(TEXT("The arrival fact becomes a fact"), AtFood != INDEX_NONE);
	TestEqual(TEXT("The planner reads that the move makes it true"), Planning.Actions[0].EffectsTrue, TArray<FEcoFactId>{ AtFood });
	TestEqual(TEXT("And the others of its exclusive group false"), Planning.Actions[0].EffectsFalse, TArray<FEcoFactId>{ AtWater });
	TestEqual(TEXT("Also listed as an effect, it counts once"), Planning.Actions[1].EffectsTrue, TArray<FEcoFactId>{ AtWater });
	TestEqual(TEXT("A move without one has no effect of its own"), Planning.Actions[2].EffectsTrue.Num(), 0);
	if (TestEqual(TEXT("Each arrival fact is kept once"), Planning.ArrivalFacts.Num(), 2))
	{
		TestTrue(TEXT("The food's follows the plants"), Planning.ArrivalFacts[0].Fact == AtFood && Planning.ArrivalFacts[0].TargetKinds == Planning.ActionTargetKinds[0]);
		TestTrue(TEXT("The water's follows the water"), Planning.ArrivalFacts[1].Fact == AtWater && Planning.ArrivalFacts[1].TargetKinds == Planning.ActionTargetKinds[1]);
		TestTrue(TEXT("Which are two different sets"), Planning.ActionTargetKinds[0] != Planning.ActionTargetKinds[1]);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_OneArrivalFactForTwoSetsIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.OneArrivalFactForTwoSetsIsReported", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_OneArrivalFactForTwoSetsIsReported::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	FEcoAgentPlanning Planning;

	// Two ways to walk to the same kinds share one fact; a warning the test does not expect fails it.
	Planning.Build(Rabbit);
	TestEqual(TEXT("Two moves to the same kinds share one arrival fact"), Planning.ArrivalFacts.Num(), 1);

	FEcoAction_MoveToTarget GoToWater = MakeMoveTo(TAG_MoveToTargetTest_Water, TAG_MoveToTargetTest_AtFood);
	GoToWater.Label = TEXT("GoToWater");
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoToWater));
	AddExpectedMessagePlain(TEXT("action GoToWater gives other Target Kinds the arrival fact Fact.Test.MoveToTarget.AtFood"), ELogVerbosity::Warning);
	Planning.Build(Rabbit);
	if (TestEqual(TEXT("A move to other kinds does not get the same fact too"), Planning.ArrivalFacts.Num(), 1))
	{
		TestEqual(TEXT("It keeps following the first kinds that named it"), Planning.ArrivalFacts[0].TargetKinds, 0);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ArrivalFactWithNoKindsFollowsNothing, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ArrivalFactWithNoKindsFollowsNothing", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ArrivalFactWithNoKindsFollowsNothing::RunTest(const FString& Parameters)
{
	FEcoAction_MoveToTarget GoNowhere;
	GoNowhere.Label = TEXT("GoNowhere");
	GoNowhere.ArrivalFact = TAG_MoveToTargetTest_AtFood;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoNowhere));
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	AddExpectedMessagePlain(TEXT("action GoNowhere needs a target but has no Target Kinds"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;

	// The second move must not be reported as naming other kinds: that warning would fail the test.
	Planning.Build(Rabbit);
	if (TestEqual(TEXT("A move with no kinds has no selection for its fact to follow"), Planning.ArrivalFacts.Num(), 1))
	{
		TestEqual(TEXT("So the fact follows the move that has them"), Planning.ArrivalFacts[0].TargetKinds, Planning.ActionTargetKinds[1]);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ArrivalFactNothingSetsIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ArrivalFactNothingSetsIsReported", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ArrivalFactNothingSetsIsReported::RunTest(const FString& Parameters)
{
	// Unlike Move To Target, this action type does not say that it needs a target.
	FEcoTestAction Teleport;
	Teleport.Label = TEXT("Teleport");
	Teleport.ArrivalFact = TAG_MoveToTargetTest_AtFood;
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Teleport));
	AddExpectedMessagePlain(TEXT("action Teleport has the arrival fact Fact.Test.MoveToTarget.AtFood but no Target Kinds"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	TestEqual(TEXT("With no kinds there is no selection for the fact to follow"), Planning.ArrivalFacts.Num(), 0);

	// With kinds the fact is set at each selection; a warning the test does not expect fails it.
	Teleport.TargetKinds.AddTag(TAG_MoveToTargetTest_Plant);
	Rabbit.Actions = { TInstancedStruct<FEcoAction>::Make<FEcoTestAction>(Teleport) };
	Planning.Build(Rabbit);
	TestEqual(TEXT("With kinds it follows them"), Planning.ArrivalFacts.Num(), 1);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ArrivalFactMadeFalseIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ArrivalFactMadeFalseIsReported", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ArrivalFactMadeFalseIsReported::RunTest(const FString& Parameters)
{
	// The arrival fact is a true effect, though Effects True does not list it.
	FEcoAction_MoveToTarget GoToFood = MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood);
	GoToFood.Label = TEXT("GoToFood");
	GoToFood.EffectsFalse.AddTag(TAG_MoveToTargetTest_AtFood);
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoToFood));
	AddExpectedMessagePlain(TEXT("action GoToFood makes Fact.Test.MoveToTarget.AtFood both true and false; true wins"), ELogVerbosity::Warning);
	FEcoAgentPlanning Planning;
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ArrivalFactOfANeedIsReported, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ArrivalFactOfANeedIsReported", EcoSimTests::TestFlags)

bool FEcoMoveToTargetTest_ArrivalFactOfANeedIsReported::RunTest(const FString& Parameters)
{
	FEcoAgentDefinitions Rabbit;
	Rabbit.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	FEcoNeedDefinition& Hunger = Rabbit.Needs.AddDefaulted_GetRef();
	Hunger.Tag = TAG_MoveToTargetTest_Hunger;
	Hunger.SatisfiedFact = TAG_MoveToTargetTest_AtWater;
	FEcoAgentPlanning Planning;

	// A need with a fact of its own is right; a warning the test does not expect fails it.
	Planning.Build(Rabbit);

	Hunger.SatisfiedFact = TAG_MoveToTargetTest_AtFood;
	AddExpectedMessagePlain(TEXT("need Need.Test.MoveToTarget.Hunger has the Satisfied Fact Fact.Test.MoveToTarget.AtFood, which is also an action's arrival fact"), ELogVerbosity::Warning);
	Planning.Build(Rabbit);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_WalksToTheNearestOnTheNavMesh, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.WalksToTheNearestOnTheNavMesh", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoMoveToTargetTest_WalksToTheNearestOnTheNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoSimSubsystem* const Simulation = World.GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FVector Near(600.0, 0.0, 0.0);
	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(-1200.0, 0.0, 0.0) });
	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = Near });
	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Water.GetTag(), .Location = FVector(0.0, 300.0, 0.0) });

	FEcoAction_MoveToTarget GoToFood;
	GoToFood.TargetKinds.AddTag(TAG_MoveToTargetTest_Plant);
	GoToFood.ArrivalFact = TAG_MoveToTargetTest_AtFood;
	GoToFood.MoveEffect = UEcoTestMoveEffect::StaticClass();
	FEcoAgentDefinitions Definitions;
	Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(GoToFood));
	FEcoGoalDefinition& Eat = Definitions.Goals.AddDefaulted_GetRef();
	Eat.Tag = TAG_MoveToTargetTest_GoalEat;
	Eat.RequiredFacts.AddTag(TAG_MoveToTargetTest_AtFood);

	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0));
	UAbilitySystemComponent& ASC = EcoSimTests::AddAbilitySystem(*this, *Legs->GetOwner());
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(Definitions, Legs, &ASC, Legs->GetOwner());
	const auto IsWalking = [&ASC] { return ASC.HasMatchingGameplayTag(TAG_EffectTest_Walking); };
	const auto IsAtFood = [Simulation, Rabbit]
	{
		const FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
		return State && State->Planning.Facts.Get(State->Planning.Registry.Find(TAG_MoveToTargetTest_AtFood));
	};

	TestTrue(TEXT("The creature plans and sets off, which applies its Move Effect"), NavWorld.TickUntil(IsWalking, 5.0));
	TestTrue(TEXT("It arrives, which makes its fact true"), NavWorld.TickUntil(IsAtFood, 10.0));
	TestFalse(TEXT("And ends the effect"), IsWalking());
	const FVector Stands = CastChecked<APawn>(Legs->GetOwner())->GetNavAgentLocation();
	TestTrue(TEXT("It stands at the nearer plant, not the farther one nor the nearer water"), FVector::Dist2D(Stands, Near) < 150.0);
	TestEqual(TEXT("After a single move order"), Legs->GetLatestMove().Value, 1u);

	// Ordered again where it stands, the move has arrived before the order returns.
	FInstancedStruct Data;
	Data.InitializeAs(GoToFood.GetInstanceDataType());
	FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
	if (TestTrue(TEXT("The creature still knows the plant it walked to"), State && State->TargetSelections.Num() == 1))
	{
		FEcoActionContext Context{ *State, Data, Simulation, World.GetTimeSeconds(), Legs, State->TargetSelections[0].TargetHandle };
		TestTrue(TEXT("A creature already at its target succeeds at once"), GoToFood.Start(Context).Status == EEcoActionStatus::Succeeded);
	}

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_StaysUntilItsTargetIsGoneOnTheNavMesh, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.StaysUntilItsTargetIsGoneOnTheNavMesh", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoMoveToTargetTest_StaysUntilItsTargetIsGoneOnTheNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoSimSubsystem* const Simulation = World.GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	// The near one is stored well above the ground, as a tall target's pivot is.
	const FVector Far(-600.0, 0.0, 0.0);
	const FEcoTargetHandle Near = Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(400.0, 0.0, 200.0) });
	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = Far });
	FEcoAgentDefinitions Definitions;
	Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	FEcoGoalDefinition& BeAtFood = Definitions.Goals.AddDefaulted_GetRef();
	BeAtFood.Tag = TAG_MoveToTargetTest_GoalEat;
	BeAtFood.RequiredFacts.AddTag(TAG_MoveToTargetTest_AtFood);
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0));
	Simulation->AddAgent(Definitions, Legs, nullptr, Legs->GetOwner());

	const auto HasArrived = [Legs](const uint32 Move)
	{
		return [Legs, Move] { return Legs->GetLatestMove().Value == Move && Legs->GetStatus(Legs->GetLatestMove()).State == EEcoMoveState::Arrived; };
	};
	TestTrue(TEXT("The creature walks to the near target"), NavWorld.TickUntil(HasArrived(1), 10.0));
	NavWorld.TickFor(3.0);
	TestEqual(TEXT("There, it orders no other move while the target exists"), Legs->GetLatestMove().Value, 1u);

	Simulation->RemoveTarget(Near);
	TestTrue(TEXT("Once the target is gone, it walks to the other one"), NavWorld.TickUntil(HasArrived(2), 10.0));
	TestTrue(TEXT("And stands there"), FVector::Dist2D(CastChecked<APawn>(Legs->GetOwner())->GetNavAgentLocation(), Far) < 150.0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ALockedAgentIsRefusedItsWalkOnTheNavMesh, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ALockedAgentIsRefusedItsWalkOnTheNavMesh", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoMoveToTargetTest_ALockedAgentIsRefusedItsWalkOnTheNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoSimSubsystem* const Simulation = World.GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(400.0, 0.0, 0.0) });
	FEcoAgentDefinitions Definitions;
	Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	FEcoGoalDefinition& BeAtFood = Definitions.Goals.AddDefaulted_GetRef();
	BeAtFood.Tag = TAG_MoveToTargetTest_GoalEat;
	BeAtFood.RequiredFacts.AddTag(TAG_MoveToTargetTest_AtFood);
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0));
	UPathFollowingComponent* const PathFollowingComponent = CastChecked<AAIController>(CastChecked<APawn>(Legs->GetOwner())->GetController())->GetPathFollowingComponent();
	PathFollowingComponent->LockResource(EAIRequestPriority::HardScript);
	const FEcoAgentHandle Rabbit = Simulation->AddAgent(Definitions, Legs, nullptr, Legs->GetOwner());
	const auto IsAtFood = [Simulation, Rabbit]
	{
		const FEcoAgentState* const State = Simulation->FindAgent(Rabbit);
		return State && State->Planning.Facts.Get(State->Planning.Registry.Find(TAG_MoveToTargetTest_AtFood));
	};

	NavWorld.TickFor(3.0);
	TestEqual(TEXT("While its movement is locked, the agent's walk fails for that"), Legs->GetStatus(Legs->GetLatestMove()).FailureReason, EcoNavMeshFailure::MovementLocked);
	TestTrue(TEXT("Its target is not blamed"), Simulation->FindAgent(Rabbit)->FailedTargets.IsEmpty());

	PathFollowingComponent->ClearResourceLock(EAIRequestPriority::HardScript);
	NavWorld.TickFor(1.0);
	TestTrue(TEXT("Once unlocked, with nothing else to do, its walk is soon accepted"), Legs->GetStatus(Legs->GetLatestMove()).State != EEcoMoveState::Failed);
	TestTrue(TEXT("It arrives"), NavWorld.TickUntil(IsAtFood, 10.0));
	const FEcoMoveId Walk = Legs->GetLatestMove();

	// As an animation played at the target does.
	PathFollowingComponent->LockResource(EAIRequestPriority::HardScript);
	NavWorld.TickFor(3.0);
	TestTrue(TEXT("Locked there, it is still at its target"), IsAtFood());
	TestTrue(TEXT("And orders no other walk"), Legs->GetLatestMove() == Walk);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoMoveToTargetTest_ChangesToANearerTargetOnTheNavMesh, EcoSimTests::FTestBase, "EcoSim.Actions.MoveToTarget.ChangesToANearerTargetOnTheNavMesh", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoMoveToTargetTest_ChangesToANearerTargetOnTheNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoSimSubsystem* const Simulation = World.GetSubsystem<UEcoSimSubsystem>();
	if (!TestNotNull(TEXT("A game world has an EcoSim subsystem"), Simulation))
	{
		return true;
	}

	const FVector Beside(0.0, 200.0, 0.0);
	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = FVector(-600.0, 0.0, 0.0) });
	FEcoAgentDefinitions Definitions;
	Definitions.Actions.Add(TInstancedStruct<FEcoAction>::Make<FEcoAction_MoveToTarget>(MakeMoveTo(TAG_MoveToTargetTest_Plant, TAG_MoveToTargetTest_AtFood)));
	FEcoGoalDefinition& BeAtFood = Definitions.Goals.AddDefaulted_GetRef();
	BeAtFood.Tag = TAG_MoveToTargetTest_GoalEat;
	BeAtFood.RequiredFacts.AddTag(TAG_MoveToTargetTest_AtFood);

	// Slow, so a re-score comes long before it arrives.
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0));
	CastChecked<ACharacter>(Legs->GetOwner())->GetCharacterMovement()->MaxWalkSpeed = 100.f;
	Simulation->AddAgent(Definitions, Legs, nullptr, Legs->GetOwner());
	TestTrue(TEXT("The creature sets off for the only plant"), NavWorld.TickUntil([Legs] { return Legs->GetLatestMove().IsValid(); }, 5.0));

	Simulation->AddTarget({ .Kind = TAG_MoveToTargetTest_Plant.GetTag(), .Location = Beside });
	TestTrue(TEXT("It arrives after a plant grew much nearer"), NavWorld.TickUntil([Legs] { return Legs->GetStatus(Legs->GetLatestMove()).State == EEcoMoveState::Arrived; }, 10.0));
	TestTrue(TEXT("At that plant"), FVector::Dist2D(CastChecked<APawn>(Legs->GetOwner())->GetNavAgentLocation(), Beside) < 150.0);
	TestEqual(TEXT("With one more move order, for the change"), Legs->GetLatestMove().Value, 2u);
	return true;
}

#endif
