# M2: plan executor

Drafted by Claude; decisions confirmed by Enrique on 2026-12-03 (he reads Anguelov and Ramsey offline, and the note is revisited with what stood out). Sources: Orkin, Three States and a Plan (execution and re-planning re-read by Claude, 2026-12-03); the HTN Planner README (plan cursor); Smrcek, KCD (graceful abort, notes); Ghallab, Nau and Traverso (acting with lazy lookahead, per-step regressed goals); the M0 audit (claims leaked on failure); Jacopin, AI Planning Analytics (bind at start); the StateTree instance-data pattern.

## Design note (what and why)

- **An action is a stateless struct.** `FEcoAction` (USTRUCT): planning data (facts needed true and false, facts made true and false, as tags; a base cost; the world-check flag) and `const` lifecycle methods: `Start`, `Tick` (returns Running, Succeeded or Failed) and `End(Result)`, which is always called, after success, failure or abort, so an action always releases what it claimed (the course port leaked claims when a plan failed). Actions are stored on the agent component as `TInstancedStruct<FEcoAction>` until the species asset holds them (M4).
- **Per-action runtime data.** An action that needs data while it runs (seconds spent drinking) declares an instance-data struct type, as StateTree tasks do. A creature runs one action at a time, so its state holds one `FInstancedStruct`, made at `Start` and dropped after `End`.
- **Plan cursor in EcoPlanner.** A plain type holding the plan's action indices and the current step, with advance, fail and complete, tested without a world (HTN Planner). Per-step required facts (Ghallab) can join it in the safety task.
- **When to plan.** When the chosen goal changes at a re-score, and when the plan completes or fails. NoPlan records the goal's failure (the existing discouragement) and the next-ranked goal is tried in the same evaluation. The subsystem owns one planner scratch and passes it to every plan.
- **The creature's facts.** Each creature holds an `FEcoWorldState` and a fact registry built when it is added, from every tag its actions and goals mention (copied per creature until M4). When an action succeeds, its declared effects are applied to the creature's facts: what it believes changed. Starting an action starts a primitive, not a change in the world (Orkin); perception (M5) will set facts from what the creature senses.
- **Failure.** A failed action ends with `End(Failed)`; its goal gets the discouragement and the creature re-scores at once, so it tries something else, as F.E.A.R.'s soldier re-plans after the blocked door (Orkin). Discouraging the specific action through its cost belongs to the context-costs task.
- **Abort, graceful from the start.** A running action gets `End(Aborted)` when the goal changes at a re-score or the creature is removed (actor EndPlay), the same path M8's demotion will use (Smrcek).
- **Ticking.** The subsystem ticks the running action of every creature that has one, every frame; goal re-scoring stays on its staggered timer. Targets and animations are bound when an action starts, never for later steps (Jacopin).
- **Not in this task.** Movement goes through `IEcoLocomotion` (locomotion task); rechecking preconditions when an action starts and validating a new plan on a copy of the facts are the safety task. The executor is tested with simple test actions (wait N seconds, then succeed or fail).
- **Done when:** tests for the cursor, the lifecycle (End always called, once), NoPlan fallback, failure and abort; designer tooltips on action properties; the programmer guide's C++ actions page; the debug view shows the plan and the running action by name, which also closes the minimal debug view task.

## From the references (read by Claude on 2026-12-03, before Enrique's offline reading)

- **Three layers (Côté, 11.4.3).** A deliberating layer decides which task to manage (goal selection and the planner), a sequencing layer runs and switches tasks (the executor and the plan cursor), and a controlling layer holds the actions, each reactive within its own execution. A new decision is needed when the current action or plan completes, or when the context invalidates it (11.3.1): our triggers. Reactions come later as a separate module with a selector that can interrupt the deliberate action, not as goals inside the planner; the graceful abort is what makes that possible.
- **Orders and handles (Anguelov, 12.6-12.7).** Actions never drive animation. They issue orders to an actuation layer (move to X at a speed, play an animation) and poll a handle each Tick: running, completed, or failed and why. The actuation layer's behaviours have start, execute and stop stages, and stop always cleans up (frees the path, returns to a neutral pose). A new order of the same type updates the running one (move to B replaces move to A) instead of restarting it, which hides oscillation; detect order spam in the debugger. Gameplay values (m/s, degrees) are turned into animation parameters inside the animation Blueprint. For EcoSim this is the shape of `IEcoLocomotion` and an animation primitive, built in the locomotion task; the executor only needs actions to be able to hold a handle in their instance data.
- **Closed-loop actions (Ramsey).** Behaviour is continuous correction toward a reference, not a fixed sequence replayed: the animal keeps sensing and adjusts when the world changes under it (World of Zoo's players moving the enclosure; Romeo finding a way round the wall). A running action re-checks its target every Tick and corrects, failing only when it cannot. His gosling hands control to whichever controller is most urgent, with a low-priority explore controller always active: the same shape as our goal selection and fallback goal.
- **Results that explain themselves (Brewer, GDC 2013 trick session; a lead from the planning chat's slide scrape).** An action's result carries a reason, and in development builds where it was raised, so the debugger can say why an action failed.
- **Evaluation decoupled from execution (Subnautica 2, transcript).** A utility service keeps re-scoring while an action runs and interrupts it when a more useful one appears; the flicker that caused was fixed with a commitment time and a cooldown. Our staggered re-score, goal-change abort and inertia multiplier are the same shape. Execution there runs through the Gameplay Ability System for multiplayer, which EcoSim does not need in version 1.

## Settled (2026-12-03, Enrique)

1. Actions as stateless USTRUCTs with Start, Tick and an End that is always called; on the component until M4.
2. One instance-data struct per running action, StateTree-style, built now.
3. The plan cursor in EcoPlanner.
4. Plan on goal change and when a plan ends; NoPlan falls through the goal ranking; one scratch in the subsystem.
5. Facts per creature, effects applied on success, the registry built per creature until M4.
6. A failed action discourages its goal and triggers a re-score; per-action discouragement waits for the context-costs task.
7. Graceful abort through End(Aborted) on goal change and removal.
8. Running actions tick every frame; re-scoring stays staggered.
9. Locomotion and the precondition recheck stay in their own tasks; test actions only here.
10. An action's Tick returns a result with a reason (an FName such as "TargetGone"), shown in the debugger (Brewer).
11. Actions issue orders to adapters and poll a handle each Tick; they never drive animation or movement directly (Anguelov). The adapters themselves come with the locomotion task.

Revisit with what stood out to Enrique in Anguelov, Ramsey, Côté and the Subnautica 2 talk (the section above is Claude's reading).

## Settled after the planning-chat review (2026-12-03, Enrique)

12. A plan that ends asks for a re-score now (`EcoGoals::RequestEvaluation` sets the next re-score time to now), and each tick steps running actions before re-scoring goals, so the re-score happens in the same frame through the one scoring path.
13. Creatures added or removed during the subsystem's tick take effect when the loop ends, so the slot array never changes under it. A creature removed mid-loop stays alive, and may still be updated, for the rest of that frame; a creature added mid-loop gets its handle at once (the slot past the end it will occupy) but is created, and findable, only after the loop; removing one added in the same loop cancels it. Chosen by Enrique over a chunked array with stable slots: one extra frame of life is simpler than managing a chunked layout, which also allocates 16 KB chunks far beyond what the slots need.
