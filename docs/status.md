# Session log

Newest first. Keep the last ~10 entries, each short: what was done (with commits), decisions, open questions, next task, numbers. The newest entry holds the full list of open questions; older entries are summarised at the bottom.

## 2026-12-12 (Wander 3b: the action)

**Done**
- `EcoPlanner.h` moved to the planner's Public folder, `LogEcoPlanner` exported; `WarnOnce` folded into its callers (Enrique; coding standard: a longer body over many small functions).
- Wander 3b: `FEcoAction_Wander` with its instance data, and the standard reason `EcoMoveFailure::NoLocomotion`. Settled with Enrique (docs/notes/m2-wander.md, "Settled for 3b"): a point within arrival reach is accepted, `NoLocomotion` is a standard move reason, the first move is ordered at Start, only the standard reasons are retried. The fake locomotion answers the point query with answers the test sets, and records each radius asked and each order's id. Eight world-free tests (EcoSim.Actions.Wander); red first, all eight failed; eleven hand mutations, each caught.

**Decisions** (also in decisions.md): the four 3b points above; extract a function only when several places call it or it needs its own test.

**Open questions** (for planning; the full list)
- Creature size and NavMeshes (review of 2d D1, premise corrected by the planning-chat audit of piece 2): `bUseAgentRadius` settles only arrival. The capsule also sets the creature's nav agent radius and height (`UNavMovementComponent::UpdateNavAgent`, while the movement component's Update Nav Agent With Owner's Collision is on), and `AAIController::BuildPathfindingQuery` picks the NavMesh with `GetNavDataForProps(GetNavAgentPropertiesRef())`. With one supported agent every creature gets the main NavMesh, one clearance for all; with several, `UNavigationSystemV1::GetNavDataForProps` picks the smallest NavMesh whose agent radius and height are at least the creature's, else the largest below. The per-creature settings already exist on the movement component: Update Nav Agent With Owner's Collision and Nav Agent Props (Agent Radius, Agent Height, Preferred Nav Data); Karlsson's half shoulder width goes in Agent Radius. Options: (a) no EcoSim flag, the guide explains both cases and those settings (lean); (b) an EcoSim property writing the pawn's nav agent values; (c) the M4 species asset names a supported agent. Guide step 5 follows the outcome.
- `GetCurrentGait` in AnimBPs with thread-safe update (planning-chat audit of piece 2): a direct call from a thread-safe function needs `BlueprintThreadSafe` (AnimGraphNode_CallFunction.cpp), and Property Access to a getter without it compiles with a warning and runs on the game thread before the event graph, cached (AnimBlueprintExtension_PropertyAccess.cpp). Options: mark the getter `BlueprintThreadSafe` (it reads state the game thread writes), or a read-only property updated on the game thread. Settle with the first AnimBP that reads the gait.
- Locomotion, from the review of 3a: a creature off its NavMesh gets `OffNavMesh` from the point query but `NoPath` from `MoveTo` (pathfinding fails at the start the same way); whether `MoveTo` should project first and say `OffNavMesh` too. No test shows the sampling step uses the controller's filter (the test filter forbids all ground, so the projection fails first); needs a NavMesh area modifier in the test world, with 3d's world test.
- NavMesh world tests and host-project settings (review of 2d, D3; before the Fab gate): several supported agents or a different crowd manager class can break them; the test world detects only a missing NavMesh or cube. Document or detect before release.
- M8 mover swap: move ids count up from 1 in each locomotion, so a tracker detects only ids past its latest; an action that kept an id from a creature's old locomotion could stop or read an unrelated move on the new one (piece-reviewer on 2a). Settle when M8 swaps movers mid-action, for example by ending running actions on a swap.
- Subsystem: no held way to run or abort a plan from outside its update (its store is private); M3's debugger needs one, such as `AbortAgent(Handle)` holding the store itself (O2, audit of e3896fa..9036eef; joins point 37's question about future callers).
- M2 executor: a creature that removes itself still finishes its update that frame, so a plan chosen then never runs, after one planner search (point 34). A goal that failed once waits the full Discouragement Seconds before interrupting an open-ended fallback such as a wander (point 30; kept by the Wander note, point 5, revisit in the replanning-triggers task); the same holds back an emergency goal such as Flee (point 32, revisit with M5 alertness and M6 fleeing). Once the world check is wired, a goal's no-plan record must expire (point 31). Any future caller that runs actions outside the loop (debug abort, M8 catch-up) must hold store changes (point 37); points 41-42 protect only a creature removed during its own call, so an add from any other call outside a hold can still move the slots (D1, audit of 3f23a08..8a567e3; open until such a caller appears).
- Context-costs task, targets: Enrique leans to switching to a clearly better target inside the action (Chase re-checks targets each Tick with a penalty on switching, no replan), so plans stay decoupled from how an action carries them out. plan.md:69 describes the other way (one plan candidate per target, the penalty in the planner); settle it in that task's design note.
- Context-costs task: costs computed by the caller before the search (lean), whether `IEcoWorldCheck` is still needed, plan candidates (architecture.md conflicts with plan.md's two sentences: one candidate per resource, candidates as roots of one search), float equality in cost ties, a species-like benchmark with dominance pruning, what the world check receives.
- Facts: budget of 64 per species, set in each species' first design note; freezing the registry once groups exist; an exclusive group declared before its facts silently drops them.
- M2 close (fresh-eyes review): can a plain refusal (an ensure, then nothing) replace points 41-42's waiting creature and waiting adds, now that code refuses misuse instead of accommodating it?
- Later milestones: what stabilises the ecosystem, given the playground needed refuges and hunger-slowed mating (M5/M7); goal selection mode and a per-creature spread (M6); a compiled planning domain with private search internals (M4); genes blend or pick (M5); M5 alertness stored or derived; M7 reproducibility scope; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps; brief non-goals (save/load, multiplayer).
- M4 species task (plan.md:132): the exclusive-start warning depends on starting facts, which live on the component, per creature (m2-executor point 18). Unless the species asset takes starting facts too, that warning stays once per creature and should name the actor, not the asset; the other four add-time warnings become once per species as planned.
- From the audit of 3f23a08..8a567e3, neither done nor recorded until now:
  - decisions.md calls a cost of 0 or less designer data, but Cost has ClampMin 0.01 (EcoAction.h:133), so it comes from C++ or script.
  - The exclusive-start warning names one fact (EcoAgentPlanning.cpp:70). The other is known at :65; the group's parent tag is not, since `AddExclusiveGroup` stores members only.
  - The old-clone refresh (decisions.md, 2026-12-08): the clean-tree check should be `git status --porcelain --untracked-files=no` (`reset --hard` keeps untracked files), and the steps should say the next build recompiles the whole plugin.
- Which playground parameters map to species asset values, so a playground run and an Unreal run of the same setup can be compared. Settled when the M7 browser-view task starts.
- Animation (raised by Enrique, 2026-12-10): whether to amend executor point 11. Point 11 (m2-executor.md:38: actions never drive animation or movement directly), the execution-primitives rule (CLAUDE.md, architecture.md:8) and references.md:625 (no montages played from actions) already decide it, and Enrique's Anguelov takeaway (references.md:581) agrees. Anguelov objects to gameplay knowing animation parameters, transitions and graph topology (12.3-12.5), not only transitions; a montage in a slot maps onto his tracks (12.7), full-body or layered (a montage in the default slot replaces the whole pose). Options: (a) keep point 11: a thin animate primitive takes an animation tag (like the gait), plays the montage in a slot itself and returns a handle, which must also report notify-driven events (a bite landing, swallowing); keeps a test fake, creatures without a mesh in M8, and animators' ownership of the clip. (b) amend point 11 and the rule so actions play montages directly: simplest and Unreal's usual way, but loses the test fake, the M8 tiers without a mesh, and animators' ownership of the clip. Lean (a). Settle with the first animated action (reframed by the audits of fb799ea..bb1bb77 and bb1bb77..c17960e).
- Locomotion re-entry (review of 2c, D5; not reachable today): a listener of the old move's abort calling the same locomotion's `MoveTo` inside `MoveTo` would leave the inner move Moving forever (the engine drops it) and its target bound. Whether `IEcoLocomotion::MoveTo` documents itself as not re-entrant, or the adapter refuses re-entry with an ensure.
- `FindRandomReachablePoint` with a NaN radius reaches the engine search since Enrique's hand edit (`Radius <= 0.f` is false for NaN); what Detour does with it is unchecked. Options: `!(Radius > 0.f)`, or leave it, since NaN only comes from a caller's bug.

**Next task**
- Enrique's hand checks and Karlsson slides 6-9 (unchanged from 2026-12-11).
- Wander 3c: the debug move line; then 3d: Wander's world test, the sampling-filter test, tooltips and guides (the movement page's reason table gains `NoLocomotion`, `NoReachablePoint` and `OffNavMesh`).

