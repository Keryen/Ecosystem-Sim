// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.

#include "Actions/EcoAction_Wander.h"
#include "EcoAction.h"
#include "EcoAgentState.h"
#include "EcoFakeLocomotion.h"
#include "EcoNavMeshTestWorld.h"
#include "EcoSimTests.h"
#include "EcoTestEffect.h"
#include "EcoTestLocomotion.h"
#include "Locomotion/EcoMoveTypes.h"
#include "Locomotion/EcoNavMeshLocomotionComponent.h"
#include "Misc/AutomationTest.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/StrongObjectPtr.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_FailsWithoutALocomotion, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.FailsWithoutALocomotion", EcoSimTests::TestFlags)

bool FEcoWanderTest_FailsWithoutALocomotion::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoAction_Wander Wander;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Plant;
	FEcoActionContext Context{ Plant, Data, nullptr, 0.0 };

	const FEcoActionResult Rooted = Wander.Start(Context);
	TestTrue(TEXT("A creature with no locomotion cannot wander"), Rooted.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("And the debugger says why"), Rooted.Reason, EcoMoveFailure::NoLocomotion);
	Wander.End(Context, EEcoActionEnd::Failed);
	TestEqual(TEXT("Ending it then, as the executor does, is safe"), Legs->Stops.Num(), 0);

	Context.Locomotion = Legs.Get();
	TestTrue(TEXT("With one, it starts"), Wander.Start(Context).Status == EEcoActionStatus::Running);
	Context.Locomotion = nullptr;
	const FEcoActionResult Lost = Wander.Tick(Context, 0.1f);
	TestTrue(TEXT("Losing it while wandering fails the action, as when the actor was destroyed"), Lost.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("For the same reason"), Lost.Reason, EcoMoveFailure::NoLocomotion);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_FirstMoveGoesToThePoint, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.FirstMoveGoesToThePoint", EcoSimTests::TestFlags)

bool FEcoWanderTest_FirstMoveGoesToThePoint::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FVector Clearing(300.0, 200.0, 0.0);
	Legs->Points.Add(FEcoReachablePoint{ .Location = Clearing });
	FEcoAction_Wander Wander;
	Wander.Radius = 700.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	TestTrue(TEXT("Wandering keeps its move and pause in per-creature data"), Data.IsValid());
	TestTrue(TEXT("Starting reports Running"), Wander.Start(Context).Status == EEcoActionStatus::Running);
	if (!TestEqual(TEXT("Start orders the first move at once, with no pause first"), Legs->Requests.Num(), 1))
	{
		return false;
	}

	const FEcoMoveRequest& Order = Legs->Requests[0];
	TestEqual(TEXT("The point is asked for within the action's radius"), Legs->PointRadii, TArray<float>{ 700.f });
	TestEqual(TEXT("The move goes to the point found"), Order.Location, Clearing);
	TestFalse(TEXT("Arrival uses the locomotion's default radius"), Order.AcceptanceRadius.IsSet());
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_ArrivalPausesThenMovesOn, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.ArrivalPausesThenMovesOn", EcoSimTests::TestFlags)

bool FEcoWanderTest_ArrivalPausesThenMovesOn::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	const FVector Clearing(300.0, 0.0, 0.0);
	const FVector Brook(-400.0, 100.0, 0.0);
	Legs->Points.Add(FEcoReachablePoint{ .Location = Clearing });
	Legs->Points.Add(FEcoReachablePoint{ .Location = Brook });
	FEcoAction_Wander Wander;
	Wander.MinPause = 2.f;
	Wander.MaxPause = 2.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 10.0, Legs.Get() };

	Wander.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return false;
	}

	Context.Now = 10.5;
	TestTrue(TEXT("On its way, it keeps running"), Wander.Tick(Context, 0.5f).Status == EEcoActionStatus::Running);
	Legs->Arrive(Legs->Moves[0]);
	Context.Now = 11.0;
	TestTrue(TEXT("Arriving does not succeed: wandering never does"), Wander.Tick(Context, 0.5f).Status == EEcoActionStatus::Running);
	Context.Now = 12.9;
	Wander.Tick(Context, 1.9f);
	TestEqual(TEXT("It rests for its pause before moving on"), Legs->Requests.Num(), 1);
	Context.Now = 13.0;
	TestTrue(TEXT("Then keeps running"), Wander.Tick(Context, 0.1f).Status == EEcoActionStatus::Running);
	if (!TestEqual(TEXT("Once the pause is over, it orders the next point"), Legs->Requests.Num(), 2))
	{
		return false;
	}

	TestEqual(TEXT("A new point, found again"), Legs->Requests[1].Location, Brook);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_PausesLastBetweenMinAndMax, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.PausesLastBetweenMinAndMax", EcoSimTests::TestFlags)

