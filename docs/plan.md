# Plan

This file is the source of truth for progress: finished tasks are ticked with their completion date. Each task has a fixed ID, its milestone and number (M2.5); pieces and steps of a task add numbers (M2.5.1, M2.5.1.7). IDs are never renumbered: a new task takes the next free number, a task moved to another milestone gets a new ID there and its old line says where it went. Milestones get IDs on their tasks when they start.

## Core framework

A planner you understand line by line, one creature that lives, and the tools to see inside it.

### M0 Groundwork

Know exactly what your current Unreal port does, and give the project a clean home.

- [x] Audit your current UE port of the GOAP course: list each class, what it does, and mark keep, refactor or replace (2026-10-30)
- [x] Create the plugin skeleton: EcoPlanner and EcoSim runtime modules, EcoSimEditor module, a host project, git with LFS (2026-10-30)
- [x] Write a one-page brief: goals, non-goals, and a glossary (fact, need, goal, action, plan, species) (2026-11-04)
- [x] Adapt your coding standards (Epic standard plus your rules) for the plugin, dropping what is studio-specific (Perforce, Swarm), and add the first decision log entries (2026-10-30)
- [x] Watch course lectures 20 (multiple agents) and 32 (monitoring agent states); the rest is covered by the audit of the final solution (2026-11-05)

**Done when:** The plugin compiles in an empty UE 5.8.4 project, and the audit says what survives from the course port.

**Learning goals:**
- Plugin and module anatomy: .uplugin, Build.cs, loading phases, why editor code lives in its own module
- Where the course design (string-keyed world states, brute-force plan graph) stops scaling

**Reading:**
- Game AI Pro 360: Guide to Architecture, ch. 1 (orig. Game AI Pro, ch. 4): Behavior Selection Algorithms: An Overview — Dawe, Gargolinski, Dicken, Humphreys, Mark
- Game AI Pro 360: Guide to Architecture, ch. 2 (orig. Game AI Pro, ch. 5): Structural Architecture: Common Tricks of the Trade — Kevin Dill
- The GOAP course you ported (your baseline) https://www.udemy.com/course/ai_with_goap/learn/lecture/17555400#overview

### M1 Planner core

Rewrite the planner as a small, fast, tested C++ core that depends only on Core, CoreUObject and GameplayTags (no Engine).