**Numbers**: 273 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-11 (Unexpected warnings fail tests; Wander 3a)

**Done**
- Every plugin test fails on a warning it did not expect: `EcoSimTests::FTestBase` and `EcoPlannerTests::FTestBase` override `ElevateLogWarningsToErrors`, and all 257 declarations use `IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST` with their module's base (docs/notes/m2-test-warnings.md; coding standard updated). The first run brought out no unexpected warning. The 2d mutation without the request-id check now also fails IslandFailsWithNoPath, which hits the same refusal as ControllerFilterIsUsed once its ensure is used up and passed before. Closes T2 and T3.
- Review of the test base (piece-reviewer, high; Enrique took the leans): the five ensures that had no warning now warn every time (the planner through a new `LogEcoPlanner`), and their five tests count the warning; `FEcoActionResult::Failed` relies on the executor's warning, which names the action. The bases also override `SuppressLogWarnings`. Any warning during a test counts against it, from any system (coding standard). Red first: the five tests failed on the new warnings; mutations dropping the budget and line-up warnings fail their tests with "found 0 time(s)".
- Wander's design note settled (docs/notes/m2-wander.md, Enrique took the leans; Ramsey re-read). Sub-piece 3a: `IEcoLocomotion::FindRandomReachablePoint` returns a point or why there is none, answered by the NavMesh adapter on the creature's NavMesh with its controller's filter, asking the engine up to 8 times (one query misses small radii often on large polygons, measured). The two owed world tests are in; `TargetMovedOutOfReachEndsNoPath` found a piece-2 bug: a followed target walking out of reach made the move read Arrived at the end of a partial path the engine kept; now `NoPath` (Enrique: check at the end). Review of 3a (piece-reviewer, max; Enrique took the leans): the query starts from the creature projected onto its NavMesh (`OffNavMesh` otherwise), a move short of its goal still arrives within its radius and reads `Interrupted` when another listener already moved the creature on, a radius of 0 or less warns once, the warning tests split; `ToMoveStatus` moved into the component and `LogEcoPlanner` into `EcoPlanner.h` (Enrique's rule on namespaces, coding standard).
- Numbers lines until 2026-12-10 counted the 5 benchmarks twice: the EcoSim filter runs them, so 257 was 252 tests and 5 benchmarks.

