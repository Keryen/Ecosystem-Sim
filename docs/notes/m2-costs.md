# M2.5.2 Costs (context costs, piece b)

Settled by Enrique on 2026-12-22 (Claude's leans on 1, 2 and 4; his own choice on 3). Builds on docs/notes/m2-context-costs.md (points 4-6 and 8, with the 2026-12-21 change lines from the planning-chat audit of M2.5.1) and the M2.5.1.6 review lean (`Build` warns about an action that needs a target but names no kinds). Sources re-read by Claude on 2026-12-22: Conway's Tomb Raider deck (slides 13-27: one plan candidate per target, "lowest cost", "the closest object might not be the best"; a parent that finds the target no longer valid cancels the plan or switches targets; a parent can change a child move's end position when the target moves) and Higley's Shadow of Mordor deck (Target X on slides 3 and 11-12; "Path distance is a set cost per action": Mordor's search costs did not include travel distance, so distance costs are EcoSim's own, after Conway's lowest-cost candidates); Kogelnig's speaker notes (weighted path searches can flood fill, so a path query per candidate is not cheap).

## Design note (what and why)

- Each search gets one cost per action: its base cost plus its `Cost Per Distance` times the straight-line distance to its set's chosen target, so the planner prefers the plan whose targets are nearer. A move-to-target action walks to its set's target, and a fact derived at each selection says whether the creature already stands at it. A target that leaves play ends the running action and re-plans without holding the goal back.
- Why: with targets chosen (M2.5.1), the planner still costs every plan the same wherever its targets are, and nothing walks a creature to a target; the arrival fact and the lost-target rule keep the planner's beliefs true once creatures move between targets.

## Settled (2026-12-22, Enrique)

1. **The heuristic's costs.** The audit's record says the heuristic keeps the base costs. But `EcoPlanner::Plan` already computes its per-fact bound once per search from the actions' costs (`CostPerFact`), so it can read the effective costs at no extra work; they are this search's real costs, so the bound stays admissible and is tighter, and the search expands fewer nodes. Settled: effective costs everywhere in the search (the check above 0, the heuristic, the path cost); this changes the 2026-12-21 record. Other: base costs for the heuristic, as recorded, which only weakens it.
2. **What distance.** Settled: the straight-line distance the selection already measured (3D, from where the locomotion says the creature stands), so no new query (Kogelnig's cheap estimate; the reach test already proved a path exists). Other: the NavMesh path length, one path query per chosen target per re-score, which can flood fill on large maps and adds a query the plan's cost does not need to be exact for.
3. **The property's name.** `Cost Per Distance`, as context-costs point 5 calls it (Enrique, 2026-12-22: Unreal's distances are in centimetres, so a "per metre" name next to them reads ambiguously). It stays a rate per metre, and its tooltip states the unit (Claude's lean, 2026-12-22): the debug view already shows every distance in metres. Other: `Distance Per Cost`, a distance with `Units` the editor shows and converts, where a larger value makes distance matter less and 0 needs a meaning of its own; a rate per centimetre, Unreal's unit, with values too small to read.
4. **The steps.** Settled, in this order, each its own piece with tests:
   - M2.5.2.1 Costs in the planner: `FEcoPlanRequest` takes an optional cost per action (empty: each action's own), used for the check, the path cost and the heuristic; costs of another size warned about and ignored, as left-out flags are. EcoPlanner only.
   - M2.5.2.2 Search pruning and endings: a state already reached with no more actions at no higher cost is skipped, and a search stopped by the node limit ends differently from one whose plans are all too long (Question 1 of Enrique's audit of the plugin code, decisions.md). EcoPlanner only.
   - M2.5.2.3 Distance costs on the creature: each action says what it adds to its cost (`FEcoAction::GetExtraCost`, M2.5.2.3.2); the plan update asks for it before the search; a search that hit the node limit remembered with its costs; the debug view shows each plan's cost.
   - M2.5.2.4 Lost target: the executor checks the plan's target before each action call; an empty handle aborts the action and re-plans now, keeping `CurrentGoal`, with no discouragement; the debug view says why the plan ended.
   - M2.5.2.5 The move-to-target action: has `Cost Per Distance`, per centimetre, whose tooltip says the nearest target of a set is chosen whatever its value (review of M2.5.2.3.1, Text 2) and states its range; the debug view then also lists what the actions not in the plan cost when it was made (review of M2.5.2.3.3, Question 1); walks to its target's stored location through `IEcoLocomotion`, keeps the handle it walks to and moves again when `Context.TargetHandle` differs; an action type says whether it needs a target, and `Build` warns about one with no Target Kinds.
   - M2.5.2.6 Arrival fact: `IEcoLocomotion` gives the creature's arrival distance; each set's `Arrival Fact` (named on the move action) is true while the set's selection is Chosen within that distance, refreshed at each selection. Its tests cover a target lost after arriving: the creature walks to the next one instead of using it from where it stands (review of M2.5.2.4); `UpdateIfDue` scores the goals before the selection, so the fact comes too late for that scoring.
   - M2.5.2.7 Guides: the designer Actions and Targets pages, the C++ guide's part on `GetExtraCost` and its warning, its "Working on a target" (a lost target is no longer the action's failure: audit Text 3; `Running` when it is used up too early) and its paragraph on aborted actions, the Goals page's list of when an action is stopped (review of M2.5.2.4, Text 1), the debug-view page; the designer Actions page's Move To Target; in the C++ guide, `NeedsTarget`, its warning, and naming the type in `TInstancedStruct<FEcoAction>::Make<FMyAction>(Action)`, which copies only the base action without it; from M2.5.2.6, `Arrival Fact` and `GetArrivalFact`, `IsAt` in the C++ guide's locomotion functions, and the Actions page's "never two at once"; an Exclusive Fact Group for the arrival facts of different places, the warnings about an arrival fact with no Target Kinds or shared with a need, and, on the Movement page, that a creature can count as at a target through a thin wall.
   Other: the move action first, so costs are tested with the real move, with a stale location fact until the arrival fact comes.

M2.5.2.1 as built (2026-12-22): `FEcoPlanRequest::Costs`; each action's cost for the search is resolved once, with its masks (`FEcoPlanActionMasks::Cost`), and read there by the check, the heuristic's per-fact bound and the path cost. A first version read it through a function at each child and cost 8-10% at 50 and 100 actions; with the cost in the masks the search is about 2-3% slower than before costs at 50 actions and up to 2.6% at 100 (each action's masks grew from 32 to 40 bytes). Four tests (one randomized: the request's costs search exactly as actions with those costs, nodes expanded included); six mutations, each caught.

Review of M2.5.2.1 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans, 2026-12-22): a left-out action's cost is not checked, so a caller need not give it a valid one; the cost warning gives the cost and says whether it came from the request or the action. Three test gaps closed. For M2.5.2.3:
- Whether an action is usable follows its base cost, so a distance can never make an unusable action usable; `Build` reads a negative `Cost Per Distance` as 0 with a warning. Other: checking only the effective cost, which would let a base cost of 0 pass whenever the target is far.
- Each step's cost and the plan's total are stored when the plan is made, for the debug view. Other: recomputing them when drawing, from distances that have changed since.
- One flag set by `Build`, "some action has a Cost Per Distance above 0", decides both whether the plan update fills the reused cost buffer and whether a search that hit the node limit is forgotten.

M2.5.2.2 as built (2026-12-22): `FEcoPlanScratch::LastNodeByState` gives, for each state (its needed facts, no longer its depth), the last node added for it; each node links to the one before (`FEcoSearchNode::PreviousForState`). A child is skipped when a node of that chain has no more actions at no higher cost; otherwise it flags the nodes it beats on both, which are then not expanded. Both count, so a cheaper path never hides a shorter one that fits `MaxDepth`, nor the other way round. `BudgetExhausted` became `NodeLimit` (other costs could find a plan) and `DepthLimit` (no plan is short enough, whatever the costs), each with its own text in the debug view. The new species-like benchmark (needs, one location group, false effects, one cheap action), before and after, three alternating runs each: three needs 256 nodes and no plan, now 153 nodes and a plan of 6 actions, twice as fast; two needs 62 nodes, now 40, 1.5 times as fast; no water 9 nodes and a depth cut, now 5 and NoPlan. The cost: about 7% slower on the small Competition search and 4% at 10 facts, no clear change at 20, 50 and 100 actions. Five new tests and the benchmark; seven mutations, each caught (two only after a test was added for each).

Review of M2.5.2.2 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans, 2026-12-22): a depth cut counts only when a cut child's state is new, so three needs with no water end as NoPlan, not `DepthLimit`; a state reached later in the search can still be over-reported. Failed searches measured in the species benchmark: 38 nodes for two needs, 140 for three (limit 256). Four test gaps closed.

## M2.5.2.3 Distance costs on the creature (settled 2026-12-22; Enrique took Claude's leans)

M2.5.2.3.2 below replaces what this section says of the shared property, its unit, `Build`'s warning, the flag and the memory; the rest holds.

What and why:
- An action's cost in a search is its `Cost` plus `Cost Per Distance` times the metres to its set's chosen target, both read at the re-score that plans. The planner then prefers the plan whose targets are nearer.
- The rate belongs to the action that travels: `GoToWater` has one, `Drink` keeps its `Cost` alone though it names the same target, as the creature already stands there (Enrique, 2026-12-22). Hence the default of 0. Anything else that should change a cost later joins distance in the one function that computes it.
- Distance chooses between plans for one goal, never between goals: needs choose the goal, cost chooses how to reach it. A goal with a single plan behaves as before. Other: the plan's cost lowering the goal's score, which searches every goal at each re-score and makes scores harder to tune; revisit if creatures look wrong walking past one need's target to another's.
- Each distance is measured from where the creature stands, also for a plan's second target, so a plan with two targets is only an estimate: too high when they lie the same way, too low when they lie on opposite sides (corrected after the review of M2.5.2.3.1). Other: measuring from the previous target, which makes a cost depend on earlier steps and breaks the pruning (the rule in decisions.md).
- `Build` warns once about a `Cost Per Distance` above 0 on an action with no Target Kinds, naming the action: it has no distance to measure. Other: the tooltip alone; greying the field out, which misses values set from C++.
- The debug view shows the plan's total and each step's cost; a step with a distance cost also shows its parts: `GoToWater 1.63 (1.00 + 6.3 m x 0.10)`.

How (Claude's proposal):
- `FEcoAgentPlanning` keeps each action's rate as `Build` read it (a negative one is 0, warned about) and `bHasDistanceCosts`, true when an action with Target Kinds has a rate above 0. One function gives an action's cost at a distance, for both the search and the debug view; a base cost of 0 or less is returned as it is, so a distance never makes the action usable.
- `UpdatePlan` fills one cost per action only when `bHasDistanceCosts`; otherwise the request's costs stay empty and nothing changes. The costs sit in a local array with inline room for 32 actions, instead of the reused buffer planned above: no allocation for usual creatures and no state shared between them.
- With `bHasDistanceCosts`, a search that ends as `NodeLimit` is not recorded, so the goal is searched again at the next re-score; every other ending is.
- The running plan keeps the total cost and, beside each set's target, the distance it was planned with. Each step's cost follows from those, so it shows what the search used, not the distance now.

Steps, each with tests first:
- M2.5.2.3.1 Costs in the plan update: the property, `Build`, `UpdatePlan`, the memory rule.
- M2.5.2.3.2 Cost function on actions: below; replaces the shared property, its rates and its flag.
- M2.5.2.3.3 Costs in the debug view: what the running plan keeps, the view and its guide page.

### M2.5.2.3.2 Cost function on actions (settled 2026-12-22)

What and why (Enrique, after M2.5.2.3.1):
- Each action says what it adds to its `Cost`: `FEcoAction::GetExtraCost`, 0 unless an action overrides it. Why: most actions never use a distance, and those that cost more for another reason need no new property on every action. Other: `Cost Per Distance` on `FEcoAction` (M2.5.2.3.1), a field most actions show and never use.
- `Cost Per Distance` moves to the move-to-target action (M2.5.2.5), as a cost per centimetre, Unreal's unit (Enrique; replaces the rate per metre). Values are small, 0.001 for 1 more every 10 m; the details panel shows six decimals. Until then only test actions override the function.
- An extra cost below 0 counts as 0, with an ensure and a warning naming the action, as it is a code mistake; the planner already refuses a total of 0 or less.
- The name says it is added: a function named for the whole cost invites counting `Cost` twice. Other: `GetDynamicCost`.

How (Claude's proposal):
- The function reads an `FEcoActionCostContext`: the creature (const), the chosen target, its distance in centimetres and the time. `UpdatePlan` asks each action once, before the search, so an extra cost can never depend on earlier steps of the plan (the pruning rule in decisions.md).
- An action left out for lack of a target is not asked, so one with Target Kinds always has a target when asked. Neither is one whose `Cost` is 0 or less: an extra cost never makes it usable.
- The no-plan memory keeps the costs of a search that hit the node limit, and that goal is searched again only when they differ; other endings do not depend on costs. Better than a flag: a creature that stands still does not repeat the search.
- The debug view (M2.5.2.3.3) shows the two parts, `GoToWater 1.63 (1.00 + 0.63)`, without the metres, as the extra part can be anything; the running plan keeps what each step cost in its search, and the extra part is the difference from its `Cost`. Its heading shows the total: `Plan for Goal.Drink  (cost 2.63 when made)`.

Review of M2.5.2.3.1 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans, 2026-12-22), closed with this step: a target against an action with none is tested; a species benchmark with far targets (each walk 8 dearer) takes 211 of 256 nodes for three needs, 153 near; the planner's cost warning says "from the request" only when the request's cost differs from the action's own. The gap on empty target tags went away with the shared property.

Review of M2.5.2.3.2 (piece-reviewer, extra-high; no bugs; Enrique took Claude's leans, 2026-12-22): the cost context also has the subsystem, read-only, so an extra cost can depend on the target itself; actions are asked once per goal re-score even when no search follows, so the function must be cheap (other: asking only before a search, more state in the loop, if a real one proves expensive); a moving creature whose goal keeps hitting the node limit searches it again at every re-score, accepted until a real species hits the limit (others: a tolerance on costs, a minimum wait). Three test gaps closed.

Review of M2.5.2.3.3 (piece-reviewer, high; no bugs; Enrique took Claude's leans, 2026-12-22): the view shows only the running plan's costs for now, and the guide says so; what the actions not in the plan cost joins it with M2.5.2.5 (other: the runner-up plan's total, extra search work). The step costs are stored in every build (decisions.md). An added cost too small for two decimals shows as 0.00, accepted. Two test gaps closed.

## M2.5.2.4 Lost target (2026-12-22)

What and why (the rule was settled in the planning-chat audit of M2.5.1, decisions.md; Conway's slides 22-24 re-read: an action that finds its target no longer valid makes the plan abort):
- Before each `Start` and `Tick`, the executor looks up the target the plan holds for the action. If it is gone, the action ends as aborted (or never starts), the plan is dropped and a re-score is asked for now, so the same update selects again and plans with another target.
- No failure is recorded and nothing is discouraged. `CurrentGoal` stays through that re-score, so the goal keeps its inertia; the urgency the plan held goes with the plan, so the need's own urgency decides again.
- An action can rely on its target at every `Start` and `Tick`; only `End` may find nothing. An action that uses up its target before its job is done returns `Running`: the rule then aborts it and the creature goes for another (review, Question 1).

How (Claude's proposal):
- `EcoPlanExecution::Tick` takes the target list, as `EcoAgentUpdate::Tick` does, so the rule is tested without a world. Other: `Simulation->FindTarget`, no new parameter, but a world-free test that passes a list would silently check nothing.
- Only the running action's own target is checked, as settled. A target that only a later step uses is checked when that step comes, so a creature can finish a step it no longer needs. Other: checking every step left, which Conway's parent actions do; it ends a step that may be useful anyway and starts it again in the new plan. Left to M2.6 Goal monitoring.
- The debug view gets its own line, `Last lost target  Goal.Eat, GoToFood, 3.1 s ago` (`FEcoGoalMemory::LastLostTarget`). Other: the Last failure line with TargetGone, where a lost target would overwrite the failure that explains a goal still held back.

Review of M2.5.2.4 (piece-reviewer, max; no bugs; Enrique took Claude's leans, 2026-12-22): `Running` is the ending for a target used up before the need is satisfied, as `Succeeded` and `Failed` both hold the goal back (others: an enforced "must finish"; a result of its own, revisited with M5's resources). Creatures that lose the same target re-plan in one frame and stay in step: open question in open-questions.md. Four test gaps closed.

## M2.5.2.5 Move-to-target action (2026-12-22)

What and why (settled in point 4 above and decisions.md, 2026-12-21 and 12-22; re-read by Claude: Orkin's Goto state, whose destination the action sets, and Higley's slides 36-46, movement and target selection outside the planner):
- `Move To Target` walks to the stored location of the target its plan holds, through `IEcoLocomotion`, and succeeds when the move arrives. It adds `Cost Per Distance` times the target's distance to its cost, so the planner prefers plans with nearer targets.
- It keeps the location it walks to and orders a new move when its target's stored location differs: the target was moved (`Update Location`), or it is another one, ready for M2.5.3 Switching (changed by the review of M2.5.2.5.1, Bug 1: it kept the handle, which a moved target does not change).
- A move that fails toward an existing target fails the action with the move's reason, at once: no retry.

How (Claude's proposal):
- `Start` runs `Tick`, which orders a move only when the destination changed, then reads the move's status in the same call. A creature already there succeeds at once, and a refused move fails at once.
- No arrival distance of its own: it uses the locomotion's default, which M2.5.2.6's arrival fact will read too, so the move and the fact cannot disagree. Other: an `Acceptance Radius` on the action, which the fact would then have to know.
- `Cost Per Distance` starts at 0.001: 10 m cost as much as one action of the default `Cost`, so distance counts without setting anything. Other: 0, where every new move ignores distance until a designer finds the property.
- `FEcoAction::NeedsTarget` (false unless overridden) says an action type cannot work without a target. `Build` warns once, naming the action, when such an action has no Target Kinds. The action itself then fails as `NoTarget`, a new standard reason, apart from `TargetGone`, which says a target existed.

Steps, each with tests first:
- M2.5.2.5.1 The action: `FEcoAction_MoveToTarget`, `NeedsTarget` and `Build`'s warning.
- M2.5.2.5.2 Costs of the other actions: the running plan keeps what every action cost at the re-score that made it, and the debug view lists those not in the plan.

M2.5.2.5.2 (Claude's proposal, 2026-12-22):
- What: under the running plan, the view lists the creature's other actions with what each cost when the plan was made, or that it had no target. Why: the plan's total alone does not say why another way lost.
- `FEcoRunningPlan::ActionCosts`, one per action of the creature, replaces `StepCosts`: a step's cost is read by its action, so nothing is kept twice. `LeftOutActions` beside it says which ones had no target, since their cost was not asked. Both are what the search used, not asked again by the view.
- As many actions per line as fit the screen's width, at the end of the view, as a species can have dozens; empty entries of the Actions list are not shown.
- Other: the cheapest plan of each other goal, or the runner-up plan for the same goal, which needs more searches (M3's debugger may want them).

Review of M2.5.2.5.2 (piece-reviewer, high; one display bug; Enrique took Claude's leans, 2026-12-22): Bug 1, four long names per line ran off the screen, so lines break by measured width. Question 1, an action with a cost of 0 is not a real scenario: nothing changes. Question 2, the list is drawn last. Two test gaps closed.

Review of M2.5.2.5.1 (piece-reviewer, extra-high; one bug; Enrique took Claude's leans, 2026-12-22): Bug 1, a target moved during the walk was not followed (others: a tolerance on the change; accepting it for M2). The engine's move to an actor stays for creatures (M6): off-screen targets have no actor, and it would hide a forgotten Update Location. Question 1, a failure is remembered for the goal and not the target, so a creature stuck on its way can choose the same target forever: designed in M2.5.3 (open question in open-questions.md). Question 2, the action's comment says it needs the subsystem. Question 3, a move with no Target Kinds has no distance cost and can win over a correct one, then fails as `NoTarget`: kept, as the log and the reason name the mistake. Three test gaps closed.

## M2.5.2.6 Arrival fact (settled 2026-12-23; Enrique took Claude's leans)

What and why (the rule was settled in the planning-chat audit of M2.5.1, decisions.md; the arrival test read by Claude in the 5.9 source: `AAIController::MoveTo`, `UPathFollowingComponent::HasReached` and `HasReachedInternal`):
- The move-to-target action names an `Arrival Fact`. It is true while the target chosen for the action's Target Kinds is one the creature already stands at, and false otherwise, no target chosen included. It is refreshed at each selection.
- Today a location fact is an action's effect: it stays true after the creature walks away, and after its target is gone, so the creature would use the next target from where it stands.

How:
- **The locomotion answers yes or no** (Question 1): `IEcoLocomotion::IsAt(Location)`, whether a move there with the default arrival would end without a step. The NavMesh locomotion asks as the engine's `MoveTo` does: the location is projected onto the NavMesh, then `HasReached` is asked with this locomotion's own move request. Why: arrival is no single distance. It is measured flat, with a separate height limit (1.05 times the creature's half-height) and from the projected point, while a selection's distance is in 3D from the target's stored location, its actor's pivot. Compared with one distance, a creature that has arrived at a tall target would read as not there and walk again. Other: a distance, as point 4 said.
- **The fact is named once** (Question 2): `Build` adds the `Arrival Fact` to the action's true effects, so the planner knows that the move makes it true. Exclusive fact groups then count it as any other effect. Other: the designer also lists it in Effects True, and `Build` warns when it is missing.
- **Targets are selected before goals are scored** (Question 3): when a re-score is due, `EcoAgentUpdate::Tick` selects first, so a goal that requires an arrival fact is scored with a fresh one. Selection runs as often as before, and reads nothing the scoring writes. Other: keep the order and accept that such a goal is scored with the fact of the re-score before.
- `FEcoAction::GetArrivalFact`, empty unless overridden, gives `Build` the fact, as `NeedsTarget` does, so a move written in C++ can have one too. `Build` keeps each fact with its set; the selection keeps whether the creature is at its target (`FEcoTargetSelection::bIsAtTarget`), and the facts are written right after it.
- One fact named for two different sets cannot say which target the creature stands at: `Build` warns, and the fact follows the first set. An `Arrival Fact` on an action with no Target Kinds needs no warning of its own, as `NeedsTarget` already gives one.
- Two arrival facts of one exclusive group can both be true, when the creature stands at two targets at once. The planner accepts that, and the guide's "never two at once" changes in M2.5.2.7.
- Between selections the fact can be one re-score interval old, as when something pushes the creature away; M2.8 rechecks preconditions when an action starts.
- The debug view's Targets line says when the creature is at the chosen target, and names the fact; it lists no facts today.

Steps, each with tests first:
- M2.5.2.6.1 Standing at a place: `IEcoLocomotion::IsAt`, the NavMesh locomotion and the test locomotion. World tests: what `IsAt` says matches what a move there does, flat, by height, for a raised location and with `Use Agent Radius` off.
- M2.5.2.6.2 The fact: `Arrival Fact`, `Build`, the selection and the update's order. Tests: true on arrival, false after walking away, false with no target chosen; a target lost after arriving sends the creature to the next one; a goal that requires the fact is met as soon as the creature arrives, and does not repeat the move.
- M2.5.2.6.3 The debug view's Targets line.

Review of M2.5.2.6.1 (piece-reviewer, high and extra-high, the effort trial in decisions.md; two bugs with one cause, 2026-12-23): `MoveTo`'s check is not the one that ends a walk. `UPathFollowingComponent::HasReachedDestination` measures to the end of the current path segment, so a creature arrives within reach of a corner or a nav area's border just before its target (Bug 1), or of the end of a path its controller's filter cut short (Bug 2), and ordering the move again ends the same way. Reproduced: arrived 118 cm from the target, reach 87. The NavMesh locomotion now remembers where its last move arrived and where the creature stopped (`FArrival`, 50 cm of tolerance), which also covers a move with its own acceptance radius. Others: walking the last part, which reopens the finished move code; an acceptance radius on `IsAt`, which every action with an arrival fact would have to give. A move to an actor is not remembered: an arrival fact follows a target's stored location. The memory was removed the same day (Enrique; decisions.md), so both bugs are a known limit. Three test gaps closed; one left: the agent properties are not tested, as the test world has one NavMesh.

Review of M2.5.2.6.2 (piece-reviewer, high and extra-high, the effort trial in decisions.md; no bug reachable with the built-in actions, 2026-12-23): the fix above had left the projection and the agent radius untested, as `IsAt` answered from the remembered arrival; the tests now ask before the move is ordered. Five more test gaps closed. Four design questions, all settled (decisions.md).

Review of M2.5.2.6.3 (piece-reviewer, high; no bugs, 2026-12-23): the guide said that a fact always turns true before "at it" shows; the two can differ either way until the next selection. One test gap closed. Checked on screen: at the target, on the way, and after leaving one.

**Done when:** a creature with two targets of one set plans with the nearer one, walks to it with the move-to-target action and knows when it stands there; a target removed mid-plan re-plans without holding the goal back; tooltips on `Cost Per Distance`, `Arrival Fact` and the move action; the designer, C++ and debug-view guide pages updated; the debug view shows plan costs and why a plan ended.