- [x] World state: a fact registry that maps GameplayTags to compact indices; booleans as a bitset; keep the total near 10–20 facts (2026-11-24)
- [x] Action contract as plain structs: preconditions, effects, cost (2026-11-26). The procedural check and the fact model for exclusive states moved to M2 (action contract, part 2)
- [x] Regressive A* (from the goal’s desired state back to the current one, as at Monolith) with a node and depth budget; heuristic = count of unsatisfied facts times the cheapest cost per effect among the request's actions. In development builds only, an optional trace records expanded nodes, paths skipped for a cheaper one and depth cuts as plain data with ids (regressive search never rejects an action for an unmet precondition), so tests can assert on explanations and M3 renders the same data (HTN Planner, Merrill) (2026-11-27)
- [x] Deterministic tie-breaking: equal-cost ties go to the plan with fewer actions, then to the node created first. No plan cache: about 1 µs per plan, revisit in M8 (Jacopin: measure first). Deterministic includes never depending on TSet or TMap iteration order, so a decision can be re-run later from its stored inputs (Merrill, GDC 2014). Includes a test that plans the same request twice and expects identical results, with costs summed in a fixed order (Kogelnig, AI and Games 2025). Plan results use an inline array sized for short plans (Jacopin); search nodes live in the reusable scratch instead (2026-11-27)
- [x] Automation tests from a small rabbit world: drink when water is known, explore then drink when it isn’t, cheaper plan wins, unreachable goal, budget exhausted (2026-11-26)
- [x] Micro-benchmark plans per second with 20, 50 and 100 actions; record the numbers in your notes. Measure as Jacopin advises (microseconds, repeated runs, 4 significant digits, timing code kept out of EcoPlanner's sources, as performance-flagged automation tests: `EcoSim.Benchmark.*`, run with `RunTests.bat EcoSim.Benchmark`) and add a scaling case and a competition case. Search buffers are owned by the caller and reused across calls, with peak usage reported (HTN Planner). Numbers in status.md (2026-11-27)
- [x] Regression tests for the four bugs found in the M0 audit (dangling nodes, lost parent state, ignored beliefs, zero-count states), plus an oracle test against an exhaustive search on 200 random domains (2026-11-27)

**Done when:** Tests are green, benchmark numbers are written down, and the string-keyed planner is gone.

**Learning goals:**
- State-space search and A*: admissible heuristics, what the budget trades away
- Forward vs regressive planning, and why F.E.A.R. searched backwards from the goal
- Why bitsets make precondition checks and state hashing cheap

**Reading:**
- Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf (orig. Game AI Pro 2, ch. 22): Introduction to Search for Games — Nathan R. Sturtevant [core]
- Game AI Pro 360: Guide to Architecture, ch. 20 (orig. Game AI Pro 2, ch. 13): Optimizing Practical Planning for Game AI — Éric Jacopin [core]
- Game AI Pro 360: Guide to Architecture, ch. 9 (orig. Game AI Pro, ch. 12): Exploring HTN Planners through Example — Troy Humphreys
- Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf (orig. Game AI Pro Online Edition 2021, ch. 1): Automated AI Testing: Simple tests will save you time — Malte Skarupke [core]
- Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter04_Knowledge_is_Power_an_Overview_of_AI_Knowledge_Representation_in_Games.pdf (orig. Game AI Pro Online Edition 2021, ch. 4): Knowledge is Power: an Overview of AI Knowledge Representation in Games — Daniel Brewer
- Jeff Orkin, Three States and a Plan: The A.I. of F.E.A.R. (GDC 2006) [core]
- Red Blob Games, Introduction to A* https://www.redblobgames.com/pathfinding/a-star/introduction.html
- Peter Higley, Chris Conway and Éric Jacopin, GOAP: Ten Years of AI Programming (GDC 2015): notes checked against the transcript in docs/references.md
- Matěj Marko, Game AI Summit: Combining GOAP and MBTs to create NPCs' behaviors for KCD2 (GDC) https://gdcvault.com/play/1035576/Game-AI-Summit-Combining-GOAP: GOAP in a shipped open world; watched by Enrique on 2026-11-30, notes in docs/references.md
- Éric Jacopin, AI Planning Analytics: From F.E.A.R. (2005) to Assassin's Creed Shadows (2025) (AI and Games Conference 2025, video https://www.youtube.com/watch?v=33yHDnPAMGw): compare with his GDC 2015 analytics; also input for M7. Watched by Enrique on 2026-12-03

### M2 One creature lives

Needs, goal choice and plan execution, so a single rabbit keeps itself alive.

- [x] **M2.1** One agent component holding needs (no separate component per feature); the component holds a handle to need state owned by the world subsystem. A need is a deficit from 0 (satisfied) to 1 (desperate) that changes at a linear rate and is evaluated when read, and one urgency curve per need turns its value into an urgency from 0 to 1 (docs/notes/m2-needs.md). Piecewise-linear curves are covered by Unreal curves with linear keys; anchoring curves on a neutral 0.5 (Graham, GDC 2024) is tuning advice for the guide once goals combine several considerations (2026-12-03)
- [x] **M2.2** Goal selection: utility score from need urgency × goal weight, with hysteresis so goals don’t flicker. Below an urgency threshold a need may trigger a short reaction without a plan, as in Tomb Raider (first thrown rock: a reaction; second: an investigation). Goal weights are tiered, survival far above mating (Evans, The Sims 3). If goals gain considerations beyond urgency × weight, combine them with the geometric mean and keep discouragements as a separate multiplied list (Graham, GDC 2024). As built: highest score after inertia, staggered re-scoring, fading discouragement; trying goals with the planner on NoPlan comes with the executor; reactions wait for threats (2026-12-03)
- [x] **M2.3** Action contract, part 2 (moved from M1 on 2026-11-26): an optional procedural check, called only for actions the search considers (Orkin), which sees the node's desired facts, as Shadow of Mordor's IsValid did ("can I reach that water?"), not a simulated future world; and negative effects (Drink makes Thirsty false) or enum facts for mutually exclusive states (Shadow of Mordor folded about 40 exclusive booleans into one), decided together. Revisit the search's rule that facts already true now drop out, which holds only while no action makes a fact false. As built: false preconditions and effects, exclusive groups in the registry, and the check as IEcoWorldCheck (2026-12-02)
- [x] **M2.4** Plan executor: action lifecycle (start, tick, end, abort) and failure handling. Abort is graceful from the start, because M8 demotion will use the same path (Smrcek, KCD). Plan stepping is a small cursor type in EcoPlanner (current action, complete, fail), so it is unit-tested without a world (HTN Planner). Claims and reservations are released whenever an action ends or aborts, whatever the result; the GOAP course port leaked them when a plan failed after a claim. An action that keeps failing is not re-chosen forever: a repeat discouragement or short failure memory (Evans 2011, Graham). Abort also when a clearly better target appears, not only when the target becomes invalid (Conway). The world subsystem owns one planner scratch (FEcoPlanScratch) and passes it to every plan, so planning stops allocating; Plan(Request) on its own reserves the whole node budget on every call. As built (notes/m2-executor.md): End always runs once while the world runs, aborts are not failures, a failed goal waits one re-score and is held back from interrupting; there are no claims yet, and aborting for a better target waits for targets in the context-costs task (2026-12-09)
- [x] **M2.5** Context costs and targets (docs/notes/m2-context-costs.md): the planner chooses the kind of target (a plant, water), a selector outside the search chooses which one among the targets the creature knows of, and the plan holds one target per kind, as Shadow of Mordor's "Target X" (Higley, GDC 2015). The selector filters first, dropping targets in another NavMesh island (Nightingale, GDC 2023), then scores each by its straight-line distance, as Dill's modular targets (GDC 2014); a target's value now (this plant's nutrition, from the same data that later updates the need: Evans 2011) joins the score with M5's resources. Distance costs are a cheap estimate computed before the search and passed to it per action; a real path query per candidate can flood-fill the NavMesh (Kogelnig, AI and Games 2026). While the plan runs, the creature switches to a clearly better target of the same kind when goals are re-scored, with a penalty multiplier tunable per goal (hysteresis for targets as well as goals; Conway, GDC 2015). Open-ended actions (keep grazing) report a remaining cost, and a clearly cheaper plan for another kind aborts and replans. One plan candidate per target as roots of one search (Conway) stays open until two targets of one kind need different plans (2026-12-25)
- [x] **M2.6** Goal monitoring (docs/notes/m2-plan-checks.md, one note with M2.7 and M2.8): the goal can end a plan early or cancel it when its target is gone (prey fled or died) (2026-12-24)
- [x] **M2.7** Replanning triggers (docs/notes/m2-plan-checks.md): goal change, action failure, world-change events; throttle replans (a failed goal already waits one re-score interval, m2-executor point 28; revisit FailedGoalWaitsOneIntervalBeforeRetry if the throttle changes it) (2026-12-24)
- [x] **M2.8** F.E.A.R.-style safety (docs/notes/m2-plan-checks.md): validate a new plan on a copy of the state, and recheck each action’s preconditions when it starts (2026-12-24)
- [x] **M2.9** Locomotion interface (IEcoLocomotion) plus one adapter for AIController and NavMesh. Smoothing and dead-end recovery live inside the adapter; actions only see success or failure (Karlsson, GDC 2016). A move request carries a destination plus context (what to avoid, what attracts); corridor, path and following stay inside the adapter and actions never see path points (Kogelnig, AI and Games 2026). The adapter returns a stuck or failed status; it detects being stuck from progress over n frames, shrinks the radius as a fallback, repaths only when the creature leaves its corridor, and uses time-sliced asynchronous queries with a cost limit through FindPathAsync, CostLimit and HeuristicScale (Sunshine-Hill, GDC 2026). As built (notes/m2-locomotion.md, m2-locomotion-adapter.md, m2-wander.md): move orders polled by id, with a gait tag instead of a speed; the NavMesh adapter over AAIController::MoveTo, the engine's block detection as Stuck, partial ends read as NoPath, setup reasons warned once; a random reachable-point query; Wander; the debug view's Move line. Not built here (m2-locomotion.md point 4), moved on 2026-12-14 by need (Enrique took the planning lean): context in the request to M6's foxes task, the radius fallback to M4's traits task, corridor-only repaths and time-sliced async queries with cost limits to M8's Locomotion at scale (2026-12-14)
- [x] **M2.10** Minimal live debug view: a Gameplay Debugger category showing each creature's needs, current goal, plan and running action, in tag and action names (never raw ids). Generated, not hand-written; M3 grows it into the full debugger (2026-12-09)
- [x] **M2.11** Graybox test: one rabbit cycles between exploring, drinking, eating and resting, and its drinks and meals finish (needs can stay low while every drink is cut short). Written as scenario tests in the project's own test world, with a prefix of their own (`EcoSim.Scenarios`) that RunTests.bat's default leaves out; design note notes/m2-graybox.md (2026-12-25)
- [x] **M2.12** User guide skeleton in docs/guide/: designer guide (species, needs, goals, actions), programmer guide (C++ and Blueprint actions) and debugging guide, each with the pages for what M2 built. From here on, every feature a designer or programmer touches updates its page when it lands (2026-12-25)
- [x] **M2.13** Action effects (docs/notes/m2-action-effects.md): actions trigger Gameplay Effects or abilities on their creature, so the animation and other layers read tags without knowing EcoSim; replaces the gait (2026-12-22)
- [x] **M2.14** Switch to UE 5.9: the host project, scripts and docs target 5.9, and the plugin builds and passes its tests there; 5.8 is no longer supported (2026-12-22)
- [x] **M2.15** Targets chosen goal by goal (docs/notes/m2-target-selection.md; raised by Enrique): goals are scored first, then a creature looks for targets only for the goal it is about to plan, from the best down, instead of for every action it has. Built beside M2.11 (2026-12-24)
- [x] **M2.16** At the target, without a tag (docs/notes/m2-at-target.md; raised by Enrique): the planner works out from Target Kinds that an action is done at its target, so designers no longer name an Arrival Fact (2026-12-25)
- [x] **M2.17** Near ties between goals (docs/notes/m2-near-ties.md; raised by Enrique): when goals score almost the same, a creature about to follow a new plan takes the one with the cheapest plan; the margin is a setting (2026-12-26)
- [x] **M2.18** Failed actions (docs/notes/m2-failed-actions.md; after M2.17): an action that fails without blaming a target is remembered for a while, and the goal's other ways are tried first, at once (2026-12-26)