**Decisions** (also in decisions.md): unexpected warnings fail every plugin test through a base class per module, declared with the engine's custom test macro; every ensure also warns each time; a project's Suppress Log Warnings setting is overridden. Wander and its point query as in the note; a move ending without reaching its goal reads `NoPath` unless within its radius; what one class uses lives in it.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks by hand that the AI Controller Class dropdown does not list `AEcoTestFilteredController`, and the Actions picker (no Test Action, no bare Eco Action, Wait offered).
- Enrique reads Karlsson slides 6-9; then the guide's size step can cite it and Karlsson joins REFERENCES.md.
- Wander 3b: the action with its world-free tests (the fake answers the point query with points the test sets); then 3c the debug move line, 3d the world test, tooltips and guides (the tracker's "never issued" warnings go into cpp-actions.md's locomotion section).

**Numbers**: 265 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-10 (Locomotion 2c and 2d: the NavMesh adapter and its world tests)

**Done**
- 2c (db1c3c9..6b95f67): `UEcoNavMeshLocomotionComponent` moves the creature through its AI controller and reports only the current move's result (`EcoNavMesh::ToMoveStatus`); a followed target leaving play fails `TargetGone`; setup refusals `NoController`, `NoMovement`, `NoNavigation`, warned once per reason. The gait is intent only (Enrique, option (b)): `GetCurrentGait` for the animation, no speed set (`GaitSpeeds` removed). The agent component finds the locomotion at BeginPlay.
- piece-reviewer on 2c (max): unpossess mid-move fails `NoController`; the controller's default filter is passed; `EndPlay` fails and stops a running move; `NoMovement` checks `INavMovementInterface`; a negative radius is clamped with an ensure (ca095da). Re-entry went to the open questions.
- 2d (27fdda7; review fixes in the next commit): `FNavMeshTestWorld` builds ground, an island, a NavMesh and bounds in code; 14 world tests, each a fresh world; every assertion checked by mutating the component. Designer guide page docs/guide/designer/movement.md.
- piece-reviewer on 2d (max): one shared header for locomotion test helpers (a per-file copy broke the unity build, hidden by adaptive builds; unity builds stay on, Enrique); nothing of a destroyed object is read after a tick (manual ticks let garbage collection run); lower bounds on arrival distance and a test setting its own default radius; a test arriving at a creature target; the test NavMesh follows the project's class and generation, static or dynamic (Enrique: the content decides); a test world without NavMesh or ground fails with a clear error; world tests editor-only; frame counter restored. Guide and tooltip: a creature target is reached at its feet, others at their pivot within about the mover's half-height; wall clearance is the NavMesh's agent radius, not the capsule.
- `bUseAgentRadius` (Enrique, after the review of 2d): whether arrival counts the creature's capsule radius; test-first (red without the wiring).
- Planning-chat audit of ced623d..382cdf8: no bugs. Applied: test classes stay `Hidden` (checked in source, the audit proposed `HideDropdown`), the fake moves to `Hidden`; the negative-radius test runs on the NavMesh and checks the move arrives with radius 0; a test where only bumping the target can end the move; the pivot rule says above or below the mover's feet, and Characters versus other pawns; the guide lists the "move ended as it started" warning. Design questions to the open questions.

