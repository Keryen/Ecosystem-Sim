# M2: plan executor

Drafted by Claude on 2026-12-03; proposals until Enrique confirms them (he reads Anguelov and Ramsey offline, and the note is revisited with what stood out). Sources: Orkin, Three States and a Plan (execution and re-planning re-read by Claude, 2026-12-03); the HTN Planner README (plan cursor); Smrcek, KCD (graceful abort, notes); Ghallab, Nau and Traverso (acting with lazy lookahead, per-step regressed goals); the M0 audit (claims leaked on failure); Jacopin, AI Planning Analytics (bind at start); the StateTree instance-data pattern.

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

## To confirm (Enrique)

1. Actions as stateless USTRUCTs with Start, Tick and an End that is always called; on the component until M4.
2. One instance-data struct per running action, StateTree-style, built now.
3. The plan cursor in EcoPlanner.
4. Plan on goal change and when a plan ends; NoPlan falls through the goal ranking; one scratch in the subsystem.
5. Facts per creature, effects applied on success, the registry built per creature until M4.
6. A failed action discourages its goal and triggers a re-score; per-action discouragement waits for the context-costs task.
7. Graceful abort through End(Aborted) on goal change and removal.
8. Running actions tick every frame; re-scoring stays staggered.
9. Locomotion and the precondition recheck stay in their own tasks; test actions only here.

Revisit after Anguelov (the boundary between deciding and the movement and animation primitives) and Ramsey (how an animal's behaviour runs once chosen).