Study and quiz still due for the M2 tasks finished before 2026-12-22 (close-task skill), one after each big task that closes from now on, in this order: M2.4 with M2.3, M2.5.1, M2.9, M2.2 with M2.1, M2.10. Remove each when done. M2.5.2 (with M2.13 and M2.14) is also due, and comes first: Enrique postponed its study and quiz on 2026-12-23, and those of M2.5.3 the same day (its guide test is done), so work goes on with M2.5.4 meanwhile. Those of M2.5.4 with M2.5.5 were postponed on 2026-12-24 (their guide test is done), and those of M2.8 with M2.6 and M2.7 the same day (guide test done), and of M2.15 and M2.16 too (guide test, audit and quiz done; only their study is left). The study of M2.17 was postponed on 2026-12-26 (guide test and quiz done), and that of M2.18 the same day (guide test and quiz done): Enrique reviews its code in their own review of all the code. One audit covers M2.17 and M2.18.

**Done when:** One creature runs for 30 simulated minutes, on open ground with water and food in range, without getting stuck or starving.

**Learning goals:**
- Utility scoring for choosing goals vs planning for reaching them
- Separating decision from execution, and why movement must sit behind an interface

**Reading:**
- Game AI Pro 360: Guide to Architecture, ch. 6 (orig. Game AI Pro, ch. 9): An Introduction to Utility Theory — David “Rez” Graham [core]
- Game AI Pro 360: Guide to Architecture, ch. 26 (orig. Game AI Pro 3, ch. 13): Choosing Effective Utility-Based Considerations — Mike Lewis [core]
- Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter03_Dual-Utility_Reasoning.pdf (orig. Game AI Pro 2, ch. 3): Dual-Utility Reasoning — Kevin Dill
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter44_A_Control-Based_Architecture_for_Animal_Behavior.pdf (orig. Game AI Pro, ch. 44): A Control-Based Architecture for Animal Behavior — Michael Ramsey [core]
- Game AI Pro 360: Guide to Architecture, ch. 19 (orig. Game AI Pro 2, ch. 12): Separation of Concerns Architecture for AI and Animation — Bobby Anguelov [core]
- Game AI Pro 360: Guide to Architecture, ch. 8 (orig. Game AI Pro, ch. 11): Reactivity and Deliberation in Decision-Making Systems — Carle Côté
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 21 (orig. Game AI Pro 3, ch. 18): A Unified Theory of Locomotion — Graham Pentheny
- Dave Mark’s GDC AI Summit talks on utility AI
- David “Rez” Graham, Practical Utility AI (GDC 2024, Vault 1034572) [core]: normalised curves, geometric mean, action before target, time-sliced re-evaluation
- The Simplest AI Trick in the Book, Graham's segment (GDC 2024, Vault 1034564) [core]: discouragements
- Tobias Karlsson, On All Fours: Creating Realistic Quadruped Locomotion (GDC 2016), slides 6–13 and 53–57: skim before the NavMesh adapter; watched by Enrique on 2026-12-14 (the whole talk, video https://www.youtube.com/watch?v=9Su5es3mL7c), notes in docs/references.md
- Robert Masella, Automated Testing of Gameplay Features in Sea of Thieves (GDC 2019, free video) https://gdcvault.com/play/1026366/Automated-Testing-of-Gameplay-Features: read before the CQTest world tests
- Sebastian Hanlon and Cody Watts, Behavior Decision System: Dragon Age Inquisition's Utility Scoring Architecture (Game AI Pro 3, ch. 31, free PDF)
- Slides: https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path (AI and Games Conference 2026): Stepping off the shortest path, slides 12–29 and 65–66 — Richard Kogelnig. Corridor, path and path following as three layers; read before the IEcoLocomotion design note. Takeaways in docs/references.md

### M3 See inside the brain

Debug tools that answer “why did it do that?” without a breakpoint.

- [ ] Gameplay Debugger category: need bars, active goal, current plan and step. Optional: a Natvis entry for FEcoWorldState so the Visual Studio debugger shows its facts (HTN Planner)
- [ ] Plan explanation: record why goals and actions were rejected (unmet precondition, cost, budget). The debugger shows the regressive chain (goal facts back to the current state), since regressive search is harder to follow than forward search (Jacopin), and lists the actions valid in the current state (Sturtevant). Goal and target choices show the top 3 candidates with their scores and the margin between first and second, so a near-tie that may flicker is visible (Hashimoto, CAPCOM RE:2026). The debugging guide page explains how to read it
- [ ] Visual Logger: plan events and positions, so you can scrub a run
- [ ] Evaluate a Rewind Debugger track (a trace channel for EcoSim data plus a custom track) against the Visual Logger for the decision history and time-travel view, once creatures move and animate; decide in this task's design note. Both are Unreal's own tools
- [ ] Decision history with timestamps: what it did 30 seconds ago and why, as in Tomb Raider’s debugger. Each past decision keeps its rejected alternatives and the reasons, not only the chosen plan, stored as indices into the species asset in a ring buffer per agent, together with the search inputs so a decision can be re-run and shown in full (Merrill, GDC 2014). Also when each action started, why each finished, the state of actions not yet started, the final state of the previous plan (Conway), and predicted against actual need relief (Evans 2011)
- [ ] Console commands: pause a creature, force a goal, set a need, change time scale. Setting a need doubles as Evans's counterfactual view: change it and watch the choice change

**Done when:** For any agent you can explain its current behaviour from the debugger alone.

**Learning goals:**
- Gameplay Debugger and Visual Logger internals
- Explainability as a product feature, not just a dev convenience

**Reading:**
- Richard Evans, Modeling Individual Personalities in The Sims 3 (GDC 2010) [core]: tiered motive weights, traits as motives, counterfactual debug sliders (moved from M2 on 2026-12-03)
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter03_Logging_Visualization_in_FINAL_FANTASY_XV.pdf (orig. Game AI Pro 3, ch. 3): Logging Visualization in FINAL FANTASY XV — Johnson, Gravot, Minamino, Guðmundsson, Skubch, Miyake
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter06_Debugging_AI_with_Instant_In-Game_Scrubbing.pdf (orig. Game AI Pro 3, ch. 6): Debugging AI with Instant In-Game Scrubbing — David Young
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter07_How_to_Build_Robust_AI_for_Your_Game.pdf (orig. Game AI Pro 3, ch. 7): But, It Worked on My Machine! How to Build Robust AI for Your Game — Sergio Ocio Barriales
- Unreal docs: Gameplay Debugger and Visual Logger [core]
- Mika Vehkala and Bill Merrill, Out of Sight, Out of Mind: Improving Visualization of AI Info (GDC 2014), Vault https://gdcvault.com/play/1020590/Out-of-Sight-Out-of [core]: Merrill's part, pages 26–32

### M4 Species as data

A new species is a data asset; new behaviour is a small C++ subclass.

- [ ] Species definition (PrimaryDataAsset): needs, goals, actions, ecology, life cycle. Moves the needs, goals and selection settings off the agent component, and replaces the per-creature copies in `FEcoAgentDefinitions` with one shared pointer to the asset (decision 2026-12-03); the NeedNotRelieved warning then logs once per action and need, and "failed without a reason" once per action (m2-executor points 22 and 43). The warnings logged when a creature is added (a fact past the limit, starting facts in one exclusive group, an empty action entry, an action costing 0 or less, a goal driven by a missing need) then come once per species, when its registry is built, and name the species asset (point 43). Once creatures point at the shared asset, the subsystem stops reporting each creature's copy of the definitions to the garbage collector; only running action data stays per creature. Before closing it, search the code for `TODO(`: every setting still on the agent component has one, and none that mentions the species asset may be left
- [ ] Needs and goals as data: curves, thresholds, weights
- [ ] Actions as instanced structs (TInstancedStruct) with per-agent instance data, StateTree-style: designers tune, programmers derive. The cost UPROPERTY is clamped to at least 0.01 in the editor (ClampMin metadata, the same floor the context-costs task applies to computed costs), since the planner treats a cost of 0 or less as unusable; any positive cost keeps the search finding the cheapest plan
- [ ] Ecological relations as data: diet and threat tags
- [ ] Traits as data: per-agent values (speed, sense range, gestation time, mating urge) with species defaults and allowed ranges, read by actions and needs instead of hardcoded numbers, so genes can vary them later. A body-size trait gives the nav radius (half the shoulder width, Karlsson). Behavioural traits may shift a need's curve or scale a goal weight (Evans). A continuous body-size gene maps onto a few nav-agent size buckets (Sunshine-Hill). Consider a few qualitative behavioural genes whose effect shows in one creature's behaviour, not only in statistics (Evans 2011). With the creature-size decision comes the NavMesh locomotion's radius fallback: a creature stuck for n frames retries with a smaller radius, step by step (Sunshine-Hill, GDC 2026; moved from M2's locomotion task)
- [ ] Blueprint actions: a UObject-based Blueprint action base plus a USTRUCT wrapper that runs it, since Blueprint can’t derive from a USTRUCT. Planning data (preconditions, effects, cost) stays in the struct; only the execution logic is in Blueprint. Stateless by default like C++ actions: one shared object per species asset (as with anim notifies), per-agent data through instance data, with helper nodes to read and write it and a validator that warns about mutable Blueprint variables. Measure the Blueprint call overhead against a C++ action. After the usability test, decide whether an opt-in per-agent instancing flag (like GAS’s instancing policy) is worth its cost
- [ ] Edit-time validation: missing effects, goals no action can satisfy, empty diets. The unreachable-goal check runs the planner itself: plan each goal from an empty start state with a generous budget, and NoPlan means unreachable (Sturtevant). At runtime in development builds, setting a fact the species' registry doesn't contain is reported once with its tag name instead of being silently ignored (HTN Planner)
- [ ] Extension guide v0, as the programmer guide's pages: add one new C++ action, one Blueprint action and one new need using only the guide
- [ ] Usability test: Samuel builds a species from your guide, data plus at most one action struct, while you note the friction