**Decisions** (also in decisions.md): the 2c changes above (gait as intent, once-per-reason warnings, review fixes); the 2d test NavMesh follows the project's settings; unity builds stay on, shared test helpers in one header.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks by hand that the AI Controller Class dropdown does not list `AEcoTestFilteredController` (decisions.md, piece 1's test-type entry).
- Piece 3: the tracker's "never issued" warnings go into cpp-actions.md's locomotion section.
- Enrique reads Karlsson slides 6-9 (pathfinding radius = half the shoulder width, not re-read here); then the guide's size step can cite it and Karlsson joins REFERENCES.md.
- Unexpected warnings fail EcoSim tests (own piece; open question T2/T3).
- Planning-chat audit of the whole of piece 2 (ced623d onwards); then piece 3, Wander (read Ramsey, Game AI Pro ch. 44, first). Enrique checks the Actions picker in the editor.

**Numbers**: 257 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-10 (Planning-chat audits of a156bf5..c17960e; audit process; locomotion piece 2 note, 2a and 2b)

**Done**
- `FEcoAction` is `USTRUCT(meta = (Hidden))`; the Actions list drops `ExcludeBaseStruct`. Test-first: PickersOfferOnlyRealActions (editor builds only, `WITH_METADATA`) checks the base, the test action and its data carry `Hidden` and Wait does not, so a child does not inherit it. Red on the base action before the fix.
- Piece 2 questions: a move that finishes inside `MoveTo` (no request id to match), the reach-test claim corrected (only the "already at goal" check adds the target's radius; touching the target ends a move as Success), two more tests. Engine citations spot-checked.
- Text: m2-locomotion.md point 2 quotes Anguelov 12.6, not 12.7; reference-usage ranges and rows; Enrique's Anguelov takeaway in references.md.
- Audit of fb799ea..bb1bb77 (no bugs, records only): the animation question reframed as whether to amend executor point 11; piece 2 questions gain the vertical tolerance and the table of engine results to reasons; text fixes in reference-usage, decisions (a change line), the summary and the reading map. Engine citations spot-checked.
- Audit of bb1bb77..c17960e (no bugs, records only): the reason table gains aborts from outside the adapter (lean: a new reason such as Interrupted, with a warning), the resource-lock pause and the repath partial-path check; the animation options state what each costs; summary line in order; a reference-usage row.
- The C4305 warnings in EcoAgentUpdateTests are fixed: 12 calls passed the double `FrameSeconds` as the float frame time, now a float `FrameDelta` constant. The build has no compiler warnings in the files it recompiled.
- Locomotion piece 2's design note settled (docs/notes/m2-locomotion-adapter.md): Enrique asked whether movement could live in a base action, as StateTree's move task does; that task also delegates, to `UAITask_MoveTo`, so the component stays and a reusable move action comes in piece 3.
- Sub-piece 2a: the tracker's `Arrive` and `Fail` take the move's id and return whether they ended it; every call refuses an id past the latest, each with its own ensure. First `piece-reviewer` run (extra-high effort): no bugs; its design points went into the fixes, the note (for 2c: clear the engine request id before `MoveTo`, check it after) and one M8 open question; the fake recording issued ids waits for piece 3.
- Sub-piece 2b: `AddAgent` takes the creature's `IEcoLocomotion*` and keeps it, also for an add that waits; the request records a set target with `SetTargetActor`, so a target already gone fails the move instead of falling back to Location (Enrique chose the flag after the review of 2b). `Arrive` and `Fail` refuse a default id. The agent component's lookup moved to 2c, where a real component exists to test it.
- README pictures: the Mermaid pipeline is replaced by hand-written SVG diagrams in the onboarding doc's style (docs/media/: decision loop, rabbit plans, modules), plus the doc's two playground screenshots. The loop diagram drops the doc's milestone notes, since the README describes the finished plugin.

**Decisions** (also in decisions.md): the base action is hidden at its source by `Hidden`, which the picker tests before the base struct; `ExcludeBaseStruct` is no longer used. Applying an audit gets no audit prompt of its own: its commits (here `bb1bb77..` onwards) go into the audit at the end of piece 2; audit prompts ask for bugs and design questions, and wording fixes alone never start another round (CLAUDE.md). Each finished piece is audited by the local `piece-reviewer` agent (Opus), its effort chosen per piece: max for engine callbacks, lifetimes or re-entrancy (piece 2), extra-high by default, high for small pieces; the planning chat audits finished tasks that are big or self-contained enough; records cite functions, not line numbers. Piece 2 goes through both reviewers once, to compare. Compiler warnings are fixed as soon as they appear, and stay warnings in the build (no warnings as errors, so a release still compiles on newer engines). Locomotion piece 2 as in its note, plus the 2a review changes (decisions.md).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the Actions picker in the editor (no Test Action, no bare Eco Action; Wait still offered); the debug view waits for a real creature.
- Locomotion 2c: `UEcoNavMeshLocomotionComponent` and the agent component finding it at BeginPlay; then 2d, the world test (piece-reviewer at max effort for both). Read Ramsey (Game AI Pro ch. 44) before piece 3, Wander.

**Numbers**: 230 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).


