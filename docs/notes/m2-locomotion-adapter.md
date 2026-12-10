# M2: locomotion piece 2, the NavMesh adapter

Settled by Enrique on 2026-12-10: Claude's leans on all eleven points, after he asked whether movement could live in a base action instead, as StateTree's move task does (point 1). Builds on docs/notes/m2-locomotion.md (settled) and docs/notes/m2-locomotion-interface.md (piece 1). Sources read for this note: the UE 5.8 engine source (`AAIController::MoveTo` and `BuildPathfindingQuery`, `UPathFollowingComponent`'s request, finish and abort paths, `FNavigationPath::TickPathObservation`, the repath query in NavigationData.cpp, `APawn::PostInitializeComponents`); Karlsson, On All Fours, slides 6-13 and 53-57 (local PDF, re-read); the open questions from the audits of 9036eef..c17960e (status.md).

## Design note (what and why)

- The first real locomotion: a component on the creature's actor that turns an `FEcoMoveRequest` into an `AAIController::MoveTo`, and the engine's path-following results into piece 1's move statuses. Actions see only ids and statuses.
- The engine reports results inside its own calls (an old move's abort, a move that finishes at once), so the id rules must survive any call order. They stay in `FEcoMoveTracker`, tested once, and the adapter only translates.
- Version 1 wraps what the engine already does (pathfinding, path following, block detection). Async queries, cost limits, the radius fallback and smoothing wait until M6 herds or M8 counts show the need (m2-locomotion.md point 4).

## Settled (2026-12-10, Enrique)

1. **The component.** Lean: `UEcoNavMeshLocomotionComponent`, a `UActorComponent` implementing `IEcoLocomotion`, added to the creature's pawn like any component. It needs no tick: it reacts to the path-following component's `OnRequestFinished` and answers polls. Other: a component that ticks and checks progress itself, which version 1 doesn't need. Other (Enrique's question): movement inside a base move action, as StateTree does. Its `FStateTreeMoveToTask` doesn't call `MoveTo` either: its instance data holds a `UAITask_MoveTo`, a per-move engine object that calls `MoveTo`, binds `OnRequestFinished`, ignores other request ids and reads "already at goal" from the return code (`UAITask_MoveTo::PerformMove` and `OnRequestFinished`), which is point 4 here. Kept as a component behind `IEcoLocomotion`: moving actions stay the same when M8's reduced tier or a flyer swaps the mover, and get world-free tests through the fake; a base move action would tie every moving action to an AI controller and the NavMesh. What StateTree's task gives designers comes in piece 3 as a reusable move action that talks to `IEcoLocomotion`.

2. **How the creature finds it.** Lean: `UEcoAgentComponent::BeginPlay` finds it with `FindComponentByInterface<UEcoLocomotion>()` and passes it to `AddAgent` as a new parameter, not inside `FEcoAgentDefinitions` (those move to the species asset in M4; the locomotion stays per actor). Setting it after `AddAgent` would miss creatures added during the tick, whose handle finds nothing until the add applies. No warning when a creature has none: a creature that never moves is valid, and an action that needs to move fails with a reason (piece 3). Other: a `UPROPERTY` reference on the agent component that the designer sets, one more thing to wire by hand.

3. **Reaching the AI controller.** Possession happens in `APawn::PostInitializeComponents`, before BeginPlay, but a pawn's `AutoPossessAI` defaults to `PlacedInWorld`, so a spawned creature has no controller unless the designer sets `PlacedInWorldOrSpawned`. Lean: resolve the pawn's `AAIController` at each `MoveTo`, and bind `OnRequestFinished` on its path-following component the first time (rebinding if the controller changed). With no AI controller, the move fails at once with a new adapter reason, `NoController`, and a warning naming the actor. Other: bind at BeginPlay, which misses a controller that possesses later.

4. **Id rules under any call order.** Lean, as the audits proposed:
   - `FEcoMoveTracker::Arrive(Id)` and `Fail(Id, Reason)` ignore any id that is not current and moving (`Stop`'s rule). Piece 1's id-less versions go.
   - The adapter calls `Tracker.Begin()` first, then the engine's `MoveTo`, and keeps the one engine request id of the current move. A callback with any other request id is ignored. So the old move's abort (reported inside the new `MoveTo`) lands on an old id, and a move that finishes inside `MoveTo` (reported before its request id is known) is ignored and read instead from `MoveTo`'s return code: `AlreadyAtGoal` arrives, `Failed` fails with `NoPath`.
   - `Stop(Id)` calls `StopMovement` only when the tracker's `Stop` returns true; the abort it triggers lands on an already-stopped move and is ignored.
   - `Stop` with an id this locomotion never issued is refused with a warning and an ensure, like `GetStatus`, instead of returning false silently.
   - Review of 2a (decisions.md): `Arrive` and `Fail` return true only when they end the move, and the adapter warns `Interrupted` only then, so its own Stop's or lost target's abort stays quiet; every call refuses an id past the latest, but `Stop` ignores a default id, since `RemoveAgent` can end an action that never ordered a move. For 2c: the adapter clears its stored engine request id before calling `MoveTo` and stores the new one when it returns, so no callback inside `MoveTo` is ever passed to the tracker as the new move's; after `RequestSuccessful` it checks that the path-following component's current request id is the returned one (custom nav links or a path update can end the request inside the call). The 2d test gives the second order while the first is still moving, since the engine reports the abort only when path following isn't idle.

5. **Engine results to reasons.** Lean, for a callback on the current, moving move:

   | Engine result | Move status |
   |---|---|
   | Success | Arrived |
   | Blocked (the engine's block detection) | Failed, `Stuck` |
   | Invalid | Failed, `NoPath` |
   | Aborted with InvalidPath (a repath failed, as when a followed target walks out of reach) | Failed, `NoPath` |
   | Any other Aborted, and OffPath | Failed, `Interrupted` (new standard reason), with a warning |

   Every other Aborted on the current move comes from outside the adapter, since it records its own Stop and new orders first: `AAIController::Reset`, `OnUnableToMove`, or another system's `MoveTo` or `StopMovement` on the same controller. OffPath only follows a pause by a resource lock, also someone else. The adapter assumes it alone moves its controller, hence the warning. Skipped is deprecated and never reported.

6. **The engine request.** Lean: `SetAllowPartialPath(false)`, so an unreachable goal fails with `NoPath` instead of arriving at the end of a partial path (a repath copies the original query, NavigationData.cpp, so this holds for moving targets too); `SetReachTestIncludesGoalRadius(false)`, so the "already at goal" check and the check while moving agree; the agent radius stays included (the engine default), so the radius is the gap between the creature's body and the destination. Arrival is tested flat (a 2D radius, with a height tolerance). Touching the target actor counts as arrived (the engine ends the move on bump). An unset acceptance radius uses the component's `DefaultAcceptanceRadius`.

7. **The target actor.** Lean:
   - Unset means `TargetActor.IsExplicitlyNull()`. A target that was set but is already gone fails the move at once with `TargetGone`, never falling back to `Location`. Fixes the request comment, with a test.
   - A target destroyed during the move: the engine stops following it and walks on to its last location, then reports Success (`FNavigationPath::TickPathObservation` stops observing an invalid goal). The adapter binds the target's `OnEndPlay` when the move starts and unbinds when it ends: the target leaving play fails the move with `TargetGone` and stops the creature. `OnEndPlay` also covers a target streamed out. Other: check the target in `GetStatus`, which is const and polls only as often as the action does.

8. **Gaits.** Lean: three starter tags shipped as native tags, `Gait.Walk`, `Gait.Trot`, `Gait.Run`; designers add more under `Gait` in the project's tag settings. The component has `GaitSpeeds` (a map from gait tag to speed in cm/s) and `DefaultGait`. A move sets `UCharacterMovementComponent::MaxWalkSpeed` from its gait; an empty or unmapped gait uses `DefaultGait`, and a gait missing from the map warns once. Version 1 needs a `UCharacterMovementComponent` on the pawn (ground creatures only, per the architecture rules); without one, the move fails at once with another adapter reason, `NoMovement`, and a warning. Other: speed through `UFloatingPawnMovement` too, for no version 1 creature.

9. **Lifetime.** Lean: `EndPlay` unbinds from the path-following component and the target, and forgets the controller. `GetStatus` and `Stop` keep working after `EndPlay` on the tracker alone (component EndPlay order on destroy isn't fixed, and `RemoveAgent` ends the action, which calls `Stop`).

10. **Tests.** Red first.
    - World-free: the tracker's new id rules (a result for an old id leaves the current move Moving; a result after Stop leaves Stopped; Stop with a never-issued id is refused); the request's unset target.
    - One world test of the adapter on flat ground with a NavMesh: a move arrives; Stop halts the creature; Stop on an old id doesn't; a new order isn't failed by the old one's abort; a move to where the creature stands arrives; an unreachable point fails with `NoPath`; a followed target destroyed mid-move fails with `TargetGone`; destroying a moving creature is safe.
    - Lean for building that world: in code (the existing `FTestWorld` plus a floor, a NavMesh bounds volume and a navigation build), so the test is readable in a diff and needs no binary map. Other: a small test map asset in the plugin's content, simpler to set up but a binary file the review can't see; it would also serve the graybox scenarios.

11. **Not in this piece.** The debug view's move line (status and move id, against order spam) comes with Wander in piece 3, when an action holds a move. Async queries, cost limits, the radius fallback, smoothing and dead-end breadcrumbs (Karlsson) stay in plan.md for later.

**Sub-pieces:** 2a the tracker's id rules (world-free; the new reasons come with 2c, where they are first used); 2b the request's unset target (`FEcoMoveRequest::HasTargetActor`) and `AddAgent` taking the locomotion; 2c the component, with the agent component finding it at BeginPlay (moved from 2b: its test needs a real component to find); 2d the world test. Each reviewed by `piece-reviewer`, its effort per CLAUDE.md (max for 2c and 2d, built on engine callbacks and lifetimes); the planning chat audits the whole piece once, to compare.

**Done when:** the component, its tests and the world test; tooltips on the component, `DefaultAcceptanceRadius`, `GaitSpeeds` and `DefaultGait` written for designers; a designer guide section on making a creature move (the component, an AI controller with `PlacedInWorldOrSpawned`, CharacterMovement, a nav agent radius of about half the shoulder width, after Karlsson slide 6).