bool FEcoWanderTest_PausesLastBetweenMinAndMax::RunTest(const FString& Parameters)
{
	// The pause is random, so its limits are checked over many arrivals.
	constexpr int32 Arrivals = 20;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	for (int32 Point = 0; Point <= Arrivals; ++Point)
	{
		Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(100.0 * Point, 0.0, 0.0) });
	}

	FEcoAction_Wander Wander;
	Wander.MinPause = 1.f;
	Wander.MaxPause = 3.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	Wander.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return false;
	}

	int32 ShortPauses = 0;
	for (int32 Arrival = 1; Arrival <= Arrivals; ++Arrival)
	{
		Legs->Arrive(Legs->Moves.Last());
		const double ArrivedAt = Context.Now;
		Wander.Tick(Context, 0.f);
		Context.Now = ArrivedAt + 0.99;
		Wander.Tick(Context, 0.99f);
		TestEqual(TEXT("No pause is shorter than Min Pause"), Legs->Requests.Num(), Arrival);
		Context.Now = ArrivedAt + 2.0;
		Wander.Tick(Context, 1.01f);
		ShortPauses += Legs->Requests.Num() - Arrival;
		Context.Now = ArrivedAt + 3.0;
		Wander.Tick(Context, 1.f);
		TestEqual(TEXT("None is longer than Max Pause"), Legs->Requests.Num(), Arrival + 1);
	}

	// By chance, all 20 fall on the same side of the middle about once in 500,000 runs.
	TestTrue(TEXT("Some are shorter than the middle of the two and some longer"), ShortPauses > 0 && ShortPauses < Arrivals);

	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_ThirdMissingPointInARowFails, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.ThirdMissingPointInARowFails", EcoSimTests::TestFlags)

bool FEcoWanderTest_ThirdMissingPointInARowFails::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	FEcoAction_Wander Wander;
	Wander.MinPause = 1.f;
	Wander.MaxPause = 1.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	TestTrue(TEXT("A first point not found is retried"), Wander.Start(Context).Status == EEcoActionStatus::Running);
	Context.Now = 0.5;
	Wander.Tick(Context, 0.5f);
	TestEqual(TEXT("After a pause, not at once"), Legs->PointRadii.Num(), 1);
	Context.Now = 1.0;
	TestTrue(TEXT("So is a second"), Wander.Tick(Context, 0.5f).Status == EEcoActionStatus::Running);
	TestEqual(TEXT("Asked again once the pause is over"), Legs->PointRadii.Num(), 2);
	Context.Now = 2.0;
	const FEcoActionResult Third = Wander.Tick(Context, 1.f);
	TestTrue(TEXT("The third in a row fails the action"), Third.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With the reason the locomotion gave"), Third.Reason, EcoMoveFailure::NoReachablePoint);
	TestEqual(TEXT("No move was ordered"), Legs->Requests.Num(), 0);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_NoPathAndStuckAreRetriedUntilAnArrival, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.NoPathAndStuckAreRetriedUntilAnArrival", EcoSimTests::TestFlags)

bool FEcoWanderTest_NoPathAndStuckAreRetriedUntilAnArrival::RunTest(const FString& Parameters)
{
	// Without a pause, one tick sees the move end and the next one orders the next point.
	constexpr int32 Points = 6;
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	for (int32 Point = 0; Point < Points; ++Point)
	{
		Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(100.0 * Point, 0.0, 0.0) });
	}

	FEcoAction_Wander Wander;
	Wander.MinPause = 0.f;
	Wander.MaxPause = 0.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	Wander.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return false;
	}

	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::NoPath);
	TestTrue(TEXT("A point with no path is retried"), Wander.Tick(Context, 0.f).Status == EEcoActionStatus::Running);
	Wander.Tick(Context, 0.f);
	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::Stuck);
	TestTrue(TEXT("So is getting stuck"), Wander.Tick(Context, 0.f).Status == EEcoActionStatus::Running);
	Wander.Tick(Context, 0.f);
	Legs->Arrive(Legs->Moves.Last());
	Wander.Tick(Context, 0.f);
	Wander.Tick(Context, 0.f);
	TestEqual(TEXT("Each retry is a new point"), Legs->Requests.Num(), 4);

	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::NoPath);
	TestTrue(TEXT("An arrival starts the count again: this is the first failure since"), Wander.Tick(Context, 0.f).Status == EEcoActionStatus::Running);
	Wander.Tick(Context, 0.f);
	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::NoPath);
	TestTrue(TEXT("The second"), Wander.Tick(Context, 0.f).Status == EEcoActionStatus::Running);
	Wander.Tick(Context, 0.f);
	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::NoPath);
	const FEcoActionResult Third = Wander.Tick(Context, 0.f);
	TestTrue(TEXT("The third in a row fails the action"), Third.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With the last move's reason"), Third.Reason, EcoMoveFailure::NoPath);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_OtherFailuresFailAtOnce, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.OtherFailuresFailAtOnce", EcoSimTests::TestFlags)

bool FEcoWanderTest_OtherFailuresFailAtOnce::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoAction_Wander Wander;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	Wander.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return false;
	}

	Legs->Fail(Legs->Moves.Last(), EcoMoveFailure::Interrupted);
	const FEcoActionResult Interrupted = Wander.Tick(Context, 0.1f);
	TestTrue(TEXT("A move something else ended interrupts the action at once"), Interrupted.Status == EEcoActionStatus::Interrupted);
	TestEqual(TEXT("With the move's reason"), Interrupted.Reason, EcoMoveFailure::Interrupted);

	// A reason of the locomotion's own, as for an agent that is set up wrong.
	const FName NoController(TEXT("NoController"));
	Legs->Points.Add(FEcoReachablePoint{ .FailureReason = NoController });
	Data.InitializeAs(Wander.GetInstanceDataType());
	const FEcoActionResult SetUpWrong = Wander.Start(Context);
	TestTrue(TEXT("A point query that fails for a reason other than finding none fails it at once"), SetUpWrong.Status == EEcoActionStatus::Failed);
	TestEqual(TEXT("With the locomotion's reason"), SetUpWrong.Reason, NoController);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_EndStopsItsMove, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.EndStopsItsMove", EcoSimTests::TestFlags)