## 2026-12-09 (Planning-chat audit of 9036eef..a156bf5: one bug; piece 2 questions)

**Done**
- The fixes for the audit of e3896fa..9036eef close B1, X1-X7 and T2 and add nothing new (planning chat).
- B1 of this audit: `FEcoTestAction` was offered in every creature's Actions picker, since the editor compiles tests. `FEcoTestAction` and its instance data are now `USTRUCT(meta = (Hidden))`, and Actions has `ExcludeBaseStruct`, since the picker offered the bare `FEcoAction` too (engine source: SInstancedStructPicker.cpp). C++ actions guide: hide base and test structs. No automated test: the picker's filter is private to the editor module; Enrique checks the picker by hand.
- Text: the audit line in m2-locomotion.md point 2 (what Anguelov 12.7 says against EcoSim's choices), the correction of decisions.md's piece 1 entry, a line in m2-locomotion-interface.md point 7, audit ranges beside the labels below.

**Decisions** (also in decisions.md): test structs carry `Hidden`, and the Actions list `ExcludeBaseStruct`; `WITH_TESTS` keeps test types out of builds without tests, and metadata keeps them out of the editor's pickers.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the Actions picker in the editor (no Test Action, no bare Eco Action; Wait still offered) and the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 2: the NavMesh adapter component on `AAIController::MoveTo` (found when a creature is added, gait-to-speed map, starter gait tags, block detection as Stuck); its design note first, settling the locomotion questions above, after Karlsson slides 6-13 and 53-57. Then Wander (piece 3) and the world test.
- Eight C4305 warnings in EcoAgentUpdateTests (lines 571-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 222 tests passing, plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 locomotion piece 1: interface, move ids, test fake)

**Done**
- Design note notes/m2-locomotion-interface.md (3c8b726), Claude's leans on all eight points; the fake exists only in builds with tests (Enrique). Anguelov 12.6-12.8 re-read; UHT's `WITH_TESTS` support and UBT's definition checked in the engine source.
- 1a (48dc5f2, 17e6e0a): `FEcoMoveId`, `FEcoMoveStatus`, standard failure reasons (NoPath, Stuck, TargetGone, Replaced, Stopped, UnknownMove) and `FEcoMoveTracker` with the id rules every locomotion shares.
- 1b (3a3ea7d): `IEcoLocomotion` (C++-only `UINTERFACE`: MoveTo, GetStatus, Stop) and `FEcoMoveRequest` (location or weak target actor, optional acceptance radius, gait tag; unset uses the locomotion's default). No tests of its own.
- 1c (c324db2): the state's weak `Locomotion`, the context's raw one (null if none or gone), `UEcoFakeLocomotion` inside `WITH_TESTS`.
- `FEcoTestAction` moved inside `WITH_TESTS` too; a Shipping build of the game target confirms both test types compile out (their names are absent from the executable; EcoLocomotion and EcoAction_Wait, the controls, are there).
- Every piece test-first, seen failing for the right reason, with hand mutations, all caught; the null-locomotion test passes unwired (the weak pointer checks) and guards against caching a raw pointer.

**Decisions** (also in decisions.md): piece 1's eight points; test-only reflected types inside `#if WITH_TESTS`; a move's first result stands; Stop acts only on its own moving id and reads Stopped.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 2: the NavMesh adapter component on `AAIController::MoveTo` (found when a creature is added, gait-to-speed map, starter gait tags, block detection as Stuck); its design note first, after Karlsson slides 6-13 and 53-57. Then Wander (piece 3) and the world test.
- Eight C4305 warnings in EcoAgentUpdateTests (lines 571-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 222 tests passing (8 new: 6 move tracker, 2 locomotion in the action context), plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 executor piece 6: the C++ actions guide; executor task done)

**Done**
- Code changes are reported as in a review: files with status, then per-file git diffs (2de5bc8).
- Debug test covers "ran out of budget, facts unchanged", mutation caught (db6b9e8); related plain fields may share one comment (e6b89e2).
- Piece 6: docs/guide/programmer/cpp-actions.md: setting up, a first action (Graze), lifecycle and results, instance data (fresh per run, `UPROPERTY()` for assets, weak actors, handles for creatures), time, other creatures (`RemoveAgent` from inside an action, adds join after the update, `FindAgent` pointers not kept), what End cannot promise, the hold rule for code that runs plans itself, every log message a programmer can cause. The examples were compiled once in a temporary file, then removed. Designer Actions page gains "Running actions"; the Goals page's outdated "What comes next" now points to the debug view.
- Plan executor and minimal debug view ticked. Aborting for a better target (executor task text) waits for targets in the context-costs task.
- Planning-chat audit of e3896fa..9036eef: executor task holds up. Fixed: B1 (a creature not scored yet, or with no goals, said "no goal scores above 0"; two new reasons, red first, mutation caught), X1-X6 guide sentences, X7 comments; note formats matched to the printed lines.
- Audit T2: the debug structs serialize through `operator<<` in EcoAgentDebug (moved from the category, which now writes `Ar << ActorName << bIsCreature << Info`), and SurvivesSerialization round-trips every field through a memory archive; mutation: dropping NoPlanReason from the serializer fails it.
- Locomotion task started, before context costs (targets need its distances): design note notes/m2-locomotion.md settled on Claude's leans, with a gait tag instead of a speed in the move order (Enrique). Anguelov 12.5-12.7 and Kogelnig's notes re-read, Pentheny read; tick and movement rules reworded (CLAUDE.md, architecture.md); executor point 18 amended.

**Decisions** (also in decisions.md): code reports look like a review; related plain fields may share one comment; UPROPERTY() for object pointers inside instanced structs (an exception in coding-standards.md).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 locomotion, piece 1: the `UEcoLocomotion` interface, the move request with its gait tag, and a fake locomotion for tests (no engine code). Then the NavMesh adapter, Wander, the world test.
- Four C4305 warnings in EcoAgentUpdateTests (lines 700-799, a double frame time passed as a float); fix with the next change to that file.

**Numbers**: 209 tests passing (8 debug), plus 5 benchmarks; benchmark not re-run (planner unchanged).

## 2026-12-09 (M2 executor piece 5: the debug view)

**Done**
- Working rules moved into the repo (19b7605): CLAUDE.md, coding-standards.md (errors, misuse, tests), decisions; the playground's Pages checkout fetches LFS (0779b29).
- Piece 5, design note notes/m2-debug-view.md (8f6c65a), Enrique's leans on all four choices:
  - 5a (1a74c20): `FEcoPlanCursor::GetActions()`, the whole plan, finished steps included.
  - 5b (9eebc35): `FEcoGoalScore::Skip` (`EEcoGoalSkip`) says why `UpdatePlan` passed over a goal without searching: facts unchanged, waiting to retry, held back while busy.
  - 5c (ada67f9): `DescribeAgent` adds each goal's planning in words, the running plan's goal and steps with the running step, why there is no plan, and the last failure with its age.
  - 5d (5bb472b): the category draws them; debugging guide updated.
- Every piece test-first, seen failing for the right reason, with hand mutations, all caught. The category itself has no automated test: check it in PIE.
- References re-read when applied: Conway's slides 37-39 (two details the notes missed, recorded), Orkin p15; Epic's HTN debugger category checked (an empty stub).

**Decisions** (also in decisions.md): audits at piece or milestone boundaries only; code refuses misuse; one note per code piece.

**Open questions**: moved to the newer entry.

**Next task**
- Enrique checks the debug view in PIE with a creature (plan lines, planning phrases, last failure).
- M2 executor piece 6: the programmer guide for C++ actions (`Abort`, removal from inside an action, `Context.Simulation`, End does not run when the world ends, keep handles rather than `FindAgent` pointers between calls, weak references to actors, executor calls only inside a hold and what the store protects outside one (points 41-42), and what each log warning means). Then tick the executor task, and a planning-chat audit of the whole executor task (a task boundary).
- Four C4305 warnings in EcoAgentUpdateTests (lines 700-799, a double frame time passed as a float), from 0ba52a7's tests; fix with the next change to that file.

**Numbers**: 208 tests passing: 71 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 5 cursor), 13 needs (8 state, 5 definition), 71 agents (14 store, 22 planning, 21 update, 3 subsystem, 4 component, 7 debug), 17 goals (4 definition, 13 selection) and 36 actions (31 execution, 5 action). Benchmark not re-run (planner search unchanged): 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-09 (Planning-chat audit of 8a567e3..e3896fa: no bugs; text fixes)

**Done**
- No bugs, so under the stopping rule (decisions.md, 2026-12-09) nothing reopens the store or warning work. Each item checked against the code first; all held.
- Text and test comment (9c3da00): `AddAgent` and `RemoveAgent` cover point 42's waiting adds; the missing-need warning leads with fixing the Need tag, says a cleared Need makes a fallback scored by its weight alone, and names a goal with no tag by its place in the list (test-first: red on both expected messages); `WaitingCreatureIsRemovedOnce` says why the rabbit is free before the next Add (confirmed by deleting the `EcoAgentUpdate::Remove` call: the Add then got a new index). Also split two statements b153433 had left on one line in the missing-need test.
- Docs: point 41's change line for point 42; the 2026-12-09 Decisions line says the leans were taken except the per-store "reported once" set, deferred to M4.

**Decisions**: none new; points 42 and 43 stand as the audit accepted them.

**Numbers**: 202 tests passing.

## 2026-12-09 (Planning-chat audit of 3f23a08..8a567e3)

**Done**
- This PC was 27 commits behind GitHub at the start; fast-forwarded to 8a567e3 before any work.
- Findings checked against the code; all held (B1 reproduced by a test before the fix):
  - B1 became point 42 (c932aa5): an apply that keeps a creature for its action call also keeps every add, so no append can move that creature's slot; while it waits, an `Add` outside a hold queues too (`MustAddWait`), which also covers a direct add from its own call, and `Remove` cancels a waiting add outside a hold. Design note points 42-43 in the same commit.
  - T1 and T4 (c932aa5, 0ba52a7): the fox-rabbit-egg case; a waiting creature is removed once; an add from it waits and can be cancelled; a second apply keeps it again with a second warning.
  - D2 became point 43 (3a6d119): a fact past the limit is reported once per build, not once per list naming it. The per-creature repeat of the add-time warnings and their missing creature name (D3) wait for M4, recorded in the species task.
  - D1 (2df64fe): point 41's claim narrowed in the store, `EcoPlanExecution.h`, `EcoAgentUpdate.h` and the note: only a creature removed during its own call is protected, from frees and moves.
- Every piece test-first, each test seen failing for the right reason, with hand mutations, all caught. A mutation restored with PowerShell `Copy-Item` kept its old timestamp, so the build skipped it and six tests failed until the file was touched; restores now use `cp`.

**Decisions** (also in decisions.md): points 42 and 43 (Enrique took Claude's leans, decision 1 sharpened to "never frees or moves a creature it knows is mid-call", except the per-store "reported once" set, which was deferred to M4 (point 43)); after the next audit only bugs reopen this work.

**Numbers**: 202 tests passing.

## 2026-12-08 (Planning-chat audit of 2c096d5..3f23a08)

**Done**
- Findings checked against the code; all five held:
  - B1: LoopInsideRemovalIsSkipped counted a once-per-session ensure; now only swallowed (0c480bc).
  - D1 became point 41: an action call outside a hold that removed its own creature freed state still in use. The store now never frees a creature mid-call: it logs a warning, raises an ensure naming the action, keeps it hidden and frees it at the next hold; `EcoPlanExecution.h` says to call `Tick`, `UpdatePlan` and `Abort` inside a hold (02a5d9d, 1678868, f72cb0f).
  - D2: clones made before 3f23a08 keep CRLF files. Reproduced on a temporary clone (119 files); a one-time refresh on a clean tree fixes it, leaving only the .bat files CRLF.
  - T1: removing a creature added in the same hold returns true, then false (0c480bc).
  - T2: a creature added from a removal nested in the loop appears only when the loop ends (0c480bc).
- Text fixes (cc34687): subsystem `AddAgent`, `RemoveAgent` and `FindAgent` comments; End not guaranteed at world end or after a direct store removal; "hold" wording in the store; decisions.md header and the point 37 change line; point 13 marked amended; the line-ending comments checked against the 5.8 source (`LINE_TERMINATOR` is CRLF on Windows for .ini and JSON writers) and VS Code (EditorConfig needs the extension).
- Warnings (b153433): every ensure on a path that can repeat also logs a warning; adding a creature warns about an empty action entry, an action costing 0 or less and a goal driven by a missing need; an action failing without a reason is named. Each warning has a test; StartingFactsInOneGroupAreReported no longer counts an ensure. Designer guide updated.
- Every piece test-first with hand mutations, all caught, except the warnings, written before their tests and then mutated one by one.

**Decisions** (also in decisions.md): point 41; LF line endings (3f23a08); the one-time refresh for old clones; warnings beside ensures that can repeat.

**For Samuel** (once, in a clone made before 3f23a08, in Git Bash): check `git status --porcelain` prints nothing (`reset --hard` discards local edits), then run `git rm --cached -r -q .` and `git reset --hard`.

**Numbers**: 196 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 61 agents (14 store, 21 planning, 16 update, 3 subsystem, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 35 actions (30 execution, 5 action). Benchmark not re-run (planner unchanged): 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## Earlier sessions (summary)

2026-12-08: Executor pieces 3 and 4 (an out-of-range plan action fails; `Abort` ends the running action without a failure and waits when asked during the creature's own call; removal aborts first; GC references reported in code; the action context carries the subsystem and handle). Audits settled points 30-33 (a recently failed goal can take a free creature but not interrupt a running plan; a goal without a plan is skipped until its facts change; a running plan is dropped only when its goal is met or a better goal has a plan). The audit of b90be0b..2c096d5 brought points 37-40: store changes held until the outermost loop or removal ends (`FEcoAgentStore::HoldChanges`), `EcoAgentUpdate::Remove` returning whether the creature was alive, a pending add cancelled only by a handle with its generation, and `EndPlay` checking for a null world. Build scripts read `UE_ROOT`; `EngineAssociation` is "5.8". Last numbers: 189 tests.

2026-12-07: Executor piece 1 (satisfied facts turn false at their threshold, a met goal scores 0, the Actions guide page); the audit of b506625..d29fb81 settled points 20-21. Settings deny `git push` and attribution; the project-file hook; the close-milestone skill; Unreal MCP deferred to M6 (docs/notes/tooling-unreal-mcp.md). The playground moved to `docs/playground/`, published on GitHub Pages by its own workflow and linked from README, then polished after an Impeccable audit. Then points 22-29 test-first (satisfied-fact ids cached, NeedNotRelieved, NoPlan falls through goals above 0, a running plan kept unless a higher goal has a plan, a failed goal waits one re-score interval) and the subsystem wiring (`EcoAgentUpdate::Tick` runs one creature's frame; one shared scratch). Last numbers: 162 tests.

2026-12-04 to 2026-12-06: the plan executor built in reviewed pieces: the `FEcoAction` contract and Wait action, `FEcoAgentPlanning` turning a creature's actions and goals into planner data, `FEcoRunningPlan`, and `EcoPlanExecution::Tick` (f9ef029). A planning-chat audit settled points 14-19 (unknown ids, exclusive groups as parent tags, starting facts, satisfied facts with a threshold so goal facts become false again). The first fresh-eyes review (M1, docs/audits/m1-fresh-review.md) found two real bugs, fixed: RunTests.bat reporting success on a crash, and a negative budget crashing the editor. Renames to the `FEcoPlan…`/`…Definition` naming rule; README gained the "In development" line; REFERENCES.md lists only applied references. A naive playground first lived as a tracker tab and showed populations collapse without refuges. Last numbers: 140 tests; 20 actions 1.20e+06 plans per second.

2026-12-03: M2 needs, goal selection and the minimal debug view. Needs are subsystem-owned deficits from 0 to 1, evaluated when read, with one urgency curve (docs/notes/m2-needs.md). Goals score urgency × weight with inertia and fading discouragement, re-scored on a staggered timer (docs/notes/m2-goal-selection.md). The "EcoSim" Gameplay Debugger category shows needs and goal scores. The executor design note (docs/notes/m2-executor.md) and `FEcoPlanCursor`. User guide skeleton with Needs and Goals pages. References read for needs and the executor: Graham, Lewis, Ghallab et al., Jacopin's analytics talk, Côté, Anguelov, Ramsey, Subnautica 2. Last numbers: 104 tests.

2026-12-01 to 2026-12-02: M2 started with the action contract (docs/notes/m2-action-contract.md): true and false preconditions and effects, exclusive groups, the nullable `IEcoWorldCheck` asked only for flagged actions, costs of 0 or less unusable. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-26 to 2026-11-30: M1 finished and closed with its quiz (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). Regressive A* (docs/notes/m1-regressive-search.md), reusable scratch, a development-only trace, the benchmark and a 200-domain oracle test. Designers became the main users, with a user guide from M2. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-13 to 2026-11-25: M0 closed; M1 tasks 1-3 (RunTests.bat, fact registry, world state, type headers); README rewritten for plugin users with references in REFERENCES.md; CLAUDE.md gained the working agreement (small reviewed pieces, never push, re-read references when applied, the quiz, the Numbers line). Many talks and papers reviewed, takeaways in docs/references.md and the reading map. Lesson: sync the claude.ai Project before asking a planning chat for whole files, or it works from an old copy.

2026-10-28 to 2026-11-04: plugin skeleton (EcoSim, EcoPlanner, EcoSimEditor on `FDefaultModuleImpl`), Git with LFS, the M0 audit, docs/brief.md and design notes; genetics joined the core plan; C++ core with a thin Blueprint wrapper; Unreal's debug tools only.