**Done when:** The second species exists using only data plus, at most, one new action subclass.

**Learning goals:**
- Instanced UObjects, the Asset Manager and data validation
- Designing extension points: what you expose, what you keep sealed

**Reading:**
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter05_Six_Factory_System_Tricks_for_Extensibility_and_Library_Reuse.pdf (orig. Game AI Pro 3, ch. 5): Six Factory System Tricks for Extensibility and Library Reuse — Kevin Dill
- Game AI Pro 360: Guide to Architecture, ch. 21 (orig. Game AI Pro 3, ch. 8): Modular AI — Kevin Dill and Christopher Dragert
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter42_Building_Custom_Static_Checkers_Using_Declarative_Programming.pdf (orig. Game AI Pro 3, ch. 42): Building Custom Static Checkers Using Declarative Programming — Horswill, Zubek, Viglione
- Unreal docs: Data Validation
- Free PDF: https://philarchive.org/archive/EVARPT (paper, 2011): Representing Personality Traits as Conditionals — Richard Evans (optional background for the traits task)
- Antonio Muñoz Gallego, How to power-up Unreal Engine Behavior Trees: Subnautica 2 (AI and Games Conference 2025, video https://www.youtube.com/watch?v=uqFBbbRfAgI): utility inside behaviour trees, GAS separating deciding from executing; input for the Blueprint-wrapper decision and the traits task (moved from M2 on 2026-12-25). Not watched yet
- Slides: https://aka.ms/bengdc26 (GDC 2026): Best Practices for Character Navigation — Ben Sunshine-Hill. Reviewed: stuck detection, cost limits, two-phase penalties, time-sliced queries; takeaways in docs/references.md (moved from M2 on 2026-12-25)

## Living ecosystem

Resources, populations and three species that regulate each other.

### M5 Ecosystem layer

The world owns resources and populations; creatures are born and die for reasons.

- [ ] World subsystem: registry of agents, resources and populations per species. Everything refers to agents by a stable id, never by actor pointer, because actors are swapped at promotion and demotion (Cournoyer, ACU)
- [ ] Resources: plants with logistic regrowth, water sources with capacity, a season hook. Each kind of resource keeps its data in a typed plain struct of its own (food, water), held by the subsystem with its target (notes/m2-targets.md, point 4): actions such as Eat read and change it, and it gives the target selector the resource's worth now, from the same data that updates the need (Evans 2011). Resources spawned at runtime do not carve the NavMesh by default (GOAP course, lecture 32). Optional idea: deaths and failures that create resources for other species, such as carcasses or droppings
- [ ] Spike: evaluate Unreal’s Smart Objects for resources and their slot claiming as reservations, and whether resources can also act as steering attractors (Kogelnig)
- [ ] Shared spatial grid for perception queries (food, water, threats) instead of per-agent sensing. The grid answers the target selector's `Sense Range` query, which M2 reads from the subsystem's target list (notes/m2-context-costs.md, 9a). Facts such as "water nearby" are derived from one owner (grid or registry), never kept as hand-maintained counters (GOAP course, lecture 20). Lague's repo ideas: per-species region maps with early-out nearest queries, precomputed nearest water per tile, predator and prey lists derived from diet. Territories and grass density live in the grid, never in nav areas (Sunshine-Hill). Perception results become facts through normalised bands such as ThreatNear and ThreatFar; each band costs one of the 64 facts (Abe et al., CAPCOM RE:2026)
- [ ] Life cycle: age, juveniles growing into adults, reproduction with cost and cooldown, death with a cause
- [ ] Genes: each trait is inherited from both parents at birth (blend or pick per trait) plus a small random mutation, clamped to the species range, as in Lague’s video. Births log the parents’ and child’s genes
- [ ] Event stream: births, deaths by cause, kills. Events also promote nearby agents out of the abstract tier, instead of giving abstract agents perception (Smrcek, KCD)
- [ ] Coordination outside the planner: alertness levels that swap goal sets, and a matchmaking system that pairs mates and hands out roles, like Shadow of Mordor’s investigation system. Events are processed with a delay proportional to distance, so the closest agent gets the first chance to react (Tomb Raider). A herd is a bodiless group agent with a shared blackboard that assigns roles with a cap per role; members' planners only react to their role (Horizon Zero Dawn)

**Done when:** Populations grow and shrink with no hardcoded spawning.

**Learning goals:**
- Spatial partitioning for cheap queries
- Logistic growth and carrying capacity
- Inheritance, mutation and selection pressure: how traits drift when nobody tunes them

**Reading:**
- Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter41_Simulation_Principles_from_Dwarf_Fortress.pdf (orig. Game AI Pro 2, ch. 41): Simulation Principles from Dwarf Fortress — Tarn Adams [core]
- Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter02_Efficient_Event_Based_Simulations.pdf (orig. Game AI Pro Online Edition 2021, ch. 2): Efficient, Event-Based Simulations — David “Rez” Graham [core]
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter33_Asking_the_Environment_Smart_Questions.pdf (orig. Game AI Pro, ch. 33): Asking the Environment Smart Questions — Mieszko Zieliński
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter34_A_Simple_and_Robust_Knowledge_Representation_System.pdf (orig. Game AI Pro, ch. 34): A Simple and Robust Knowledge Representation System — Phil Carlisle
- Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter04_Vision_Zones_and_Object_Identification_Certainty.pdf (orig. Game AI Pro 2, ch. 4): Vision Zones and Object Identification Certainty — Steve Rabin
- Game AI Pro 360: Guide to Tactics and Strategy, ch. 7 (orig. Game AI Pro 2, ch. 28): Modeling Perception and Awareness in Tom Clancy’s Splinter Cell Blacklist — Martin Walsh
- Game AI Pro 360: Guide to Architecture, ch. 14 (orig. Game AI Pro 2, ch. 7): Possibility Maps for Opportunistic AI and Believable Worlds — John Manslow
- Game AI Pro 360: Guide to Character Behavior, ch. 5 (orig. Game AI Pro 2, ch. 37): Using Queues to Model a Merchant’s Inventory — John Manslow
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter03_Advanced_Randomness_Techniques_for_Game_AI.pdf (orig. Game AI Pro, ch. 3): Advanced Randomness Techniques for Game AI — Rabin, Silva, Goldblatt
- Sebastian Lague, Coding Adventure: Simulating an Ecosystem https://www.youtube.com/watch?v=r_It_X7v-1E [core]
- Arjen Beij, The AI of Horizon Zero Dawn (Game AI North 2017), via Tommy Thompson's write-up https://www.gamedeveloper.com/design/behind-the-ai-of-horizon-zero-dawn-part-1-: herds as group agents with roles
- Steve Rabin, Agent Reaction Time: How Fast Should an AI React? (Game AI Pro 2, ch. 5, free PDF): reaction delays, a candidate trait
- Eric Johnson, Guide to Effective Auto-Generated Spatial Queries (Game AI Pro 3, ch. 26, free PDF): EQS-style position queries
- Pablo Armando Rodríguez Codes, The Living World AI Recipe Book: Practical Insights for Ambient Character Simulation (AI and Games Conference 2025, video https://www.youtube.com/watch?v=IKCRiUl5XxA): roaming, smart objects, reactions, personality and mood, schedules, smart areas. Not watched yet
- Vadim Petrov, Design for everything in Kingdom Come: Deliverance 2 (AI and Games Conference 2025, video https://www.youtube.com/watch?v=NjGo2mBxg2M): NPC sight and perception under 3 ms per frame, AI LODs. Not watched yet
- Optional (Game AI Pro free PDFs): Crytek's Target Tracks Perception System (Rich Welsh); How to Catch a Ninja (Brook Miles); The Role of Time in Spatio-Temporal Reasoning (Wetzel, Anderson); Squad Coordination in Days Gone (Tobias Karlsson)
- Sergio Ocio Barriales, You had me at 'AAAAHHH': On the importance of reactions in game AI (Game AI Pro Online Edition 2021, ch. 11, free PDF): reactions as a layer next to decision making (moved from M2 on 2026-12-25)

### M6 First ecosystem: plants, rabbits, foxes

A Lague-style world built only from the framework, starting simple and adding the predator last.

- [ ] Graybox map with water, plants and obstacles, placeholder meshes. Initial placement of plants, burrows and starting populations may use k-means as in Nightingale; nothing respawns to keep a population alive. Before starting, decide whether to build it through Unreal MCP (docs/notes/tooling-unreal-mcp.md)
- [ ] Rabbits only: explore, drink, eat, rest, with plants regrowing
- [ ] Mating: request and accept between two agents, rejection memory that fades
- [ ] Foxes: hunt and eat rabbits; rabbits flee. Optional: Warframe's "kung fu circle" so foxes take turns (GDC 2024). When a fox attacks, the herd splits into flee and fight groups through its group agent (Horizon Zero Dawn). Fleeing avoids foxes with a filter first and a fallback without it, never large path penalties (Sunshine-Hill, Kogelnig). The move request gains context, what to avoid and what attracts, which the adapter turns into a filter or path costs; actions never see the path (Kogelnig, AI and Games 2026; moved from M2's locomotion task)
- [ ] Reservations so two foxes don’t chase the same rabbit or two rabbits the same plant. Resources offer several approach slots, so a herd doesn't create a choke point at a waterhole (Pentheny, GDC 2013)
- [ ] First tuning pass by eye

**Done when:** A 20-minute run shows foraging, mating, hunting, fleeing, births and deaths without scripting.

**Learning goals:**
- Multi-agent contention and reservations
- How small parameter changes cascade through a food chain

**Reading:**
- Game AI Pro 360: Guide to Tactics and Strategy, ch. 3 (orig. Game AI Pro, ch. 28): Beyond the Kung-Fu Circle: A Flexible System for Managing NPC Attacks — Michael Dawe
- Game AI Pro 360: Guide to Tactics and Strategy, ch. 9 (orig. Game AI Pro 2, ch. 30): Modular Tactical Influence Maps — Dave Mark
- Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter06_Preventing_Animation_Twinning_Using_a_Simple_Blackboard.pdf (orig. Game AI Pro 2, ch. 6): Preventing Animation Twinning Using a Simple Blackboard — Michael Dawe
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 14 (orig. Game AI Pro 2, ch. 18): Context Steering: Behavior-Driven Steering at the Macro Scale — Andrew Fray [core]
- Slides: https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path (AI and Games Conference 2026): Stepping off the shortest path, slides 62–84 — Richard Kogelnig [core]. Why creatures queue to a shared target, context steering inside a corridor, drawbacks of path costs; read after Fray and before the fleeing task
- Free PDF: https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter41_The_Heat_Vision_System_for_Racing_AI.pdf (orig. Game AI Pro, ch. 41): The Heat Vision System for Racing AI — Nic Melder (the 1-D track map that corridor steering borrows; optional background for Fray)
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 16 (orig. Game AI Pro 2, ch. 20): Hierarchical Architecture for Group Navigation Behaviors — Clodéric Mars and Jérémy Chanut
- Game AI Pro 360: Guide to Architecture, ch. 18 (orig. Game AI Pro 2, ch. 11): Smart Zones to Create the Ambience of Life — de Sevin, Chopinaud, Mars
- Game AI Pro 360: Guide to Character Behavior, ch. 11 (orig. Game AI Pro 3, ch. 35): Ambient Interactions: Improving Believability by Leveraging Rule-Based AI — Hendrik Skubch
- Graham Pentheny, Crowd Simulation through Steering Behaviors and Flow Fields (GDC 2013), slides 14–25, 49 and 51–53: artificial choke points, flow fields, debug overlays
- Carles Ros Martínez, Obstacle avoidance for robots of multiple sizes and forms in Horizon Zero Dawn (Game AI Pro Online Edition 2021, ch. 9, free PDF): avoidance for elongated, animal-shaped creatures
- Rich Welsh, Looking for Trouble: Making NPCs Search Realistically (Game AI Pro 2, ch. 27, free PDF): a fox searching for a lost rabbit
- Laurent Couvidou, Flooding the Influence Map for Chase in Dishonored 2 (Game AI Pro Online Edition 2021, ch. 6, free PDF): hunting and fleeing
- Optional (Game AI Pro free PDFs): Taming Spatial Queries (Eric Johnson); RVO and ORCA: How They Really Work (Ben Sunshine-Hill)

### M7 Balancing harness

Run months of simulated time in minutes and read what happened.

- [ ] Accelerated fixed-step mode with no rendering (commandlet or -nullrhi). Reproducible with a fixed seed: no frame time, local time or locale as inputs, agents updated in stable id order. A scenario's final ecological state is hashed and compared against a stored hash as a regression test (Kogelnig, AI and Games 2025)
- [ ] Stats recorder to CSV: population per species, deaths by cause, resources; one row per sample with simulated time, in a format the playground can load (shared column names), so a run can be charted in the browser
- [ ] Trait drift in the recorder: mean and spread of each gene per species over time, plus a scenario that shows selection (for example, rabbits getting faster or more alert with foxes present)
- [ ] Planner analytics in the same recorder: plan lengths, cumulative action frequency (the 80/20 curve), failed plans, planning calls per second and the peak number of planners per sliding window, plus a planning heat map of where in the level planning happens (Jacopin’s GDC measurements as reference). Success statistics pooled per species next to the per-agent failure memory (Conway)
- [ ] In-editor population graph
- [ ] Browser view of a run: the playground gains a mode that loads a recorder file and draws it with its own charts, next to a playground run for comparison; re-reading the picked file gives near-live updates during a headless run. Nothing ships in the plugin
- [ ] Scenario presets: drought, no predators, doubled reproduction
- [ ] Tune until rabbits and foxes coexist through the drought scenario, the thing Lague’s run couldn’t do. A crash followed by recovery counts as success, not only steady coexistence (Sylvester, RimWorld); any randomness in selection uses a seeded RNG so runs are reproducible

**Done when:** 30 simulated days run headless in minutes, both species survive a drought, and the recorder shows traits drifting under selection.

**Learning goals:**
- Lotka–Volterra dynamics and why naive rules explode or crash
- Determinism and fixed timesteps for reproducible runs

**Reading:**
- Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter10_AI-Driven_Autoplay_Agents_for_Prelaunch_Game_Tuning.pdf (orig. Game AI Pro Online Edition 2021, ch. 10): AI-Driven Autoplay Agents for Prelaunch Game Tuning — Igor Borovikov
- Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter17_Game_Balancing_using_Genetic_Algorithms_to_Generate_Player_Agents.pdf (orig. Game AI Pro Online Edition 2021, ch. 17): Game Balancing using Genetic Algorithms to Generate Player Agents — Kazuko Manabe and Youichiro Miyake
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter40_Vintage_Random_Number_Generators.pdf (orig. Game AI Pro 3, ch. 40): Vintage Random Number Generators — Éric Jacopin
- Tynan Sylvester, RimWorld: Contrarian, Ridiculous, and Impossible Game Design Methods: loss and recovery as part of the story (five minutes)
- Richard Kogelnig, Debugging Across Time and Platforms: The Power of Determinism (AI and Games Conference 2025; video https://www.youtube.com/watch?v=H3B_C0qV3ok; slides on https://www.havok.com/presentations-and-sessions/): input for the reproducibility question and end-state hash regression tests

## Decision gate

Stop, look at the evidence, decide what this project becomes.

### G Decision gate

Decide with evidence: Fab product, portfolio piece, or pause.

- [ ] Review your session log: hours actually spent vs plan, and whether you still enjoy it
- [ ] Competitor teardown: Wildlife, Animal Behavior Kit Pro, Ecosystem AI, KMGoap
- [ ] Show the slice to your tech designer and agree on his involvement
- [ ] Decide and record it in the decision log; switch on the Fab milestone if the answer is yes

**Done when:** A written decision with reasons. Either answer is a good outcome.

**Learning goals:**
- Honest scoping: what a sellable product costs beyond the code

## Scale and showcase

Off-screen simulation, then the demo with your tech designer.

### M8 Simulation level of detail

The world keeps evolving off-screen at a fraction of the cost.

- [ ] Three tiers: full (actor and planner), reduced (low tick, simple actions), abstract (no actor). The abstract tier never runs the planner and skips execution, which was KCD1's mistake; it selects from data-configured patterns executed in C++ (Smrcek, KCD). The reduced tier uses a second locomotion adapter that follows NavMesh paths by setting positions
- [ ] Importance metric per agent: distance, visibility, relevance; it also sets each agent’s planning frequency and a cap on plans per frame
- [ ] Budgeted tier selection inspired by the LOD Trader. Start with KCD2's version: sort by distance, fixed quotas per tier, hysteresis, a round-robin refresh, and agents mid-switch still counting against the budget
- [ ] Abstract regional simulation using the same rates as the individual one; no top-down steering towards target ratios (unlike The Sims 3's story progression)
- [ ] Promotion and demotion that preserve needs, age, genes and counts, with no duplicates; the abstract tier keeps each region’s gene distribution, not just headcounts. Promotion re-dresses a pooled actor from the agent's data and replans, rather than restoring the middle of a plan (Cournoyer, ACU)
- [ ] Performance benchmark: agent counts vs milliseconds per frame. Also measure per-creature heap allocations; if they show up, consider inline allocators on the per-creature arrays (decision 2026-12-03). Add a grid heatmap of frame cost and an automated camera route over the hotspots in a packaged build, logging FPS per cell (Abe et al., CAPCOM RE:2026). Revisit the plan cache deferred in M1: measure planning cost in the running demo, and add a cache only if planning shows up, weighing its memory against the CPU it saves
- [ ] Locomotion at scale: the NavMesh adapter repaths only when a creature leaves its corridor, and runs time-sliced asynchronous path queries with a cost limit (FindPathAsync, CostLimit, HeuristicScale), measured against the benchmark's frame budget (Sunshine-Hill, GDC 2026; moved from M2's locomotion task)
- [ ] Spike: evaluate Mass for the reduced tier (optional)

**Done when:** Leave a region, come back, and its populations have moved on believably.

**Learning goals:**
- Budgeted LOD selection as an optimisation problem
- Conserving state across representations

**Reading:**
- Game AI Pro 360: Guide to Architecture, ch. 11 (orig. Game AI Pro, ch. 14): Phenomenal AI Level-of-Detail Control with the LOD Trader — Ben Sunshine-Hill [core]
- Game AI Pro 360: Guide to Character Behavior, ch. 10 (orig. Game AI Pro 3, ch. 34): 1000 NPCs at 60 FPS — Robert Zubek [core]
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter37_Alibi_Generation_Fooling_All_the_Players_All_the_Time.pdf (orig. Game AI Pro, ch. 37): Alibi Generation: Fooling All the Players All the Time — Ben Sunshine-Hill [core]
- Free PDF: http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter02_Creating_the_Past_Present_and_Future_with_Random_Walks.pdf (orig. Game AI Pro 3, ch. 2): Creating the Past, Present, and Future with Random Walks — John Manslow
- Free PDF: http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter36_Breathing_Life_into_Your_Background_Characters.pdf (orig. Game AI Pro, ch. 36): Breathing Life into Your Background Characters — David “Rez” Graham
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 13 (orig. Game AI Pro 2, ch. 17): Advanced Techniques for Robust, Efficient Crowds — Graham Pentheny
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 7 (orig. Game AI Pro, ch. 23): Crowd Pathfinding and Steering Using Flow Field Tiles — Elijah Emerson
- Epic: Your first 60 minutes with Mass https://dev.epicgames.com/community/learning/tutorials/JXMl/unreal-engine-your-first-60-minutes-with-mass
- Unreal docs: NavCorridor plugin https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NavCorridor (Unreal’s navigation corridors, used by Mass Navigation according to the Kogelnig talk; check before the Mass spike)
- Petr Smrcek, Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2 (GDC 2026) [core]: pages 34–51, and 15–31 for the KCD1 failure. Same topic at AI and Games Conference 2025 (video https://www.youtube.com/watch?v=yMlTT-yqdmc), to fill gaps the slides leave
- François Cournoyer and Antoine Fortier, Massive Crowd on Assassin's Creed Unity: AI Recycling (GDC 2015): pages 7–13, 24–26 and 31–43, before promotion and demotion
- Martin Weusten, The illusion of life: Managing NPCs in Avatar: Frontiers of Pandora (AI and Games Conference 2025; video not published yet): AI logic LOD beyond update rates, targeted LOD boosts, culling, LOD and NPC activities
- Arta Seify and Nathan Sturtevant, Living in Procedural Worlds: Creature Movement and Spawning in Nightingale (GDC 2023): abstract navigation graph, reachability, placement

### M9 Showcase with your tech designer

Your tech designer builds the showcase world (a savanna, or something fantastic) on the framework.

- [ ] Designer guide completed for the showcase, and two sample species built only from it
- [ ] Onboarding session: he creates a new species while you note every friction point
- [ ] Fix the friction points
- [ ] Support his demo level and animation work through the locomotion and animation hooks. For quadrupeds: spineflex and a speed-dependent head lead instead of turning like a biped (Karlsson, GDC 2016). Ideas for the attention and death animations: Hashimoto's state-driven gaze and physics-assisted deaths (CAPCOM RE:2026; notes in docs/references.md)
- [ ] Capture the demo video and write the portfolio write-up

**Done when:** A species you didn’t build lives in the showcase world, and the video shows a full predator–prey cycle.

**Learning goals:**
- Your framework through someone else’s eyes
- Turning engineering notes into a talk or article

**Reading:**
- Game AI Pro 360: Guide to Character Behavior, ch. 4 (orig. Game AI Pro 2, ch. 36): Realizing NPCs: Animation and Behavior Control for Believable Characters — Jeet Shroff
- Slides: https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path (AI and Games Conference 2026): Stepping off the shortest path, slides 47–61 — Richard Kogelnig. Path smoothing options (arc, spline, polyline with pure pursuit) so turns suit the animations
- Free PDF: https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter25_Animation-Driven_Locomotion_with_Locomotion_Planning.pdf (orig. Game AI Pro, ch. 25): Animation-Driven Locomotion with Locomotion Planning — Jarosław Ciupiński (if the showcase uses animation-driven movement)
- Tobias Karlsson, On All Fours: Creating Realistic Quadruped Locomotion (GDC 2016) [core]: slides 42–57; watched by Enrique on 2026-12-14 (the whole talk, video https://www.youtube.com/watch?v=9Su5es3mL7c)
- Optional (Game AI Pro 3 free PDFs): Optimization for Smooth Paths (Mark Langerak); The Illusion of Intelligence (Steve Rabin)

## Fab release

Only if the gate says yes. Off the schedule until you switch it on.

### F Fab release (optional, off by default)

Ship a supported product.

- [ ] Documentation site built from docs/guide/, plus the API reference
- [ ] Choose supported engine versions and automate their builds
- [ ] Store page: video, screenshots, feature list, pricing
- [ ] Support and update plan; check Fab’s licence tiers
- [ ] Beta with two or three outside developers

**Done when:** Live on Fab with docs, a support channel and a version policy.

**Learning goals:**
- Product work: docs, support and compatibility as ongoing costs