bool FEcoWanderTest_EndStopsItsMove::RunTest(const FString& Parameters)
{
	const TStrongObjectPtr<UEcoFakeLocomotion> Legs(NewObject<UEcoFakeLocomotion>());
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	const FEcoAction_Wander Wander;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs.Get() };

	Wander.Start(Context);
	if (!TestEqual(TEXT("Starting orders a move"), Legs->Moves.Num(), 1))
	{
		return false;
	}

	Wander.End(Context, EEcoActionEnd::Aborted);

	TestEqual(TEXT("Ending the action stops the move it ordered"), Legs->Stops, Legs->Moves);
	TestEqual(TEXT("So the creature stands still"), Legs->GetStatus(Legs->Moves[0]).FailureReason, EcoMoveFailure::Stopped);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_MoveEffectOnlyWhileItWalks, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.MoveEffectOnlyWhileItWalks", EcoSimTests::TestFlags)

bool FEcoWanderTest_MoveEffectOnlyWhileItWalks::RunTest(const FString& Parameters)
{
	const EcoSimTests::FTestWorld TestWorld;
	UAbilitySystemComponent& ASC = EcoSimTests::SpawnWithAbilitySystem(*this, *TestWorld.World);
	UEcoFakeLocomotion* const Legs = NewObject<UEcoFakeLocomotion>(ASC.GetOwner());
	Legs->Points.Init(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) }, 3);
	const auto CountEffects = [&ASC] { return ASC.GetGameplayEffectCount(UEcoTestMoveEffect::StaticClass(), nullptr); };
	FEcoAction_Wander Wander;
	Wander.MoveEffect = UEcoTestMoveEffect::StaticClass();
	Wander.MinPause = 2.f;
	Wander.MaxPause = 2.f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	Rabbit.ASC = &ASC;
	FEcoActionContext Context{ Rabbit, Data, nullptr, 0.0, Legs };

	Wander.Start(Context);
	TestEqual(TEXT("Setting off applies the effect"), CountEffects(), 1);
	Context.Now = 1.0;
	Wander.Tick(Context, 1.f);
	TestEqual(TEXT("It stays on the way"), CountEffects(), 1);
	Legs->Arrive(Legs->GetLatestMove());
	Wander.Tick(Context, 0.1f);
	TestEqual(TEXT("Arriving removes it: the creature rests"), CountEffects(), 0);

	Context.Now = 3.0;
	Wander.Tick(Context, 2.f);
	TestEqual(TEXT("The next walk applies it again"), CountEffects(), 1);
	Legs->Fail(Legs->GetLatestMove(), EcoMoveFailure::Stuck);
	Wander.Tick(Context, 0.1f);
	TestEqual(TEXT("Getting stuck removes it too"), CountEffects(), 0);

	Context.Now = 5.0;
	Wander.Tick(Context, 2.f);
	TestEqual(TEXT("And the third walk applies it"), CountEffects(), 1);
	Context.Locomotion = nullptr;
	Wander.End(Context, EEcoActionEnd::Aborted);
	TestEqual(TEXT("Ending mid-walk removes it, even once the locomotion is gone"), CountEffects(), 0);

	Data.InitializeAs(Wander.GetInstanceDataType());
	Context.Locomotion = Legs;
	Legs->Refusal = EcoMoveFailure::NoPath;
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	Wander.Start(Context);
	TestEqual(TEXT("A refused move applies nothing: the creature never walks"), CountEffects(), 0);

	Data.InitializeAs(Wander.GetInstanceDataType());
	Legs->Refusal = NAME_None;
	Legs->bArrivesAtOnce = true;
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	Wander.Start(Context);
	TestEqual(TEXT("Nor does one that arrives at once"), CountEffects(), 0);

	Data.InitializeAs(Wander.GetInstanceDataType());
	Legs->bArrivesAtOnce = false;
	Legs->Points.Add(FEcoReachablePoint{ .Location = FVector(300.0, 0.0, 0.0) });
	Wander.MoveEffect = UEcoTestTimedEffect::StaticClass();
	AddExpectedMessagePlain(TEXT("Move Effect EcoTestTimedEffect is not Infinite"), ELogVerbosity::Warning);
	Wander.Start(Context);
	Wander.End(Context, EEcoActionEnd::Aborted);
	return true;
}

IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(FEcoWanderTest_WandersOnTheNavMesh, EcoSimTests::FTestBase, "EcoSim.Actions.Wander.WandersOnTheNavMesh", EcoSimTests::NavMeshWorldTestFlags)

bool FEcoWanderTest_WandersOnTheNavMesh::RunTest(const FString& Parameters)
{
	const EcoSimTests::FNavMeshTestWorld NavWorld(*this);
	UWorld& World = *NavWorld.TestWorld.World;
	UEcoNavMeshLocomotionComponent* const Legs = EcoSimTests::SpawnWalker(World, FVector(0.0, 0.0, 100.0));
	FEcoAction_Wander Wander;
	Wander.Radius = 600.f;
	Wander.MinPause = 0.2f;
	Wander.MaxPause = 0.5f;
	FInstancedStruct Data;
	Data.InitializeAs(Wander.GetInstanceDataType());
	FEcoAgentState Rabbit;
	FEcoActionContext Context{ Rabbit, Data, nullptr, World.GetTimeSeconds(), Legs };

	// Ticks the action once per frame on the simulation clock,
	// as the executor does, and counts each order when it ends.
	// An arrival counts only if the move was seen moving, which leaves out orders that arrive without a step.
	// Every failure counts, also that of an order refused inside MoveTo.
	FEcoActionResult Result = Wander.Start(Context);
	FEcoMoveId Watched;
	bool bWalked = false;
	bool bEnded = false;
	int32 Arrivals = 0;
	int32 Failures = 0;
	for (double Elapsed = 0.0; Elapsed < 12.0 && Result.Status == EEcoActionStatus::Running; Elapsed += EcoSimTests::FNavMeshTestWorld::TickSeconds)
	{
		const FEcoMoveId Latest = Legs->GetLatestMove();
		if (Latest != Watched)
		{
			Watched = Latest;
			bWalked = false;
			bEnded = false;
		}
		const EEcoMoveState State = Watched.IsValid() ? Legs->GetStatus(Watched).State : EEcoMoveState::Moving;
		if (State == EEcoMoveState::Moving)
		{
			bWalked = true;
		}
		else if (!bEnded)
		{
			bEnded = true;
			Arrivals += State == EEcoMoveState::Arrived && bWalked ? 1 : 0;
			Failures += State == EEcoMoveState::Failed ? 1 : 0;
		}

		NavWorld.Tick();
		Context.Now = World.GetTimeSeconds();
		Result = Wander.Tick(Context, EcoSimTests::FNavMeshTestWorld::TickSeconds);
	}

	TestTrue(TEXT("Wandering runs on, never succeeding nor failing on open ground"), Result.Status == EEcoActionStatus::Running);
	TestTrue(TEXT("The creature walks to point after point"), Arrivals >= 3);
	TestEqual(TEXT("Every move on open ground arrives"), Failures, 0);

	// Ended in the middle of a walk, as when a better goal takes over.
	for (double Waited = 0.0; Waited < 5.0 && Legs->GetStatus(Legs->GetLatestMove()).State != EEcoMoveState::Moving; Waited += EcoSimTests::FNavMeshTestWorld::TickSeconds)
	{
		NavWorld.Tick();
		Context.Now = World.GetTimeSeconds();
		Result = Wander.Tick(Context, EcoSimTests::FNavMeshTestWorld::TickSeconds);
	}
	const FEcoMoveId Last = Legs->GetLatestMove();
	TestTrue(TEXT("A move is under way when the creature switches goal"), Legs->GetStatus(Last).State == EEcoMoveState::Moving);
	Wander.End(Context, EEcoActionEnd::Aborted);
	TestEqual(TEXT("Ending it stops that move"), Legs->GetStatus(Last).FailureReason, EcoMoveFailure::Stopped);
	return true;
}

#endif
