# Session log

Newest first. Keep the last ~10 entries, each short: what was done (with commits), decisions, open questions, next task, numbers. The newest entry holds the full list of open questions; older entries are summarised at the bottom.

## 2026-12-22 (M2.5.2 started: costs note, M2.5.2.1, M2.5.2.2; Enrique's audit of the plugin code)

**Done**
- M2.5.2 Costs: design note (notes/m2-costs.md), seven steps.
- M2.5.2.1 Costs in the planner: `FEcoPlanRequest::Costs`, one cost per action, used by the check, the heuristic and the path cost. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): a left-out action's cost is not checked; the cost warning gives the cost and where it came from; three test gaps closed.
- M2.5.2.2 Search pruning and endings: a state already reached with no more actions at no higher cost is skipped; `NodeLimit` and `DepthLimit` replace `BudgetExhausted`. A species-like benchmark: three needs went from no plan at 256 nodes to a plan at 153. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): a depth cut counts only when it hides a new state; four test gaps closed.
- M2.5.2.3.1 Costs in the plan update: `Cost Per Distance` on `FEcoAction`, for the action that travels to a target; `FEcoAgentPlanning::GetActionCost`; the plan update gives the search one cost per action when distances count, and then does not remember a search that hit the node limit.
- Reviewed (piece-reviewer on M2.5.2.3.1, extra-high; no bugs; Enrique took Claude's leans), fixed with M2.5.2.3.2: a test for a target against an action with none; the note on plans with two targets; a species benchmark with far targets (211 of 256 nodes for three needs); the planner's cost warning; what architecture.md says of failed searches.
- M2.5.2.3.2 Cost function on actions (Enrique's design): `FEcoAction::GetExtraCost` replaces the shared `Cost Per Distance`, which moves to the move-to-target action (M2.5.2.5) as a cost per centimetre; a search that hit the node limit is remembered with its costs. Reviewed (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): the cost context gives the subsystem; three test gaps closed.
- M2.5.2.3.3 Costs in the debug view: the running plan keeps what each step cost when it was made; the view shows the plan's total and each step's cost, in two parts when the action added to its Cost; guide page updated. Reviewed (piece-reviewer, high; no bugs; Enrique took Claude's leans): a step with no kept cost says so; what the other actions cost joins the view with M2.5.2.5; two test gaps closed.
- M2.5.2.4 Lost target: before each call of a running action, a plan whose target is gone ends as an abort, with nothing discouraged, and the same update plans again; the debug view shows the last lost target; guide page updated. Reviewed (piece-reviewer, max; no bugs; Enrique took Claude's leans): an action that uses up its target too early returns Running; four test gaps closed.
- M2.5.2.5.1 Move-to-target action: `FEcoAction_MoveToTarget` walks to its target's stored location and adds `Cost Per Distance` (0.001 per centimetre by default) to its cost; `FEcoAction::NeedsTarget`, and a warning for such an action with no Target Kinds; a new failure reason, `NoTarget`.
- Enrique's audit of all plugin code at 7d5ceb9, made with Opus 5.6. Bug 1: an action that lowers its need as it runs was cut short by any rival, the fallback included, so no drink or meal finished in 30 simulated minutes; a running plan now holds its goal's urgency, which can rise but not fall. Gap 1: creature handles and the store's definitions passed by value. Questions 1 and 2 recorded.

**Decisions** (also in decisions.md): the M2.5.2 note's; the held urgency, replacing executor point 33's rule; handles by value; what a failed search with distance costs remembers, and dominance pruning in M2.5.2.2.

**Open questions** (for planning; the full list)
- Creature size and NavMeshes (review of 2d D1, premise corrected by the planning-chat audit of piece 2): `bUseAgentRadius` settles only arrival. The capsule also sets the creature's nav agent radius and height (`UNavMovementComponent::UpdateNavAgent`, while the movement component's Update Nav Agent With Owner's Collision is on), and `AAIController::BuildPathfindingQuery` picks the NavMesh with `GetNavDataForProps(GetNavAgentPropertiesRef())`. With one supported agent every creature gets the main NavMesh, one clearance for all; with several, `UNavigationSystemV1::GetNavDataForProps` picks the smallest NavMesh whose agent radius and height are at least the creature's, else the largest below. The per-creature settings already exist on the movement component: Update Nav Agent With Owner's Collision and Nav Agent Props (Agent Radius, Agent Height, Preferred Nav Data); Karlsson's half shoulder width goes in Agent Radius. Options: (a) no EcoSim flag, the guide explains both cases and those settings (lean); (b) an EcoSim property writing the pawn's nav agent values; (c) the M4 species asset names a supported agent. Guide step 5 follows the outcome. Also (review of 3c): a creature bigger than every supported agent silently gets a smaller agent's NavMesh. The planning-chat audit of the locomotion task confirmed `GetNavDataForProps` (one supported agent: the main NavMesh; several: an exact match, then the best fit with matching bCanFly, else the main NavMesh) and adds a sub-lean: warn once per creature when the chosen NavMesh's agent radius is smaller than the creature's.
- `GetCurrentGait` in AnimBPs with thread-safe update (planning-chat audit of piece 2): a direct call from a thread-safe function needs `BlueprintThreadSafe` (AnimGraphNode_CallFunction.cpp), and Property Access to a getter without it compiles with a warning and runs on the game thread before the event graph, cached (AnimBlueprintExtension_PropertyAccess.cpp). Options: mark the getter `BlueprintThreadSafe` (it reads state the game thread writes), or a read-only property updated on the game thread. Settle with the first AnimBP that reads the gait.
- Locomotion, from the review of 3a: a creature off its NavMesh gets `OffNavMesh` from the point query but `NoPath` from `MoveTo` (pathfinding fails at the start the same way); whether `MoveTo` should project first and say `OffNavMesh` too (confirmed by the planning-chat audit of the locomotion task: an off-NavMesh start fails `InitPathfinding`, so `MoveTo` reads NoPath). Tied to Wander: Wander fails at once on `OffNavMesh`. Planning lean: if `MoveTo` projects first and says `OffNavMesh`, make it a standard `EcoMoveFailure` reason and decide once whether actions retry it (Wander within its three); otherwise keep failing at once until the graybox shows creatures spawning in the air.
- NavMesh world tests and host-project settings (review of 2d, D3; before the Fab gate): several supported agents or a different crowd manager class can break them; the test world detects only a missing NavMesh or cube. Also (the planning-chat audit of the locomotion task): `TargetBackInReachArrives` relies on the NavMesh's 0.5 s goal observation (`ANavigationData::ObservedPathsTickInterval`) and a Character's default walk speed, and any engine warning in a host project's test world now fails the world tests. Document or detect before release. Also (review of Update Location): world origin rebasing (`UWorld::SetNewWorldOrigin`, off unless `bEnableWorldOriginRebasing`) shifts actors and navigation but not the target list, so distances go wrong after a rebase; no code now (Claude's lean), list it as unsupported or warn once.
- M8 mover swap: move ids count up from 1 in each locomotion, so a tracker detects only ids past its latest; an action that kept an id from a creature's old locomotion could stop or read an unrelated move on the new one (piece-reviewer on 2a). Settle when M8 swaps movers mid-action, for example by ending running actions on a swap.
- Subsystem: no held way to run or abort a plan from outside its update (its store is private); M3's debugger needs one, such as `AbortAgent(Handle)` holding the store itself (O2, audit of e3896fa..9036eef; joins point 37's question about future callers).
- M2 executor: a creature that removes itself still finishes its update that frame, so a plan chosen then never runs, after one planner search (point 34). A goal that failed once waits the full Discouragement Seconds before interrupting an open-ended fallback such as a wander (point 30; kept by the Wander note, point 5, revisit in the replanning-triggers task); the same holds back an emergency goal such as Flee (point 32, revisit with M5 alertness and M6 fleeing). Once the world check is wired, a goal's no-plan record must expire (point 31). Any future caller that runs actions outside the loop (debug abort, M8 catch-up) must hold store changes (point 37); points 41-42 protect only a creature removed during its own call, so an add from any other call outside a hold can still move the slots (D1, audit of 3f23a08..8a567e3; open until such a caller appears).
- M6 foxes task (context-costs note, 9a): line of sight and hearing between predators and prey, through engine AI Perception or our own traces on the `Sense Range` query's candidates (Enrique wants engine perception revisited); and a range for losing a moving target larger than for finding it (9b).
- Targets, review of a1: no Blueprint off switch for a target (the component ignores Deactivate; adding and removing are C++ only). Settle when the graybox needs one.
- Targets, review of Update Location: a component whose target other code removed keeps its handle, and Update Location and EndPlay ignore it silently (reachable today only through a direct C++ `RemoveTarget`). Claude's lean: no ensure, since M5's eaten plant leaving the list is normal; M5's resources task decides how the component learns its target is gone.
- Targets, review of a3a: creatures whose CannotTell clears on the same frame (NavMesh tiles streaming in, a group landing) all re-score that frame and lose the stagger `EcoGoals::GetFirstEvaluationDelay` gives them, until their own events spread them again. Claude's lean: accept it, and use it as a test case for the budgeted update (size not measured). The same happens to creatures that lose the same target (review of M2.5.2.4): all re-plan in that frame and then re-score together; revisit with M2.7's throttling and M8's measurements.
- Context-costs task: whether `IEcoWorldCheck` stays (M2 close, note point 5), one plan candidate per target as roots of one search (note point 1, until two targets of one kind need different plans), float equality in cost ties.
- M5 births (Enrique's audit of the plugin code, Question 2): a creature added during the update always takes a new slot at the end, never a free one, so births and deaths grow the store without limit (20 creatures and 10,000 births: slot 10,019), and every update walks all the slots. Settle with M5's births, for example by reserving a free slot when the add is asked for.
- Facts: budget of 64 per species, set in each species' first design note; freezing the registry once groups exist; an exclusive group declared before its facts silently drops them.
- M2 close (fresh-eyes review): can a plain refusal (an ensure, then nothing) replace points 41-42's waiting creature and waiting adds, now that code refuses misuse instead of accommodating it?
- Later milestones: what stabilises the ecosystem, given the playground needed refuges and hunger-slowed mating (M5/M7); goal selection mode and a per-creature spread (M6); a compiled planning domain with private search internals (M4); genes blend or pick (M5); M5 alertness stored or derived; M7 reproducibility scope; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps; brief non-goals (save/load, multiplayer).
- M4 species task (plan.md:132): the exclusive-start warning depends on starting facts, which live on the component, per creature (m2-executor point 18). Unless the species asset takes starting facts too, that warning stays once per creature and should name the actor, not the asset; the other four add-time warnings become once per species as planned.
- From the audit of 3f23a08..8a567e3, neither done nor recorded until now:
  - decisions.md calls a cost of 0 or less designer data, but Cost has ClampMin 0.01 (EcoAction.h:133), so it comes from C++ or script.
  - The exclusive-start warning names one fact (EcoAgentPlanning.cpp:70). The other is known at :65; the group's parent tag is not, since `AddExclusiveGroup` stores members only.
  - The old-clone refresh (decisions.md, 2026-12-08): the clean-tree check should be `git status --porcelain --untracked-files=no` (`reset --hard` keeps untracked files), and the steps should say the next build recompiles the whole plugin.
- Which playground parameters map to species asset values, so a playground run and an Unreal run of the same setup can be compared. Settled when the M7 browser-view task starts.
- Animation (raised by Enrique, 2026-12-10): whether to amend executor point 11. Point 11 (m2-executor.md:38: actions never drive animation or movement directly), the execution-primitives rule (CLAUDE.md, architecture.md:8) and references.md:625 (no montages played from actions) already decide it, and Enrique's Anguelov takeaway (references.md:581) agrees. Anguelov objects to gameplay knowing animation parameters, transitions and graph topology (12.3-12.5), not only transitions; a montage in a slot maps onto his tracks (12.7), full-body or layered (a montage in the default slot replaces the whole pose). Options: (a) keep point 11: a thin animate primitive takes an animation tag (like the gait), plays the montage in a slot itself and returns a handle, which must also report notify-driven events (a bite landing, swallowing); keeps a test fake, creatures without a mesh in M8, and animators' ownership of the clip. (b) amend point 11 and the rule so actions play montages directly: simplest and Unreal's usual way, but loses the test fake, the M8 tiers without a mesh, and animators' ownership of the clip. Lean (a). Settle with the first animated action (reframed by the audits of fb799ea..bb1bb77 and bb1bb77..c17960e). Karlsson's footprint check (p53–57) fits (a): the primitive can test a clip's root motion for collisions before playing it (Enrique, 2026-12-14; see references.md).
- Locomotion re-entry (review of 2c, D5; not reachable today): a listener of the old move's abort calling the same locomotion's `MoveTo` inside `MoveTo` would leave the inner move Moving forever (the engine drops it) and its target bound. Whether `IEcoLocomotion::MoveTo` documents itself as not re-entrant, or the adapter refuses re-entry with an ensure. Planning lean: both, refuse with an ensure and a guard, and document `MoveTo` as not re-entrant.
- Wander's fallback fact (executor point 20; planning-chat audit of the locomotion task): Wander lists a fact the fallback goal requires and never makes it true. Planning lean: M4 validation rules: a fact only an open-ended action makes true must not be another action's precondition, nor made true by an action that completes. Optional: a planner rule that an open-ended action (`IsOpenEnded()` on `FEcoAction`) is only a plan's last step.
- Radii just above the arrival distance (D3 of the 3d review; planning-chat audit of the locomotion task): kept with no warning; the guides explain it.
- M4 asset validation: Wander's Min Pause above Max Pause (today only its tooltip says to keep Min at or below Max; the pause still falls between the two).

**Next task**
- M2.5.2.5.2 Costs of the other actions in the debug view (notes/m2-costs.md).
- Enrique's hand checks (unchanged from 2026-12-11). Karlsson watched on YouTube (2026-12-14): his half-shoulder-width radius waits for the creature-size question before guide step 5 cites it and Karlsson joins REFERENCES.md.

**Numbers**: 391 tests and 6 benchmarks passing. Benchmark: 20 actions 1.21e+06 plans per second, 50 actions 7.51e+05, 100 actions 5.48e+05; species-like, three needs 4.74e+04, with far targets 3.51e+04 (2.3e+04 and no plan before pruning).

## 2026-12-14 to 21 (Wander 3c, 3d and their reviews; locomotion task done; its planning-chat audit)

**Done**
- `MakeEngineRequest` renamed `MakeAIMoveRequest` (Enrique: no "Engine" in our names; coding standard).
- Wander 3c: `IEcoLocomotion::GetLatestMove` (from `FEcoMoveTracker::GetLatest`), and the debug view's Move line (`Move 12  Moving`, `Failed, Stuck`, `none yet`, `no locomotion`), serialized for networked viewers; the debug-view guide page explains it and how to spot order spam. Anguelov ch. 12 re-read (12.7: order-spam detection). Three tests; three mutations, each caught.
- Review of 3c (piece-reviewer, max; no bugs; Enrique took the leans): the move's path read from path following, the query's arrival warning, the `NoNavMesh` and bump wording. Three tests (one replaces `RandomPointsNeedAStep`); five mutations, each caught.
- Wander 3d: Wander's world test on the NavMesh, the sampling-filter test (the test world can hold a patch of a test nav area), the Wander tooltips and the `IEcoLocomotion` point-query contract; the designer Actions page (Wander), the movement page's reasons (`NoReachablePoint`, `OffNavMesh`, `NoLocomotion`), and the C++ page's Moving the creature and Writing a locomotion sections. Four mutations, each caught.
- Review of 3d (piece-reviewer, max; no runtime bug; Enrique took the leans): the test patch uses the engine's obstacle area (a test area class would be saved into host levels); the Wander world test counts refused orders and ends Wander mid-walk; new `TargetBackInReachArrives` (corrects the 3c note's "no test can tell"); guide fixes (custom AI controllers, radii just above the arrival, failed searches show only as the last failure, ids from another locomotion, what randomness changes). Four mutations, each caught.
- Locomotion task ticked in plan.md, with what is not built yet.
- Planning-chat audit of the locomotion task (977fa5a..a158028; no bugs): both test bases also override `SuppressLogErrors` (the project setting would drop elevated warnings and real errors); log-table legend and two rows; "is destroyed" instead of "leaves play" for a lost locomotion; the arrival distance stated with its 1.1 factor; the timing comment in `TargetBackInReachArrives`; open questions updated with the planning leans.
- The locomotion task's unbuilt steps moved in plan.md (Enrique took the planning lean): context in the request to M6's foxes task, the radius fallback to M4's traits task, corridor-only repaths and async queries to a new M8 task, Locomotion at scale.
- Context-costs design note (docs/notes/m2-context-costs.md): all points settled (9a: targets within a `Sense Range`, no traces; 9c: no angle or line-of-sight filter in M2); Conway's and Higley's decks re-read, Dill's (GDC 2014) and Martin's (GDC 2025) slides read, the 5.8 AI Perception source checked for point 9. plan.md's task and architecture.md's target rule reworded to match.
- Targets note for piece (a) (docs/notes/m2-targets.md): settled on Claude's leans; Evans 2011 and Nightingale re-read; the engine's hierarchical reachability test found (corrects the Kogelnig note in references.md).
- Targets a1: the target component, list and handles. Review of a1 (piece-reviewer, max; no bugs; Enrique took the leans): `Value` at or below 0 and unknown kinds are no targets, parent matching for kinds, target pivots on walkable ground; three test gaps closed.
- Enrique then removed the target's `Value`: M2 scores distance alone, and each kind of entity's data becomes a typed struct in M5's resources task (Evans 2011 leaves REFERENCES.md until then). New coding-standard rule: every edited number is clamped to what it means.
- DQ2 settled (Enrique chose option A, as Smart Objects): the target component's `Update Location` (Blueprint-callable) writes where the actor is now into the list (`SetTargetLocation`, `FEcoTargetList::SetLocation`); targets never follow their actors on their own. Two tests; two mutations, each caught.
- Review of Update Location (piece-reviewer, high; no bugs; Enrique took Claude's leans, 2026-12-15): the list test also moves a later slot (a write to slot 0 passed before; now caught); the no-handle comment and the tooltip name every case. Into the targets note: a3's debugger line shows how far a target's actor is from its stored location (development builds), the guide names physics and attached actors; piece (b)'s move goes to the stored location.
- Targets a2 split in two (Enrique took Claude's leans on its details; targets note): a2a `IEcoLocomotion::GetLocation` (the pawn's nav agent location) and `CanReach` (Reachable, Unreachable or CannotTell; the NavMesh adapter projects both ends, then the engine's hierarchical test; new reason `TargetOffNavMesh`), the fake's answers, the C++ guide's locomotion section. Eight tests; four mutations, each caught.
- Review of a2a (piece-reviewer, max; Enrique took Claude's leans, and chose the pawn's location everywhere): the height compensation counted twice in `CanReach`'s projections (a new test raises it; red before the fix); a full search when cluster links are compiled out; the pawn's `GetNavAgentLocation` in `CanReach`, the point query and the setup check; a strip of excluded area across the test ground catches a path test that drops the controller's filter (mutation caught). Comments say a cluster test only proves connection. Into the note: a2b refuses answers with no reason; a3 reselects after CannotTell at the next update, and gets a table of reach reasons.
- Targets a2b: `FEcoTargetList::Select` (nearest target of a kind or a kind under it, closer than the range, reachable; stops at CannotTell; keeps the nearest unreachable and counts the tests; refuses a reach answer with no reason). `Sense Range` moved to a3, where it is first read. Ten tests; six mutations, each caught, after one exposed a weak test (exact kind matching passed `KindsUnderTheKindCount`, now fixed).
- Review of a2b (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): an outcome enum on the selection; `NoneOfKind` apart from `NoneInRange` (with the nearest distance); `MissingReason` for reach answers without one, CannotTell included; empty kinds refused by `Select`, kinds missing from the project's tags by `FEcoTargetList::Add`; candidates copied before the reach tests; the warning names the creature. Into the note: keeping the current target is a3's rule. Three new tests, two extended; five mutations, each caught by its own test.
- Targets a3 split in three (Enrique took Claude's leans; targets note): a3a selection on the creature, a3b actions left out of the search and the plan's targets, a3c the debugger line and guide pages.
- Targets a3a: `Target Kind` on actions, `Sense Range` on the agent component, the creature's target kinds (unknown kinds warned about and never selected), one selection per kind at every re-score, kept on the creature; after CannotTell the selection alone runs again at each update until its outcome changes, which re-scores at once. Seven tests; eight mutations in three rounds, each caught.
- Review of a3a (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): unknown kinds read `UnknownKind`; no retry for a CannotTell without a reason; the target list required; a warning for a negative Sense Range (the root Target kind means any target, with no warning: Enrique); three test gaps closed (two of the reviewer's mutations passed before, now caught); the wrong `MatchesTag` reason corrected in the comment, the note and decisions. Four new tests, two extended; six mutations in two rounds, each caught.
- Enrique reverted the review's unknown-kind handling (overengineering: tags change only in the editor, and the engine warns on load; an unknown kind now reads NoneOfKind) and the root-kind warning (the tooltip states the rule). Every specific example removed from comments, tooltips, warnings and errors across the plugin (new coding-standard rule).
- Deleted tags (Enrique chose option A after an audit of every tag check): no EcoSim check anywhere. The target component no longer refuses a kind the project's tags lack, and `FEcoTargetList::Add` refuses only an empty kind; the engine's load warning and `MatchesTag`'s own ensure report a deleted tag, as they already did for fact tags in exclusive groups. The component's warning for no Kind stays.
- Targets a3b split in two (a3b1, a3b2). a3b1: actions whose kind has no chosen target are left out of the search (`FEcoPlanRequest::LeftOutActions`, folded into the search's unusable actions; flags of another size warned about and ignored); each action's kind index on the creature's planning data; the no-plan record also keeps the left-out flags, so a target found re-plans a goal whose facts did not change (skip renamed "nothing changed"; debug-view and goals guide lines updated). Four new tests, one extended; eight mutations, each caught.
- Review of a3b1 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): four test gaps closed (each a mutation every test passed, now caught); empty left-out flags for a creature with no target kinds; the Target Kind tooltip, `UpdatePlan`'s comments and two guide lines corrected. The switching constraint for (c) and (d) recorded on context-costs point 7 (Enrique raised separate actions per kind competing).
- Target kinds as a set (Enrique, after asking how an action limits the kinds it selects): `Target Kinds`, a tag container, replaces `Target Kind`; `FEcoTargetList::Select` takes the set and matches any of it (`MatchesAny`); `FEcoAgentPlanning::TargetKinds` lists each distinct set once. Two new tests, the rest moved to sets; four mutations, each caught.
- Review of the kind sets (piece-reviewer, high; no bug from editor data; Enrique took Claude's leans): sets copied through `AddTag` in `Build` (a set built in C++ with a repeated tag could merge into another); two test gaps closed (each a mutation every test passed); the `Select` warning, its C++ guide row and the note's old bullets corrected; the tooltip says actions sharing a target name the same set. Enrique: targets that give more energy should be preferred, through point 3's cost-over-worth score with M5's resource data.
- Targets a3b2: a plan keeps one target per set of kinds, chosen when it is made (`FEcoRunningPlan::Targets`), and an action reads its own (`FEcoActionContext::GetTarget`, a field since its review); a later selection does not move them, and an aborted action's End still reads its own. Three tests; six mutations, each caught (one only after the abort test also checked that the new plan holds none of the old plan's targets).
- Review of a3b2 (piece-reviewer, max; no bugs; Enrique took Claude's leans): the target is a context field the executor fills (`FEcoActionContext::Target`) instead of `GetTarget()`, so hand-built contexts in action tests can carry one; two test gaps closed (each a mutation every test passed); the `Targets` comment and the note's "while the target exists" corrected. For the costs piece: a lost target re-plans without discouraging its goal, and `Build` warns about an action that needs a target but names no kinds.
- Fixed IDs for tasks, pieces and steps (Enrique's suggestion, Claude's lean on the details): M2's tasks numbered M2.1 to M2.12 in plan.md; context costs and targets is M2.5, its pieces M2.5.1 to M2.5.4, the targets steps M2.5.1.1 to M2.5.1.7 (both notes map the old names); options are numbered, review findings are Bug, Gap, Question and Text n. Replaces "tasks by name, never by number" (decisions, superseded); CLAUDE.md says how to use them.
- M2.5.1.7 Targets: debugger section: a Targets section in the debug view, one line per set of kinds (the target chosen at the last re-score and its distance, or why none was with its numbers; the plan's target when it differs; an actor away from its stored location); the debug-view page explains it. Four new tests and the serialization test extended; seven mutations, each caught. a3c split in two: M2.5.1.7 and M2.5.1.8.
- M2.5.1.8 Targets: guides: the designer Targets page, the Target Kinds row on the Actions page, the C++ guide's "Working on a target". M2.5.1 Targets is done.
- Review of M2.5.1.7 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans): NoneInRange names its nearest target (with drift); one retry rule shared by the update and the debug view's heading; debug code behind `WITH_ECOSIM_DEBUG`; a reused-slot case in the plan-target test; three debug-view texts and two targets-page rows corrected.
- Comment lines at most 120 columns, broken into balanced lines at sentence or clause boundaries (Enrique; coding standard); every source file rewrapped by script (words unchanged, checked).
- Planning-chat audit of M2.5.1 Targets (c3eb7ac..8acc844; no bugs; Enrique took Claude's leans): for M2.5.2, the executor re-plans without discouraging when the plan's target handle finds nothing (a move failing toward a target that exists stays a failure); a derived arrival fact per set, named by the move's `Arrival Fact`; targets bound when the plan is made (the "bound when the action starts" records changed); effective costs checked in the search, a rate per metre; BudgetExhausted not remembered with distance costs. For M2.5.3: the move's switching contract and `FEcoTargetList::Measure`. Wording fixes in the notes and decisions.md; the guides keep a lost target as a failure until M2.5.2 builds the new rule.

**Decisions**: the 3c review's two change lines, the 3d review's (test code uses engine nav areas only), the audit's (`SuppressLogErrors`), where the locomotion task's unbuilt steps went, and targets (context-costs note, points 1-8, then point 9 as change lines), and targets piece (a) (targets note), removing the target's Value, Update Location and its review, a2's details and their review, a2b and its review, a3's details and the a3a review, and clamping every edited number to its meaning, in decisions.md.

**Open questions**: moved to the newest entry.

**Next task**
- Enrique's hand checks (unchanged from 2026-12-11). Karlsson watched on YouTube (2026-12-14): his half-shoulder-width radius waits for the creature-size question before guide step 5 cites it and Karlsson joins REFERENCES.md.
- M2.5 Context costs and targets: M2.5.1 Targets (notes/m2-targets.md) done; next M2.5.2 Costs (distance costs in the search and the move-to-target action; context-costs note), which takes the review of M2.5.1.6's lean (`Build` warns about an action needing a target with no Target Kinds) and the M2.5.1 audit's outcomes (context-costs note, points 4-6 and 8).

**Numbers**: 343 tests and 5 benchmarks passing. Benchmark (re-run after a3b1, planner unchanged since): 20 actions 1.16e+06 plans per second, 50 actions 7.42e+05, 100 actions 5.52e+05, within a few percent of the last run.

## 2026-12-13 (Review of Wander 3b)

**Done**
- Review of 2da4d3d..a4d8957 (piece-reviewer, max: the range holds the 3a fixes to `OnRequestFinished`; Enrique took the leans or chose). A move short of its goal is told from its own path, so another listener's instant move can no longer make it read Arrived (the 3a `Interrupted` case is gone). The point query skips points a default move reaches without a step, so a radius within the creature's arrival finds none instead of standing it still. `NoNavMesh` is a setup reason for moves and queries, warned once; three world-free tests that relied on a world without a NavMesh moved or changed. `static const FName` for the radius warning key; `End` with no locomotion is tested; Wander's Radius only refuses negatives; tooltips on the retry pause and Min above Max. Wording: the bump claims in the adapter and Wander notes and reference-usage.

**Decisions** (also in decisions.md): the review changes above; `OffNavMesh` still fails Wander at once; NaN is not checked (coding standard).

**Open questions**: moved to the newer entry.

**Next task**
- Enrique's hand checks and Karlsson slides 6-9 (unchanged from 2026-12-11).
- Wander 3c: the debug move line; then 3d: Wander's world test, the sampling-filter test, tooltips and guides (the movement page's reason table gains `NoLocomotion`, `NoReachablePoint` and `OffNavMesh`).

**Numbers**: 275 tests and 5 benchmarks passing; benchmark not re-run (planner unchanged).

## 2026-12-12 (Wander 3b: the action)

**Done**
- `EcoPlanner.h` moved to the planner's Public folder, `LogEcoPlanner` exported; `WarnOnce` folded into its callers (Enrique; coding standard: a longer body over many small functions).
- Wander 3b: `FEcoAction_Wander` with its instance data, and the standard reason `EcoMoveFailure::NoLocomotion`. Settled with Enrique (docs/notes/m2-wander.md, "Settled for 3b"): a point within arrival reach is accepted, `NoLocomotion` is a standard move reason, the first move is ordered at Start, only the standard reasons are retried. The fake locomotion answers the point query with answers the test sets, and records each radius asked and each order's id. Eight world-free tests (EcoSim.Actions.Wander); red first, all eight failed; eleven hand mutations, each caught.

**Decisions** (also in decisions.md): the four 3b points above; extract a function only when several places call it or it needs its own test.

**Open questions**: moved to the newer entry.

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

## Earlier sessions (summary)

2026-12-08 to 2026-12-09: planning-chat audits of 2c096d5..3f23a08, 3f23a08..8a567e3 and 8a567e3..e3896fa (no bugs; text fixes). Executor points 41-43: the store never frees or moves a creature mid-call (an apply that keeps one also keeps every add); a fact past the limit is reported once per build. LF line endings, with a one-time refresh for clones made before 3f23a08. Every ensure on a repeatable path also warns. Mutation restores use `cp`, since `Copy-Item` kept old timestamps. Last numbers: 202 tests passing.

2026-12-08: Executor pieces 3 and 4 (an out-of-range plan action fails; `Abort` ends the running action without a failure and waits when asked during the creature's own call; removal aborts first; GC references reported in code; the action context carries the subsystem and handle). Audits settled points 30-33 (a recently failed goal can take a free creature but not interrupt a running plan; a goal without a plan is skipped until its facts change; a running plan is dropped only when its goal is met or a better goal has a plan). The audit of b90be0b..2c096d5 brought points 37-40: store changes held until the outermost loop or removal ends (`FEcoAgentStore::HoldChanges`), `EcoAgentUpdate::Remove` returning whether the creature was alive, a pending add cancelled only by a handle with its generation, and `EndPlay` checking for a null world. Build scripts read `UE_ROOT`; `EngineAssociation` is "5.8". Last numbers: 189 tests.

2026-12-07: Executor piece 1 (satisfied facts turn false at their threshold, a met goal scores 0, the Actions guide page); the audit of b506625..d29fb81 settled points 20-21. Settings deny `git push` and attribution; the project-file hook; the close-milestone skill; Unreal MCP deferred to M6 (docs/notes/tooling-unreal-mcp.md). The playground moved to `docs/playground/`, published on GitHub Pages by its own workflow and linked from README, then polished after an Impeccable audit. Then points 22-29 test-first (satisfied-fact ids cached, NeedNotRelieved, NoPlan falls through goals above 0, a running plan kept unless a higher goal has a plan, a failed goal waits one re-score interval) and the subsystem wiring (`EcoAgentUpdate::Tick` runs one creature's frame; one shared scratch). Last numbers: 162 tests.

2026-12-04 to 2026-12-06: the plan executor built in reviewed pieces: the `FEcoAction` contract and Wait action, `FEcoAgentPlanning` turning a creature's actions and goals into planner data, `FEcoRunningPlan`, and `EcoPlanExecution::Tick` (f9ef029). A planning-chat audit settled points 14-19 (unknown ids, exclusive groups as parent tags, starting facts, satisfied facts with a threshold so goal facts become false again). The first fresh-eyes review (M1, docs/audits/m1-fresh-review.md) found two real bugs, fixed: RunTests.bat reporting success on a crash, and a negative budget crashing the editor. Renames to the `FEcoPlan…`/`…Definition` naming rule; README gained the "In development" line; REFERENCES.md lists only applied references. A naive playground first lived as a tracker tab and showed populations collapse without refuges. Last numbers: 140 tests; 20 actions 1.20e+06 plans per second.

2026-12-03: M2 needs, goal selection and the minimal debug view. Needs are subsystem-owned deficits from 0 to 1, evaluated when read, with one urgency curve (docs/notes/m2-needs.md). Goals score urgency × weight with inertia and fading discouragement, re-scored on a staggered timer (docs/notes/m2-goal-selection.md). The "EcoSim" Gameplay Debugger category shows needs and goal scores. The executor design note (docs/notes/m2-executor.md) and `FEcoPlanCursor`. User guide skeleton with Needs and Goals pages. References read for needs and the executor: Graham, Lewis, Ghallab et al., Jacopin's analytics talk, Côté, Anguelov, Ramsey, Subnautica 2. Last numbers: 104 tests.

2026-12-01 to 2026-12-02: M2 started with the action contract (docs/notes/m2-action-contract.md): true and false preconditions and effects, exclusive groups, the nullable `IEcoWorldCheck` asked only for flagged actions, costs of 0 or less unusable. Benchmarks about 15-20% slower than M1 from the larger state key, left for M8. Last numbers: 62 planner tests; 20 actions 1.20e+06 plans per second.

2026-11-26 to 2026-11-30: M1 finished and closed with its quiz (worth re-reading: the heuristic's admissibility rule, and what negative effects do to backward search). Regressive A* (docs/notes/m1-regressive-search.md), reusable scratch, a development-only trace, the benchmark and a 200-domain oracle test. Designers became the main users, with a user guide from M2. Last numbers: 46 planner tests; 20 actions 1.39e+06 plans per second.

2026-11-13 to 2026-11-25: M0 closed; M1 tasks 1-3 (RunTests.bat, fact registry, world state, type headers); README rewritten for plugin users with references in REFERENCES.md; CLAUDE.md gained the working agreement (small reviewed pieces, never push, re-read references when applied, the quiz, the Numbers line). Many talks and papers reviewed, takeaways in docs/references.md and the reading map. Lesson: sync the claude.ai Project before asking a planning chat for whole files, or it works from an old copy.

2026-10-28 to 2026-11-04: plugin skeleton (EcoSim, EcoPlanner, EcoSimEditor on `FDefaultModuleImpl`), Git with LFS, the M0 audit, docs/brief.md and design notes; genetics joined the core plan; C++ core with a thin Blueprint wrapper; Unreal's debug tools only.
