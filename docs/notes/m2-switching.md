# M2.5.3 Switching (context costs, piece c)

Settled by Enrique on 2026-12-23 (his own design on point 2, Claude's leans on the rest). Builds on docs/notes/m2-context-costs.md (points 3, 6 and 9b) and the 2026-12-21 changes in decisions.md. Sources re-read by Claude on 2026-12-23: Conway's Tomb Raider deck (pages 15-16: a score multiplier per goal on targets that are not the preferred one; 21: a parent must not change requirements so that completion is no longer possible; 22-24: cancel the plan or switch targets when a better one appears) and Graham, An Introduction to Utility Theory (Game AI Pro, ch. 9: decision factors multiplied into one score).

## Design note (what and why)

- While a plan runs, a creature changes to a clearly better target of the same kinds, without a new plan: a nearer plant that appears on the way is eaten instead of the one it set off for.
- What makes a target good is each action's to say, as what it costs is: a walk ranks by distance, an action that uses the target ranks by what it gives. EcoSim compares the answers and knows nothing about distance or food.
- A target whose action just failed is tried last for a while, so a creature blocked on its way tries another.

## Settled

1. **Which actions accept a new target.** A function on `FEcoAction`, false by default and true for Move To Target. A set of kinds switches only if the first action of the plan that uses it accepts, so a creature never uses a target it is not standing at. Other: treating every action with an arrival fact as accepting, a second meaning hidden in the fact.
2. **What makes a target better** (Enrique): a function each action can override gives the target's priority, instead of a distance rule that does not suit every action. Other: comparing distances; comparing the actions' whole costs, where the base Cost hides most differences.
   Settled with it: one target serves every action of a set, so their priorities are multiplied; 1 is neutral and the default. Move To Target reads a curve of its own, an eat would give what the food is worth, and the product is worth per distance (context-costs point 3). The same product chooses the target at each selection, not only when switching; targets of equal priority go to the nearest. Others: the first action in the list decides, so another's answer is silently ignored; one target per action, so a walk and an eat could pick different plants. Known limit: two walks that name the same kinds count distance twice, which matters only next to an action that ranks by something else, and for the inertia of point 3.
   The walk's curve (Enrique): `Priority By Distance`, an `FEcoPriorityCurve`: a curve type, an input range (distance in centimetres) and an output range (priority, 0 or more). The curve applies inside the input range; outside it the priority stays at that end's output. The curve types are the engine's (`EAlphaBlendOption`), applied by `FAlphaBlend::AlphaToBlendOption`, and the ranges its `FFloatInterval`, whose Min can be above its Max for the output. Default: Exponential Out, 100 to 2000 cm (the default Sense Range), 1 to 0.05, so half as far beats the default inertia from 1000 cm. Any action in C++ can give one to designers. Others: a curve of keys (`FRuntimeFloatCurve`, built first), which asks the designer to place each key; `EEasingFunc`, whose Ease types need a second parameter.
3. **Target Inertia**, per goal, default 1.5, at least 1: a new target must have more than this many times the current one's priority. Other: the name Target Switch Penalty. Each change during one walk makes the next harder: twice the inertia after one, three times after two (2026-12-23, Enrique; Bug 1 below). A current target out of reach has no inertia.
4. **A set whose first action has not started** follows each selection with no inertia, as the creature has not set off for it; that also replaces a target that disappears before its turn. Other: the same inertia.
5. **Failed targets.** The creature remembers the targets whose action failed, for the goal's Discouragement Seconds, and tries them last; with nothing else in reach they are still chosen. Others: only the last one, where two blocked plants alternate and a third is never reached; later.

## Pieces

- M2.5.3.1 Switching: M2.5.3.1.1 Target priority (the function, and selection by it); M2.5.3.1.2 the switch (points 1, 3 and 4); M2.5.3.1.3 Agent location (below).
- M2.5.3.2 Failed targets (point 5).
- M2.5.3.3 Debug view: the last switch, with both priorities; how a chosen target was ranked, and whether it failed recently.
- M2.5.3.4 Guides.

M2.5.3.1.2 as built: `SwitchTargets` in EcoAgentUpdate.cpp runs at each re-score, right after the plan is updated, with the targets just selected. For each set of the plan it finds the first action that uses it: a finished one, or one whose `AcceptsNewTarget` is false, keeps the target; one not started takes the selected target; a running one takes it only when its priority is more than `Target Inertia` times the current target's, both measured from where the creature stands now. The plan, its costs and its running action stay; Move To Target orders a new move when its target changes. A selected target the plan does not take can still set the arrival fact, as before.

Review of the curve and M2.5.3.1.2 (piece-reviewer, high, 2026-12-23): two bugs, five test gaps, two questions. Fixed: `GetTargetPriority`'s contract now says that the target the plan holds is asked about at any distance; the held distance comes from `FEcoTargetList::Measure`, as decided on 2026-12-21; the gaps are closed. Settled by Enrique the same day:
- Bug 1, an agent could turn back and forth between two targets and never arrive, when walking to one makes the other better (around a wall, as distance is a straight line, or with a priority that rises with distance): the inertia grows with each change of the walk. Why: more organic than a rule on earlier targets. Other: never going back to a target the plan left; only a warning in the tooltip. Known limit: a priority of 0 has no inertia, so an output range that reaches 0 can take many changes to settle (17 in a replay of the wall). More constraints, such as line of sight, can come later (M6, context-costs point 9).
- Question 1, whether a target the agent can no longer reach keeps its inertia: no. Its reach is tested only when another is selected that does not beat the inertia.

Review of M2.5.3.1.1 (piece-reviewer, high, 2026-12-23): one bug, fixed: an action with a Cost of 0 or less, which no plan can use, still ranked its set's targets. Three test gaps closed: the neutral default, a priority of 0 (comes last, still chosen), what the retried selection passes. Its questions, settled by Enrique the same day:
- Question 1, whose priorities rank a set: every action's of the set, also those of other goals, as built.
- Question 2, a better but farther target makes its own walk cost more, so a set can lose to another set: accepted and explained in the guide (M2.5.3.4); looked at again in M2.5.4.
- Question 3, the walk's priority kept growing down to 1 cm: now the designer's curve (point 2).
- Question 4 (Enrique, 2026-12-23), whether the agent's location should come from the locomotion, as since 2026-12-14: no, from the agent's own state (M2.5.3.1.3).

## M2.5.3.1.3 Agent location

- What: `FEcoAgentState` holds the agent's `Location` and a weak `Actor`, the one that shows it. `UpdateLocation` copies where the actor stands when there is one: a pawn's nav agent location (`APawn::GetNavAgentLocation`, a Character's feet), another actor's own location. With no actor the stored location stays.
- Why: an agent off-screen has no pawn but is still somewhere, and measuring a target has nothing to do with how the agent moves (Enrique). It is also what the architecture says: ecological state lives in plain structs, and actors are views onto it.
- When: once when the agent is added, then once per update after the running action's tick, before targets are selected, so a selection measures from where the agent is now.
- The locomotion keeps what depends on how the agent moves: moving, whether it can reach a place, whether it already stands there, a random reachable point.
- `Select` and `Measure` take the location. An agent with no locomotion gets its own outcome, `NoLocomotion`, instead of `NoLocation`; not `CannotTell`, which is retried at every update.
- Others: `GetActorLocation` for every actor (a Character's capsule centre, not its feet); reading the pawn at each use, which gives nothing off-screen; leaving it on the locomotion, where a second kind of locomotion must write it again.

Review (piece-reviewer, high, 2026-12-23): no bugs. Fixed: two test gaps (a pawn that is no Character; a retried selection measured from the actor's new place), the comment on `FailureReason`, the guide on an agent added from an action. A NavMesh locomotion on an actor that is no pawn now reads `CannotTell` with `NoController`, retried at every update, where it read `NoLocation`. Open for Enrique:
- Question 1: `AddAgent` with a locomotion but no actor compiles and says nothing, yet the agent's location is missing or never moves. Claude's lean: Option 1, a warning when the locomotion is an actor component and no actor is given. Option 2: take the actor from that component's owner. Option 3: make the actor a required argument.
- Question 2: an agent with no actor added from an action can get its location only once its add is applied. Claude's lean: Option 1, leave it until off-screen agents are built. Option 2: a starting location in `AddAgent` now.

## M2.5.3.2 Failed targets

- What: `FEcoAgentState::FailedTargets` keeps each target whose action failed, with the time. `EcoPlanExecution::Tick` records it when an action fails, whatever the reason; `SelectTargets` forgets it after `Discouragement Seconds`.
- `Select` ranks the targets of that list after all others, by priority among themselves, and says when the chosen one is of the list (`bFailedRecently`), for the switch and the debug view.
- One list per agent, not per set of kinds: a blocked way is blocked for every action.
- The switch follows the same order: a target tried last never draws the agent away from another it can still reach, and an agent retrying one leaves it for any other, whatever the inertia.
- Known limits: a failure that is not the target's doing (another system took the move) counts too; when every target in reach has failed, the one with the highest priority is retried until another is forgotten.
- Others: a priority of 0 for failed targets, which an action can also give and which would hide the reason; trying the oldest failure first; forgetting a target once an action on it succeeds, which a walk that arrives before each failed meal would do every time.

Review (piece-reviewer, high, 2026-12-23): one bug, three test gaps, one question, two texts. Fixed: the gaps (two failed targets during a walk, an abort, a new target in a reused slot) and the texts. Open for Enrique:
- Bug 1 (reproduced by a test): with another plan running, such as a fallback Wander, the failed goal may not interrupt it for `Discouragement Seconds`, and the target is forgotten at that same moment, so the retry goes to the same blocked target. It works only when the agent is free at the retry. Claude's lean: Option 1, a setting of its own, `Failed Target Seconds`, default 60, longer than the hold-back. Option 2: twice `Discouragement Seconds`, no new setting but a hidden rule. Option 3: let a held-back goal interrupt when its target did not fail, which also ends the wait but reopens point 30 of m2-executor.md.
- Question 1: a set whose first action has not started follows the selection freely (point 4), so it can leave a target it can still reach for one that failed recently, when the first is out of Sense Range. Claude's lean: Option 1, refuse that change. Option 2: keep it.
