# References and key takeaways

## Sebastian Lague, Coding Adventure: Simulating an Ecosystem
Video: https://www.youtube.com/watch?v=r_It_X7v-1E
Repo (work-in-progress rewrite, no reproduction yet): https://github.com/SebLague/Ecosystem-2

- Sensory radius; random exploring when nothing is seen (the GOAP "explore" pattern).
- Hunger, thirst and reproductive urge compete.
- Mating: male signals, female accepts with probability by desirability; rejected males remember and forget later.
- Pregnancy; juveniles grow, gaining speed and sight.
- Genes (gestation, sensing, urge, speed with a hunger/thirst cost, desirability) inherited and mutated. Core for us since 2026-11-04 (M4 traits, M5 genes, M7 drift).
- Foxes overhunted rabbits and both went extinct; coexistence is the M7 goal.
- Repo ideas: per-species region maps with early-out nearest queries (M5 grid); precomputed nearest water per tile; predator/prey lists derived from diet flags.

## F.E.A.R. GOAP (Tommy Thompson, AI 101; Orkin GDC 2006)

- Execution FSM with three states: GoTo, Animate, UseSmartObject. (In the paper.)
- About 70 goals with context-dependent priority functions; 120 actions; designers assign actions per character type. (From Tommy Thompson's video; the numbers are not in Orkin's paper.)
- Plan safety: validate on a copy of world state; per-goal ReplanRequired; recheck preconditions at action activation. (From Tommy Thompson's video; not in the 2006 paper. EcoSim's architecture rule on validating plans and rechecking preconditions stands on its own merits and on the GDC 2015 talk.)
- Plans usually 1–2 actions long. (Jacopin's GDC 2015 analytics.)
- Rats replanning far from the player wasted CPU (found by Jacopin; his chapter is Game AI Pro 360: Architecture, ch. 20). Motivates M8.

Checked against Orkin's paper on 2026-11-25 (18 pages; local copy in docs/sources/):
- STRIPS-like: goals are a desired world state; actions have preconditions and effects (p4–5). Four changes from STRIPS (p10–13): a cost per action, used to guide A* to the cheapest plan (A* searches world states, with actions as edges); no add and delete lists, both preconditions and effects being fixed-size arrays of world-state variables, which "makes it trivial to find the action that will have an effect that satisfies some goal or precondition" (p12); procedural preconditions (CheckProceduralPreconditions, for example running away only if a path to safety exists, checked on demand because pathfinding is expensive); and procedural effects (ActivateAction sets the FSM state and parameters, since effects take time).
- The paper does not state the search direction. Matching effects to the goal and to preconditions implies backward chaining, and Higley confirms regressive A* at Monolith (GDC 2015). Jacopin states it outright for GOAP: "search as path planning in a space of states, applying actions backwardly from the goal state to the initial state" (Game AI Pro 2, ch. 13, p117, citing Orkin's 2004 chapter in AI Game Programming Wisdom 2). So "regressive as in F.E.A.R." has a written source, though not this paper. Re-read for M1 Task 4 on 2026-11-26 (planner section, p10–13): no corrections.
- World-state variables are 4-byte values: bools, enums, and handles or pointers to a value in the parent goal's or action's precondition array (AtNode, p12). One slot each, so the planner reasons about one weapon and one target; "attention-selection sub-systems outside of the planner" choose which (p12). This is EcoSim's propositional decision.
- Goal Sets and Action Sets per character type; a rat with no attack action fails to plan KillEnemy and falls back to Patrol (p6). The same goals with different action sets is EcoSim's species-as-data idea.
- Benefits: decoupling goals and actions through a shared working memory (p7–8), layering simple behaviours (the "seven layer dip", p8–10), and dynamic problem solving: a blocked door is recorded in working memory and replanning finds another way (p10).
- Squads: a global coordinator re-clusters AI by proximity; squad behaviours fill slots, send orders that each AI weighs against its own goals (fleeing can trump an order), make sure two AI aren't sent to the same node, and monitor progress (p13–14). Complex squad behaviour emerges from simple ones (p14). Dialogue explains intentions and even a lack of action ("I've got nowhere to go!", p15).

To consider in EcoSim:
- M1 action contract: procedural checks run on demand, only for actions the search actually considers, because they can be expensive (confirms the plan).
- M2 executor: failures go into working memory and replanning uses them (confirms the failure memory); procedural effects are the executor starting a primitive, not the world changing at once.
- M3: a creature's equivalent of "I've got nowhere to go!" in the debugger when no plan exists.
- M5 coordination: the F.E.A.R. squad pattern (slots, orders weighed against own goals, no two members to the same node) next to the Shadow of Mordor and Horizon Zero Dawn group agents.

## GOAP course, lectures 20 and 32 (watched 2026-11-05)

Mostly confirms the M0 audit; useful as a list of pitfalls to design against.

Lecture 20, multiple agents (patient and nurse):
- Agents coordinate through a global world state: the patient's PostPerform adds "Waiting" (a count), and the nurse's GetPatient action requires it. Every nurse plans against the same global count, so several can plan for one patient; the losers find an empty queue in PrePerform, fail and replan. Contention is resolved by failure, not by reservation (M6).
- PrePerform claims the target by dequeuing it, a reservation in disguise. If the plan fails after the claim, the patient is never put back. Claims must be released when an action ends or aborts, whatever the result (M2 executor `End`, M6 reservations).
- The "Waiting" count and the patient queue are two copies of one truth, updated by hand in different places. Facts like "a patient is waiting" should be derived from one owner (a query or registry), not kept as counters (M1 facts, M5 registry).
- The Inspector visualiser showed current action, goals and each action's preconditions and effects, mainly to catch misspelled string keys. It did not show the plan. GameplayTags remove that class of bug; our debugger must show the plan and why (M3).
- A text panel listed the global world states every frame: a world-level view is worth having next to the per-agent one (M3).

Lecture 32, monitoring agent states (puddles and janitor):
- `GStateMonitor`: a per-agent component watches a belief ("busting"), decays a strength value over time, and at zero spawns a resource (a puddle), adds it to a queue, raises a world state and clears the belief. A rough need with a consequence (M2 needs with curves; M5 events such as death by thirst).
- The countdown resets fully as soon as the satisfying action is running, not when the need is actually satisfied. Our needs only change while an action really relieves them (`Drink` reduces thirst per tick).
- One component per monitored state, configured with strings in the Inspector: the opposite of our one-agent-component rule and tag-based configuration.
- Registering a new resource means adding it to a queue and raising a world state by hand; the course itself warns to keep both in sync. One owner for both (M5 registry, M6 reservations).
- Puddles were NavMesh obstacles and agents got stuck between them, so the course turned it off. Resources that appear at runtime should not carve the NavMesh by default (M5, M6).
- Idea worth keeping: an agent's failure creates a resource that triggers another species. For an ecosystem: carcasses from deaths that scavengers or foxes eat, or droppings that fertilise plants. Not planned; a candidate once M5 resources and events exist.

## Others
- GOAP course (baseline, Unity): Penny de Byl, Goal-Oriented Action Planning (Udemy). Final solution audited in docs/audits/m0-legacy-port.md; lectures 20 and 32 above.
- Unreal Mass intro: https://dev.epicgames.com/community/learning/tutorials/JXMl/unreal-engine-your-first-60-minutes-with-mass
- Red Blob Games A*: https://www.redblobgames.com/pathfinding/a-star/introduction.html (read by Enrique; re-read by Claude for M1 Task 4 on 2026-11-26)
  - The loop: pop the lowest-priority node from a priority queue; for each neighbour, new_cost = cost_so_far[current] + edge cost; if the neighbour is new or new_cost is lower than its best known cost, record the cost, push it with priority new_cost + heuristic, and set came_from. No separate closed list: a node reached again more cheaply is pushed again, which the page notes differs from textbook versions.
  - Check the goal when a node is removed from the queue, not when it is added: stopping on add only works when every step costs the same and breaks once costs vary (the page's A→E example).
  - A* finds the optimal path as long as the heuristic never overestimates; a smaller heuristic tends towards Dijkstra, a larger one towards greedy best-first.
  - To consider in EcoSim, M1 Task 4: test the goal on pop (CheaperPlanWins with DrinkFromPuddle at cost 4 fails if the test is on push, since the puddle node is already satisfied when generated at cost 4 while GoToWater, Drink costs 3); keep a best-cost map keyed by state for lookups only, never iterated. As built, the key is the state, and each state keeps several nodes, so a cheaper but deeper path cannot hide a shallower one that fits MaxDepth (`FEcoPlanScratch::LastNodeByState`).
- Game AI Pro chapters: docs/reading-map.md

## GOAP: Ten Years of AI Programming (GDC 2015: Peter Higley, Chris Conway, Éric Jacopin)
Notes checked against the full talk transcript on 2026-11-17. Higley's deck re-read on 2026-11-26 for the second M1 plan: "IsValid() for Desired World State" on actions, which "may require more World State", and "most of the boolean states were folded into one enumeration" are on the slides; no corrections.

Shadow of Mordor (Peter Higley, Monolith):
- Goals are a fixed-priority list, evaluated top-down. Each goal has a cheap IsValid check (no point in KillEnemy without a known enemy) and declares a desired world state. If no plan is found, the next valid goal is tried. When a plan finishes, the whole list is evaluated again from the top.
- Actions also have IsValid checks, and the check receives the desired world state: GoToNode is asked "can you reach node Y?" and says no if Y is unreachable. Actions can add requirements (MeleeAttack needs a melee weapon equipped and to be at the target).
- World state variables carry values, not just booleans: "use node X", "attacking character Y". The goal sets the value; actions pass it along. Goals and actions only care about a few variables; the rest are ignored when checking whether a state is satisfied.
- Search: A* from the goal's desired world state back to the current world state. Neighbours are the actions that satisfy an outstanding variable; cost is a fixed cost per action, so it minimises the number of actions; heuristic = number of outstanding variables. A plan is complete when every variable is satisfied by an earlier action or by the current world state. Worked example: KillEnemy → MeleeAttack wins over RangedAttack because a melee weapon is already equipped, leaving one outstanding variable instead of two.
- Up to 50 AIs could hit the planner in one frame; rarely reached, and the planner was never throttled. The planner "occasionally" showed up in profiles, never as a main hot spot.
- Planning cost scales with the number of world state variables: about 40 booleans that were never true at the same time (Cower and similar) were folded into one enum, leaving about 10 variables.
- Keep plans short by moving logic out of the planner into other systems:
  - Low level: weapon sheathing became an animation transition instead of a world state variable plus an action. The planner only cares that the attack animation plays and waits until the low-level system says it is done.
  - Mid level, "planner-driving" systems: awareness (ambient, suspicious, alert) drove animation and player feedback, and also segmented the goal list; changing awareness swaps the goal list, so invalid goals are never even checked. A late addition that saved CPU.
  - High level: the investigation system. At first each orc's investigate goal checked whether someone else was searching, which looked silly and cost planning with 10–30 orcs around a body. Orcs now report a disturbance to the system, which picks who searches (closest, or a captain) and assigns roles: lead investigator, dismissed, watch the investigator's back. The planner only reacts to its role. The third role was added later in minutes.
- Separate systems also make behaviour easier to improve, for example random delays.
- Q&A: a working memory (collections of facts), a central blackboard for all orcs and one per orc. Throttling the systems that cause replans was enough; the planner itself was never throttled.

Tomb Raider (Chris Conway, Crystal Dynamics):
- GOAP library written in 2–3 weeks in 2006 and about 90% intact in 2015; most time goes into goals and actions.
- Situational costs: melee 1 plus a 20 m GoTo (cost 20) = 21 loses to ranged 10 plus GoTo 1 = 11 at range. Better than hard limits ("melee under 5 m only"), which break when ammo runs out or a weapon breaks. Costs also vary with the equipped weapon (machine gun cheaper than bow, dual swords cheaper than fists), and they let competing multi-action methods emerge (take off, fly, land, melee vs running there).
- Motives (from Godfather, inspired by The Sims): hunger, thirst, suspicion, fear. Motives gate goals: investigate is only considered above a suspicion threshold, so the first thrown rock gets a reaction without a plan and the second gets an investigation. Actions change motives (a successful attack lowers fear).
- Multiple plan candidates: one per object that can satisfy a need, cheapest (requirements, distance) wins. For combat, a candidate per target with a cost penalty on secondary targets, so the NPC keeps its current target unless another is much cheaper (an enemy jumping in front of it).
- An action can submit alternative requirement lists (bow already equipped vs machine gun that may need ammo) and the planner costs them all.
- Situational requirements: an object injects its own requirements. A dinner table needs food and a drink, so the plan becomes food server, bar, then table; using the table consumes them (inventory effects).
- Parent actions or the goal monitor the running child action: finish it early (line of sight found on the way), change its requirements (a cover point became free), or cancel the plan (target died). Actions must keep checking that their requirements are still feasible while running.
- The same monitoring is where NPCs announce intent to each other ("I'm going for her, two seconds away") and to the player, so complex plans don't look confused.
- Open-ended actions (keep shooting: reload, step out, aim, fire) stay active and report a remaining cost, so the planner can still switch to something cheaper without rebuilding the same plan every time.
- Success statistics per goal and action tune costs (a type that keeps failing melee does it less); saved with the game at tunable milestones, per NPC type.
- Designers asked for more control than a fixed priority list, so goal selection runs through a visual behaviour graph (pre-combat vs combat goal sets, custom ordering and conditions; a graph, not a tree; always ends in idle).
- Debugging is critical: designers fall back to scripting when they can't tell why an NPC does something. The debugger answers what is it doing (plan, actions, current step), why isn't it doing something else (at the last planning, each alternative considered and why it was rejected) and what did it do before and why (timestamped history, with the rejected alternatives of each past decision).
  - Re-read on 2026-12-09 for the debug view (slides 37-39): the three questions are on the slides as noted. Missed: question 1 also asks when each action started and why completed ones finished (EcoSim tracks neither yet; an M3 candidate), and question 2 includes "why haven't we been able to create a better Plan while the current Plan is active?", which the debug view's skip reasons answer.
- Q&A: planning frequency is dynamic (on screen or near the player plans more often). Events are processed with a delay proportional to distance, so the closest NPC gets the first chance to react; "cookies" limit how many may investigate.

Analytics (Éric Jacopin):
- Data from F.E.A.R. (through its SDK), Shadow of Mordor and an alpha of Rise of the Tomb Raider; Killzone 3 and Transformers 3 (HTN planners) for comparison.
- Plans are 1–2 actions; some of length 3 and 4 in F.E.A.R. and Mordor.
- Failed plans (generated but not executed) are worth recording next to successful ones.
- Concurrent active NPCs: F.E.A.R. and Rise are similar; Mordor about ten times more, up to 150 in a session, and up to 400 NPCs on screen. Mordor's 50-planner limit was exceeded within 0.4 s sliding windows, typically 2–3 s, up to 70 within 10 s.
- HTN planning was faster than F.E.A.R.'s GOAP; Rise's alpha matched Transformers 3. Killzone 3's AI ran at 5 Hz.
- Cumulative action frequency follows 80/20: two actions make 50% of F.E.A.R.'s plans (animation actions); actions needed to reach 80%: 8 in F.E.A.R., 14 in Mordor, 4 in Rise alpha. Some Mordor actions appear once in about 33,000 actions.
- Advice: short plans (three actions at most); make the frequent 20% fast; use action costs to steer action usage; planning heat maps (where in the level planning happens); limit the number of NPCs that may plan at once.

To consider in EcoSim (suggestions; raise each in that task's design note):
- M1 action contract: the procedural check sees the desired values, as Mordor's IsValid did ("can I reach that water?"), not a simulated future world.
- M2 goal selection: below an urgency threshold a need may trigger a reaction without a plan (Tomb Raider's first rock).
- M2 context costs: a cost penalty on non-current targets keeps an agent on its target unless another is clearly cheaper; hysteresis for targets as well as goals.
- M2 targets: if a target's identity must travel through a plan, Mordor's answer is a world state variable whose value is a handle, set by the goal or the plan candidate. The decision to stay propositional holds; this is the extension path.
- M3 decision history: store the rejected alternatives and reasons with each past decision, not only the chosen plan.
- M5 coordination: distance-delayed event processing so the closest agent reacts first; a role-assigning system that the planner only reacts to.
- M7 analytics: failed plans, peak planners per sliding window, cumulative action frequency, planning heat map.

## Optimizing Practical Planning for Game AI (Éric Jacopin, Game AI Pro 2, ch. 13; read 2026-11-16)
Free PDF: https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter13_Optimizing_Practical_Planning_for_Game_AI.pdf

Context: his planner is forward breadth-first over predicate actions with parameters (Take(?location, ?creature, ?object)) read from text files, not regressive A* over booleans. Half the chapter (unification, iterating over predicate pairs) is about parameters we do not have. It does not cover "specified" masks, enum facts or heuristics.

Method, before any optimisation:
- Measure first: microsecond timers with at least 4 significant digits, several runs under the same conditions; memory measurements must be exactly repeatable; measurement code behind conditional compilation. In-game planning takes at most a few milliseconds; a GOAP-like planner makes less than one plan per second per NPC, plans at most about 4 actions.
- Design tests in three groups: correctness on game problems (plans must be solutions, and shortest or cheapest), scaling tests (more and more objects of one kind so the branching factor explodes while the solution stays the same), competition tests (many solutions of equal length so the search space is huge). Any change that slows these down is not an improvement.
- Then profilers; only when nothing stands out, redesign data structures and algorithms.

Data structures ("shrink memory first; time cannot be less than space"):
- Share identifiers by position: intern each predicate once into an index (hash map while loading, then a flat array), and shrink the index type once the count is known (unsigned char under 256). This is exactly the fact registry.
- Actions store preconditions and effects as index ranges in one array, so a predicate that is both a precondition and an effect appears once. A predicate may be in both sets only if negated in one of them (hold(gun) precondition, not(hold(gun)) effect).
- Plans: F.E.A.R. plans are at most 4 actions, so a fixed array (std::array<unsigned char, 4>) beats a vector with its 16-byte overhead.
- States as bitsets: set operations become bitwise operations; result = (state minus negative effects) plus positive effects. Keep generated states to detect duplicates (a closed set); 1000 states over 256 predicates is 32 KB as bitsets vs 12–40 KB of container overhead alone as std::set/unordered_set. Hybrid: compact arrays at rest, bitset while computing.
- Custom allocators before writing your own.

Hot spots in his profiler: matching state predicates to preconditions, and unifying parameters. Both come from parameterised actions. A propositional planner (ours: facts are booleans, targets are chosen outside the search, one plan candidate per resource in M2) has neither.

Also noted: later GOAP games such as Deus Ex: Human Revolution (Director's Cut) and Tomb Raider (2013) "sometimes" used forward search, "which seems easier to debug" (p117; the chapter does not say which game did what). We keep regressive search; the M3 debugger has to pay for that.

Re-read in full for M1 Task 4 on 2026-11-26. One correction (the forward-search sentence above) and details the notes had missed:
- p117: GOAP applies actions "backwardly from the goal state to the initial state" and introduced action costs, which Jacopin calls a search heuristic. This is the written source for F.E.A.R.'s search direction (see the F.E.A.R. notes).
- p118: a complete search returns the shortest plans, so "NPCs won't get redundant or useless actions to execute". For a cost-based A* the equivalent promise is the cheapest plan, which also has no useless actions; the DoesNotRepeatSatisfiedEffect test checks it.
- p118: game problems alone are too small to show an optimisation; that is why the benchmark needs scaling and competition cases.
- p120: encode navigation as one action that "magically" reaches the location and delegate its execution to a routine; GoToWater is exactly that.

To apply in EcoSim:
- M1 world state: one uint64 bitset; equality and hash are integer operations; a closed set of visited states in the search.
- M1 registry: already the sharing pattern; FEcoFactId as int32 is fine at 64 facts, shrink only if memory ever matters.
- M1 types: FEcoActionDef with positive preconditions and effects only for now; negative effects (Drink makes Thirsty false) come up when needs arrive in M2 and are decided then, with Mordor's enum facts as the alternative.
- M1 plan result and search nodes: inline allocators sized for short plans (TInlineAllocator<8>) instead of heap-growing arrays.
- M1 benchmark task: measure in microseconds with FPlatformTime, repeat runs, report 4 significant digits; keep the measurement code behind a macro. Add a scaling test (many actions sharing the same effect) and a competition test (many equal-cost plans) next to the 20/50/100-action benchmark.
- M3: the debugger must show the regressive chain, since we do not get forward search's easier debugging.

## Introduction to Search for Games (Nathan R. Sturtevant, Game AI Pro 2, ch. 22; read 2026-11-25)
Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf

A short introduction to the search section of the book: why and when to search, not how A* works (Red Blob's guide covers the mechanics).
- Search replaces hand-authored analysis: query the engine for what an action would do instead of writing rules. A 1-ply search plus a simple evaluation beats static rules that must be retuned whenever the game changes. The deeper the search, the weaker the evaluation can be, with diminishing returns; each game has its sweet spot.
- Three requirements: a state holding everything the AI cares about, a function returning the valid operators in a state, and a way to apply an operator to a state (the only step that changes it).
- The search representation should match the engine where possible. When it is an abstraction (navmeshes over physics), mismatches cause strange behaviour such as characters caught on geometry. Abstraction is still what makes search affordable: abstract movement away, offer melee vs ranged instead of every weapon.
- Efficiency: store sequences of operators rather than copies of states, keep one state plus an undo stack in depth-first search, preallocate and avoid memory allocations during search.
- Other uses of a search engine: deciding which GUI elements are enabled, undo and replays from operator sequences, dynamic tutorials and hints, and debugging, since even a simple exhaustive search reaches many states and exposes unintended consequences of the design.
- Search is a poor fit when operators are expensive to apply, too numerous, or states hard to evaluate; continuous allocation problems suit linear programming better.

What stood out to Enrique: using the planner for debugging tools, search being useful in games well beyond pathfinding, and avoiding memory allocation during the search.

Re-read in full for M1 Task 4 on 2026-11-26: the notes above are correct and complete.

How it maps onto EcoSim's planner:
- State = the set of goal facts not yet satisfied (regressive search); valid operators = actions with at least one effect in that set; applying an operator = removing its effects and adding its preconditions.
- The facts are an abstraction of the world, so they can disagree with it; that is why actions recheck their preconditions when they start.

To consider in EcoSim:
- M1 Task 4: store the chain of actions (a parent link and an action index per node), not copies of states along the path, and avoid allocating during the search where possible; the caller-owned buffers in the second M1 plan finish the job.
- M4 validation: use the planner itself as a checker. For each goal of a species, plan from an empty start state (or the species' typical starting facts) with a generous budget; NoPlan means no sequence of that species' actions can ever reach the goal. That is the "goals no action can satisfy" check, done by search instead of by hand-written rules.
- M3: the debugger can list the valid actions in the current state, the same query the search uses (his GUI point).

## Stepping off the shortest path (AI and Games Conference 2026: Richard Kogelnig, Havok)
Slides with speaker notes: https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path
Sections by slide number: recap 12–32, goals 33–46, smoothing 47–61, corridors and steering 62–72, path costs 73–84, choice routing 85–100.

What goes wrong with raw shortest paths:
- A* plus string pulling gives exactly one path. It hugs walls, turns sharply at corners and offers no alternative.
- Paths to the same goal collapse at the first shared corner, so characters queue (a "conga line") even in open space.
- A navmesh models radius, step height and character height, not movement: on it the character is a point that can turn on the spot.
- Navmesh tessellation changes the results: which faces a cost can be painted on, how wide the face corridor is, and what a search costs.

Three layers:
- Corridor: the coarse sequence of navmesh faces from A*.
- Path: the string-pulled or smoothed line inside that corridor.
- Path following: steering that can be pushed off the path, get back on it, and work with collision avoidance.

Smoothing:
- Solve each corner locally (arc, spline; clothoids are the gold standard). A global solve has to be redone whenever the character is pushed.
- Cheaper option: a polyline followed with pure pursuit (find the closest point, look a fixed distance ahead, steer at that point). A polyline is also easy to pass to other systems.
- Smoothing removes the snap turns that hurt animation. It does not stop wall hugging or queues.

Corridors and steering:
- Build a corridor around the face path so the usable space no longer depends on tessellation, then steer locally inside it.
- The steering comes from racing AI: a 1-D map across the track (Melder's heat vision), generalised by Fray's context steering into interest and danger, applied across the corridor's portals. Context comes from the game and other characters, for example smart object attractors.
- Unreal ships this as the NavCorridor plugin, which Mass Navigation uses (successor to ZoneGraph), according to the talk notes.

Alternative paths:
- Cost on navmesh faces ("dead here", "field of fire here") is the simplest way to bend A*. Drawbacks: sensitive to tessellation, searches can flood fill, hard to tune.
- "Congestion pricing": each route adds cost to the faces it uses, so the next search pays more for a crowded route. Same drawbacks, and searches can no longer be shared.
- Choice routing and via paths (from road networks): search from both ends, build several distinct routes through shared or chosen via nodes, then pick one with utility. Not in Havok's SDK yet. Navmeshes are not road networks, so limit expansions, search a coarser graph, and pick routes per group.

To consider in EcoSim (suggestions, not decisions; raise each one in that task's design note):
- M2 locomotion interface: a move request carries a destination plus context (what to avoid, what attracts). Corridor, path and steering stay inside the adapter; actions never see path points.
- M2 context costs: rank plan candidates with a cheap distance estimate instead of a path query each (our idea: his flood filling is about costs on NavMesh faces).
- M5 Smart Objects spike: check whether resources can act as steering attractors as well as reservation slots.
- M6 fleeing and shared targets (waterholes): context steering inside a corridor first. Keep fox avoidance in steering and goal choice before trying per-agent path costs.
- M8 Mass spike: evaluate NavCorridor at the same time.
- M9 animation: polyline plus pure pursuit as the first smoothing option.
- After version 1: choice routing for groups that should split across routes.

Follow-up references from the talk notes:
- Andrew Fray, Context Steering (Game AI Pro 2, ch. 18): already in docs/reading-map.md under M6.
- Nic Melder, The Heat Vision System for Racing AI (Game AI Pro, ch. 41): https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter41_The_Heat_Vision_System_for_Racing_AI.pdf
- Jarosław Ciupiński, Animation-Driven Locomotion with Locomotion Planning (Game AI Pro, ch. 25): https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter25_Animation-Driven_Locomotion_with_Locomotion_Planning.pdf
- Ben Sunshine-Hill, Best Practices for Character Navigation (GDC 2026), slides: https://aka.ms/bengdc26 (not reviewed yet)
- Unreal NavCorridor plugin: https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NavCorridor
- Mikko Mononen, Simple Stupid Funnel Algorithm (string pulling): https://digestingduck.blogspot.com/2010/03/simple-stupid-funnel-algorithm.html
- Paul Roberts, Believable Routes: A Pathfinding Acceptability Metric (Game AI Uncovered, Volume 1; not free).
- Alternative Routes in Road Networks (ACM Journal of Experimental Algorithmics, 2013): the choice routing and via path paper.
- Matej Marko, Navigation in Kingdom Come: Deliverance, and Piotr Gieroba, From NPCs to Armies: An Introduction to Crowd Simulation for Games (both AI and Games Conference 2026; videos due on the conference's YouTube channel; not reviewed yet).

## Talks reviewed 2026-11-24 (slides and notes supplied as PDFs)
Read in full from the PDFs; page numbers are PDF pages. None of the slide decks had speaker notes. The three "Notes" entries are summaries written from captions, not the talks themselves.

### Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2 (Petr Smrcek, Warhorse, GDC 2026)
- KCD2: two 4×4 km maps, 2,400 NPCs (1,400 in Kuttenberg), every NPC always present and simulated (p5).
- KCD1 failure: "optimise later". LOD removed render, animation and physics and added LOD branches inside the behaviour tree, but far NPCs still ran the whole selection tree; trees alone cost 5.5 ms (p11–22). At LOD, movement became teleports invisible to the script (p18). Moving AI to a worker thread meant deferred writes through cached transforms and anonymous lambdas, with ordering problems (p23–30). Result: about 600 NPCs at 30 FPS (p31).
- KCD2 has three LODs (p34–38): Close (70 NPCs, up to 150 m), Middle (up to 400 NPCs or 600 m; exact position and state, full AI, can switch to Close quickly), Far (position within about 10 m, no states or items, behaviour execution not simulated).
- The Far tier selects behaviour without the trees: repeating patterns from time of day, NPC properties, constraints and deterministic chance, "configured in script, executed in code", movement along paths only; under 50 kB, about 25% of the memory (p39–41). Far NPCs have no perception; a crime is an event that promotes nearby NPCs to Middle (p42).
- Tier selection is a budget, not pure distance: sort by distance, the first 70 get Close, the next 400 Middle, the rest Far (code p47). Distance uses hysteresis and is refreshed every ~10 frames in a round robin shared with other systems (p46). Switching is staged and never instant (graceful tree cleanup, a switch budget, streaming), and NPCs mid-switch still count against the budget (p48–51).
- Kuttenberg: sightlines limited at whitebox stage, hand-placed visibility areas decide Close vs Middle; 1,400 NPCs at 60 FPS (p54–59). Time skip and fast travel run the simulation on small LOD budgets (p61–62).
- Animals are just spawned, with no identity (p64): the opposite of EcoSim's premise.
- KCD2 costs: trees 2.6 ms (−50%), LOD handling 0.8 ms, navigation 0.7 ms. Advice: know where every NPC is, use threads, move standard logic into code, set limits early (p66–67).

### Out of Sight, Out of Mind: Improving Visualization of AI Info (Mika Vehkala, Guerrilla; Bill Merrill, Turtle Rock; GDC 2014 AI Summit)
GDC Vault: https://gdcvault.com/play/1020590/Out-of-Sight-Out-of
- Vehkala (p1–20): a hierarchical timeline of tracks per actor; Killzone Shadow Fall shows per-bot plan and HTN-task tracks with "activate plan / abort plan" entries (p7–11). Data-agnostic recording, about a week to integrate. Runs as an external tool (ReView), which our Unreal-only rule excludes.
- Merrill (p21–38), built in about one person-week: record first, visualise second (p26). Self-contained events with small quantised metadata in one contiguous stream with frame markers, oldest purged when full (p27). The timeline is rebuilt by replaying atomic events such as new path, new plan, plan completed (p28). Each event type versions its own serialiser (p29).
- Store inputs and re-run on scrub where possible; only that subset needs to be deterministic (p30). Keep metadata minimal: a failed node is node id plus failed precondition id pointing at static data; a tactical query is query id plus context, re-run to show every candidate and score (p31).
- Result: new engineers found tricky bugs much faster; the team "fixed bugs we weren't even looking for" (p37).
- Re-read on 2026-11-26 (Merrill's part) for the second M1 plan: no corrections. For the search trace: a failure is stored as ids into static data ("Node ID, Failed Precon ID"), so the trace records action indices and fact ids, never strings.

### Massive Crowd on Assassin's Creed Unity: AI Recycling (François Cournoyer, Antoine Fortier; GDC 2015 per the file metadata)
- Old limit: 100 NPCs (p5). The "bulk" system: thousands of cheap meshes plus a pool of full NPCs, in three states by distance: low-res (over 40 m, no entity), puppet (12–40 m, real mesh with low-res behaviour, most components off), autonomous (under 12 m, at most 40) (p7–10). Cost per bulk about 25 µs / 150 µs / 0.5–5 ms, roughly 100:1 (p13).
- Crowd collision skips physics: a 2D partition map, sliding on contact, always clamped to the navmesh (p19). "Shepherds" own the bulks and all their AI data; each bulk has a unique id; memory allocated once (p24–26).
- Swapping: pick the best-matching pooled entity, reapply colours and props, teleport it to the low-res position (p35–41). Entering autonomous must reset every modified variable and enter the right AI state quickly (p41). References use bulk ids, never entity pointers, because the entity behind a bulk changes (p43).
- 2,000 NPCs at 20% CPU, 10,000 at 49%; memory mostly fixed (230 MB for 2,000 bulks, +20 MB for 12,000) (p46–48). The 2D map is double-buffered with lock-free insertion and no removal (p51–52).

### Crowd Simulation through Steering Behaviors and Flow Fields (Graham Pentheny), with Steering with Context Behaviours (Andrew Fray); GDC 2013 AI Summit
- Steering as specialised behaviours plus one combining function; AI steering output goes through the same smoothing and filtering as player input (p4–13).
- Failure story: agents following the same path converge on one waypoint and create an "artificial choke point" (p15–22). Flow fields (a Dijkstra fill from the goal storing a direction per cell) suit shared destinations in mostly static worlds (p23–25, p54).
- Behaviours are pure functions, easy to parallelise and to scale down for LOD (p48). Visual debugging is mandatory: collision shape, movement direction, net steering force, current path direction (p49). Seek returns a velocity, not a force, and must be scaled by maxForce/maxSpeed (p51–53).
- Fray's half (p56–167) repeats his context steering chapter; extras are coarser context maps for distant agents (p146–152) and blending each map with the previous frame (p155).

### On All Fours: Creating Realistic Quadruped Locomotion (Tobias Karlsson, Microsoft; GDC 2016 AI Summit)
- Example: a virtual pet dog on HoloLens; not HoloLens-specific beyond the navigation data (p3, p10–11).
- Pathfinding radius = half the shoulder width; no turning limit because smoothing removes sharp corners (p6–9). Pipeline: rough A*, string pulling, subdivision, smoothing (p12–13). Spring-based smoothing left kinks; convex optimisation (Chambolle-Pock) was an order of magnitude better (p14–41).
- A quadruped cannot be rotated like a biped, and canned turn animations look bad in transitions (p42–43). Spineflex: bend the spine so both pairs of feet straddle the path while the root keeps its heading (p44–48). The head leads with speed-dependent look-ahead (p49); how much flex looks right depends on the animal (p50); ease in by turning the front, ease out by turning the rear (p51).
- Tricks: blend local motion from a precomputed table; check an animation's footprint (head, shoulders, root) before playing it; keep breadcrumbs to back out of dead ends (p53–57).
- Enrique (watched the video on YouTube, 2026-12-14): mainly pathfinding and quadruped motion, nothing for the locomotion task as built. For the footprint check in Unreal: extract the clip's root motion before playing it and test for a collision where it leads, with **Extract Root Motion From Animation** (`UMotionWarpingUtilities::ExtractRootMotionFromAnimation`, Motion Warping plugin; checked in the 5.8 source). Without that plugin dependency, the engine module has `UAnimSequenceBase::ExtractRootMotionFromRange` and `UAnimMontage::ExtractRootMotionFromTrackRange`. Claude: a capsule sweep from start to end, or along a few samples for a clip that curves, also catches a wall the clip passes through, which a test at the end alone misses.

### Living in Procedural Worlds: Creature Movement and Spawning in Nightingale (Arta Seify, Nathan Sturtevant; Inflexion; GDC 2023)
- UE5. Recast supports their requirements but is inefficient for many queries, so they built an abstract graph on top: regions grouped by terrain type, 200k navmesh polygons to 50k nodes (p16, p31–40). Terrain preferences make paths follow roads (p18–28); the graph speeds up queries such as "find closest unit" (p29–30).
- Connected components: label with a flood fill on static navmesh, repair locally when tiles change on dynamic navmesh; reachability becomes a label comparison (p48–77). Re-read on 2026-12-14 (Claude subagent, local deck): flood fill by breadth-first search (p56), repair when tiles change (p57); the repair is drawn, not written: a merge rewrites one label (p58–67), a split searches from each neighbouring region and gives the cut-off side a new label (p68–77), the costlier case; labels change at runtime as players build (p50, p53); the labels likely live on the abstract graph (p4, p97 list connected components among its queries); "compare labels" is implied, never written; nothing on targets off the navmesh, and no cost figures.
- Spawning: dynamic spawn points and k-means clustering over points of interest to spread creatures evenly (p78–96). A spawner that keeps the world populated, which EcoSim rules out as a sustaining mechanism.
- The slides are thin without the audio; demos at movingai.com/gdc23.

### RimWorld: Contrarian, Ridiculous, and Impossible Game Design Methods (Tynan Sylvester, Ludeon)
- "Not a game, a story generator" (p3). Loss is part of the story: "your mechanics must include loss and recovery" (p5).
- Apophenia: players see complexity that isn't there; complexity that is there but goes unnoticed is wasted. Recipe: abstracted feedback plus long-term relevance (p9–10).
- Pages 12–17 are about planning development work, not AI: an idea reservoir sorted into to-do lists, and the "ship-necessary razor" (could we ship without it?). Says nothing about AI architecture.

### Notes: Practical Utility AI (David "Rez" Graham, GDC 2024 AI Summit; GDC Vault 1034572)
- A decision is an action, its considerations and its valid targets. Inputs normalised to 0–1, curves output 0–1, so any curve fits any input. "Ask the world a better question" (damage ÷ target HP, not raw HP).
- Curves: power, logistic, and piecewise-linear (what The Sims 4 used almost everywhere, so designers could plot points). Anchor a curve on a neutral 0.5 (ten hits to kill = 0.1, x^0.3 maps it to 0.5).
- Combining: a product shrinks (five 0.5s ≈ 0.03), an average loses zero-vetoes, so use the geometric mean.
- Selection: highest score, weighted random, top-N, cut-offs, temperature. Random methods over many similar options suffer "death by a thousand cuts". Two passes (pick the action, then the target) beat action-target pairs.
- Re-evaluate on a timer of a few seconds and keep acting until the next choice is ready; time-slicing fixed about 90% of The Sims 4's performance problems.

Watched by Enrique on 2026-12-03. What stood out to Enrique: practical tips on setting up scoring, and on making one action's value comparable with another's; mostly habits for combining scores, shown across several examples. He did not see a deep treatment of the 0.5 anchor. Checked by Claude against the summary in docs/sources/: its anchor examples are arithmetically consistent (0.1^0.3 ≈ 0.50 and 0.5^0.3 ≈ 0.81; 0.25^0.5 = 0.50 and 0.5^0.5 ≈ 0.71), so they likely come from the slides. Reading: pick the input that should feel ordinary and draw the curve through 0.5 there, so considerations combined by the geometric mean stay comparable. It matters only when a decision combines several considerations.

### Notes: The Simplest AI Trick in the Book (four speakers, GDC 2024 AI Summit; GDC Vault 1034564)
Speakers per the Vault page (checked 2026-12-03): Jackson Barr (Digital Extremes), Rez Graham (Independent), Daniel Brewer (Digital Extremes), Jeff Orkin (Bitpart AI). From the planning chat's look at the video's slides (2026-12-03): Graham's slide "Considerations & Discouragements" confirms the discouragements notes below, DS = (∏C)^(1/n) × ∏D with a neutral discouragement of 1, and examples of repeating an action, targeting the same or a different object, and distance; navmesh point location is probably Brewer; the kung fu circle is Barr's; Orkin presented planners learned from examples.
- Discouragements (Graham): adding considerations that sit at 1 inflates a geometric mean (0.08 alone, 0.54 with three gates). Fix: score = (∏ considerations)^(1/n) × ∏ discouragements. Discouragements also model repetition (×0.5) and distance.
- Navmesh point location: check last frame's polygon and its neighbours first (temporal coherence).
- Warframe's "kung fu circle": ring points around the target's recent breadcrumbs, filtered and wrapped in a convex hull, 3–4 times a second, for attack scheduling and formations.

Other editions of the session, from the planning chat's scrape on 2026-12-03 (slides seen in sampled frames of the free Vault videos for 2013, 2017, 2018, 2019 and 2024, the 2014 and 2025 slide PDFs, the 2015 YouTube transcript; no audio, times approximate). A lead, not a source check.
- 2013 (Vault 1018059): Mark, Skyrim's synchronised goats, parameterised randoms and deterministic chaos; Dini, a tunable sigmoid curve; Brewer, self-documenting action results (a result struct with code, file and line through a macro); Orkin, barks in F.E.A.R. and the illusion of communication; Dicken, generating mazes that fit a definition; Rabin, 1D Perlin noise for movement, accuracy, attention and mood; Schwab, spend money on idle, blunder well, tell it to a tree.
- 2014 (Vault 1020832, slides 1020104): Graham, play your game weekly; Dill, modular targets; Schwab, breakpoints in the scripting language and "what are you trying to fix?"; Mars, formation slots (order slots and start positions, assign nth to nth); Abercrombie, production tricks; Dawe, an animation blackboard (also Game AI Pro 2, ch. 6); Shroff, befriend QA, act it out, "Next is Best".
- 2015 (Vault 1022320, free on GDC's YouTube channel): Rabin, reaction times (also Game AI Pro 2, ch. 5) and X-macro enum strings; Adamczewski, Sunset Overdrive, flood-fill the navmesh from spawn markup and drop unreached islands; Dill, generic blackboard data elements; Graham, an Arduino robot; Brewer, Warframe navmesh links learned from player traversal.
- 2017 (Vault 1024568): Rabin, you must sell the intelligence, emotions on demand; Churchill, stack canaries for Prismata's self-play crashes; Lewis per the title slide (Andrea Schiel per the Vault page), freeze the debug view when the game cannot pause; Sadoulet, Dishonored 2, a death noticed by observing a state change (alive at frame n, a corpse at n+1) through an observable component; Schwab, playtesting (don't explain, note friction, soft fails).
- 2018 (Vault 1025281): probably Rabin, jittered point sampling; Ocio Barriales, AI cheating (augmented perception, reserved information); Graham, the geometric mean of considerations; Short, categorise actions for players and NPCs, talk when the player is listening; Mark, "float", random sidesteps perpendicular to the threat during cooldowns (2-4 m ranged, 0.5-1.5 m melee).
- 2019 (Vault 1025901): Graham, a C# debug window called from C++; Dicken, systemic readability (one vocabulary across model and view); probably Rabin, simple + simple + simple = complex with layered influence maps.
- 2024 (Vault 1034564): see the notes above.
- 2025 (slides 1035568; video members-only): Schwab, debugging assumptions; Martin (IO Interactive), resources score agents; Graham, modern C++.
- No recording found for 2016 or 2020-2023, though the 2017 abstract implies a 2016 session.

Checked by Claude on 2026-12-14 against the 2014 and 2025 slide PDFs, for the context-costs task:
- Dill (2014, slides 8-12): a target is an interface (position, facing, whether it has an entity, the entity, whether it is still valid), built from data through a factory; an entity picker runs filters (side, geometry) and then a weight-based random pick over considerations (line of sight, distance, rank, role). Matches the lead. Applied: the selector's filters, then a score (context-costs note, point 3); weighted random waits for M6.
- Martin (2025, slides 11-23): resources score and choose the agents that use them; formation slots score agents and veto with a multiplier of 0 on distance and readiness; traffic intersections choose which agent goes. Matches the lead.

To consider in EcoSim:
- M6 herds: a plant or water hole scores the rabbits that want it and admits the best few (Martin), so a herd spreads over several plants instead of crowding one; ties in with claims.

### Notes: Modeling Individual Personalities in The Sims 3 (Richard Evans, Maxis, GDC 2010)
- Hierarchical choice (lot, Sim, interaction) makes cost additive; a lookup from motive to the interactions that satisfy it, so sated Sims scan nothing.
- Motive level of detail: background Sims don't decay; on screen, each motive is read off a daily curve plus jitter. "Story progression" steers the town towards target ratios with rare life events.
- Boltzmann selection P ∝ e^(s/T); temperature rises when a Sim keeps failing. Survival first: each Maslow level weighted about 10× the one above.
- A trait is mostly an extra motive that interactions advertise to; links live in data. Situations add or remove motives. Once met, a motive stays quiet for a while, which stops loops.
- Debug views showed every interaction considered with its desire and probability; a counterfactual mode used sliders to change hunger or mood and watch the choice change.
- No look-ahead: a tired, hungry Sim may sleep and wake up hungry. A planning prototype didn't ship.

To consider in EcoSim (from the talks above; raise each in that task's design note):
- M1 tie-breaking: the search must not depend on TSet or TMap iteration order, so a decision can be re-run from its stored inputs (Merrill).
- M2 needs and goals: needs and curves normalised to 0–1, curves anchored on 0.5, piecewise-linear curves as a designer option; if goals gain considerations beyond urgency × weight, combine them with the geometric mean and keep discouragements as a separate multiplied list (Graham). Tiered goal weights, survival far above mating; watch in M7 that strict tiers don't starve mating (Evans). EcoSim's goal-then-target order is already Graham's two-pass design.
- M2 executor: make abort graceful from the start; M8 demotion will use the same path (Smrcek).
- M2 targets: filter candidates by connected-component reachability before building one plan candidate per resource (Nightingale).
- M2 locomotion: smoothing and dead-end recovery live inside the adapter; temporal coherence for navmesh point location (GDC 2024 trick session, probably Brewer's segment).
- M3: store rejected alternatives as indices into the species asset, in a ring buffer per agent; keep the inputs so a search can be re-run on demand (Merrill). Counterfactual sliders: change a need and watch the choice change (Evans). Four locomotion debug overlays (Pentheny).
- M4: derive the nav radius from a body-size trait (Karlsson). Behavioural genes can shift a need's curve or scale a goal weight (Evans).
- M5: registry, hunt targets and reservations hold stable agent ids, never actor pointers (Cournoyer). Events promote agents instead of giving abstract agents perception (Smrcek). Initial placement of plants, burrows and populations may use k-means; nothing respawns to keep a population alive (Nightingale).
- M6: several approach slots per resource so herds don't make a choke point at a waterhole (Pentheny). Kung fu circle for foxes taking turns, optional.
- M7: a crash followed by recovery counts as success, not only steady coexistence (Sylvester). Any randomness in selection uses a seeded RNG so headless runs stay reproducible.
- M8: the abstract tier never runs the planner and skips execution, which was KCD1's mistake; it selects from data-configured patterns in C++ (Smrcek). Start tier selection with KCD2's budget (sort by distance, fixed quotas, hysteresis, mid-switch agents count) before the full LOD Trader. Promotion re-dresses a pooled actor and replans instead of restoring the middle of a plan (Cournoyer). A second locomotion adapter that follows NavMesh paths by setting positions for the reduced tier. No top-down population steering towards target ratios, unlike The Sims 3's story progression.
- M9: spineflex and a speed-dependent head lead for rabbits and foxes (Karlsson).

Follow-ups worth finding: Millington and Funge, Artificial Intelligence for Games (steering chapter); Sturtevant et al., Pathfinding and Abstraction With Dynamic Terrain Costs (AIIDE 2019). (Evans's paper now has its own section below.)
Not relevant: Chris Jurney, Motion Blobs (Double Fine, GDC 2012), about Kinect depth tracking.

## Dual-Utility Reasoning (Kevin Dill, Game AI Pro 2, ch. 3)

Free PDF: http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter03_Dual-Utility_Reasoning.pdf. Read by Enrique before M2's goal selection (record added 2026-12-22); sections 3.2-3.3 checked by Claude on 2026-12-03.

- Each option gets a rank and a weight: the highest rank with a plausible option wins, then a weight-based random pick among that rank's options. Zoo Tycoon 2's animals put needs at rank 0 and situations above them (3.3).
- Enrique's takeaway: M2 keeps the deterministic highest score; Dill's mix of deterministic ranks with a weighted random among plausible options is the way to add variety when goal selection is revisited (M6, decisions.md 2026-12-03).

## HTN Planner (urosidoki/htn_planner on GitHub; reviewed 2026-11-24)
https://github.com/urosidoki/htn_planner — read from the README as rendered on the repository page; the docs pages did not load, so cost, partial ordering and replanning details are not covered.

- A C++ hierarchical task network planner for game AI, not an Unreal plugin. Domains are written in a small text language and compiled ahead of time to C (lexer, AST, validation and linking, IR, codegen); the runtime never parses domain source. MIT licence.
- The planner returns a plan of primitive tasks; "the engine owns action dispatch, replanning policy, scheduling and world-state updates". Execution steps through a plan cursor: resolve, get and complete the current primitive task, with an explicit decomposition status.
- Engine functions are reached through an injected call-term registry with an explicit policy when a binding is missing (fail silently, or report through a callback).
- An instrumented build (`HTN_DEBUG_DECOMPOSITION`) records methods, branches, conditions, results, source ranges and scoped values as plain data, independent of any UI; the demo renders it with ImGui, and an engine can render it its own way. Ships a Natvis file for the Visual Studio debugger.
- In instrumented builds, writes to world-state facts the domain never references are kept for inspection but return false, so mistakes are visible.
- Backtracking memory is bounded and owned by the client (fixed capacity or fixed with overflow), with per-call usage statistics.
- Tests cover compiler diagnostics, generated planning, backtracking, ABI validation, concurrency and the public integration API; separate benchmark and diagnostic-test projects.
- README style: one plain sentence saying what it is, an honest project-status section, a small domain example followed by two sentences on what it means, a Mermaid pipeline diagram, a repository layout table, each section linking to deeper docs.

To consider in EcoSim:
- M1 search (second M1 plan): an optional trace output, compiled only in development builds behind a macro, recording expanded nodes and rejected actions with the unmet fact as plain data in EcoPlanner. Tests can assert on explanations, and the M3 debugger renders the same data. Confirms the plain-data, UI-independent direction already chosen for M3.
- M1 benchmark task: search buffers owned by the caller and reused across calls instead of allocated per call, with peak usage reported per call; fits Jacopin's "shrink memory first".
- M2 executor: a plan cursor (current action, complete, fail) as a small type in EcoPlanner, so plan stepping is unit-tested without a world. Confirms the planner returns a plan and the executor owns dispatch, replanning and cancellation.
- M2 and M4 conversion: setting a fact the species' registry does not contain is a silent no-op today (FEcoWorldState ignores invalid ids). In development builds, report it once with the tag name, as HTN does with unreferenced writes; M4 validation catches the static cases.
- M3: a Natvis entry for FEcoWorldState showing its bits, so the Visual Studio debugger shows facts without stepping through code. Optional.
- Not adopted: ahead-of-time compilation of a text domain. EcoSim's domain is the species asset, converted at load; designers stay in the editor.
- Re-read on 2026-11-26 for the second M1 plan. Two details the notes missed: "the application owns the debugger object", which captures execution "without changing planner logic" (the trace as a caller-owned, optional out-parameter); and scratch memory has an explicit overflow policy, fixed capacity or fixed with overflow to the heap, so EcoSim's caller-owned buffers need the same choice.

## Added from the claude.ai planning chat (2026-11-24)
Summaries below come from the planning chat's reading of each source; they have not been re-checked against the sources in Claude Code.

### The AI of Horizon Zero Dawn (Arjen Beij, Guerrilla; Game AI North 2017)
Read through Tommy Thompson's write-up, since the original slides are images: https://www.gamedeveloper.com/design/behind-the-ai-of-horizon-zero-dawn-part-1-
- Herds are group agents: no body, a shared blackboard, and roles with a cap per role.
- Under attack, a herd regroups into flee and combat groups.
- Groups don't update every tick.

To consider in EcoSim:
- M5 coordination: assign roles through a group agent, which the planner of each member only reacts to (as with Shadow of Mordor's investigation system).
- M6 herds: when a predator attacks, split the herd into flee and fight groups.
- Do not adopt the Collective's spawning and recycling of machines: it breaks the no-respawn rule.

### Representing Personality Traits as Conditionals (Richard Evans, 2011 paper)
Free PDF: https://philarchive.org/archive/EVARPT
Corrected on 2026-11-25 after reading the paper (7 pages; the planning chat's summary was partly wrong); re-read by Claude on 2026-12-14 for the targets note, which confirmed these notes:
- The Sims 3 gave each Sim up to 5 of 80 traits, applied three ways: an extra motive per trait with actions tagged as satisfying it, ad-hoc if-thens in code, and rules for social interactions (p2). Weaknesses: a heavy authoring burden per trait, a finite set, incompatibilities written by hand, no link to a Sim's history (p2–3).
- The problem (p3): actions were tagged at design time with the motives they "promise" to satisfy. When the promise broke (the action failed, or an unforeseen conflict), Sims repeated the failing sequence; and because motives were attached to action types rather than to action instances in context, they lost opportunism.
- The proposal: a trait is a declarative conditional from world state to emotion, and emotions are what motivate; some traits carry a dissipation rule (p3). Actions declare post-conditions that make the conditionals true (p3–4). Each conditional serves twice: the planner uses it to predict emotions, the simulator to update them (p4–5). Authoring drops from traits × actions to a short list of emotions; extra conditions make a trait more specific; incompatibility is derived rather than written (p5).
- Numeric traits (Universe, Sims 1 and 2) give quantitative rather than qualitative differences (p5–6). The second of his eight requirements: a trait's effect must be visible in one character's behaviour, not only in statistics (p1–2).
- "Post-conditions fix repeated failure" is not what the paper shows. Post-conditions loosen the coupling between actions and traits; opportunism comes from computing consequences for each action instance in its context (p6). Results are initial, with no numbers (p6).

To consider in EcoSim:
- Validation (corrects the earlier note): EcoSim's effects are also declared per action type at design time, the same shape as the broken promise. `Eat` claims "fed" even when the plant has gone. Preconditions rechecked at action start and the M2 failure memory are the real fix, not the post-conditions themselves.
- M2 executor: an action that keeps failing must not be re-chosen forever. Add a repeat discouragement or a failure memory, in line with Graham's discouragements.
- M5 resources (moved from the M2 targets task on 2026-12-14, when Enrique replaced the target's single Value with typed resource data): score each resource's value at runtime (this plant's nutrition now), not only the action type's.
- M2 and M3: one data source for how much a resource satisfies a need, used both to score candidates and to update the need, so the debugger can show predicted against actual.
- M4 genes: purely numeric genes show up only statistically. Consider a few qualitative behavioural genes (for example "fox seen: fear gain doubled") that are visible in one creature's behaviour and in the debugger.

### Automated Testing of Gameplay Features in Sea of Thieves (Robert Masella, Rare; GDC 2019)
Free video: https://gdcvault.com/play/1026366/Automated-Testing-of-Gameplay-Features (summary from Tommy Thompson's write-up, part 4)
- Built on Unreal's automation system: C++ unit tests plus integration tests on test maps, including AI behaviour tests (search the last known position after losing sight).
- Fast tests ran about every 20 minutes, heavy ones overnight.

To consider in EcoSim:
- M2 world tests: scenario tests on small test maps, such as "rabbit sees fox, flees, loses sight, resumes drinking", written with CQTest.
- Split fast and slow test sets in RunTests.bat once world tests exist (planner tests stay in the fast set).

### Debugging Across Time and Platforms: The Power of Determinism (Richard Kogelnig, Havok; AI and Games Conference 2025)
Video: https://www.youtube.com/watch?v=H3B_C0qV3ok (AI and Games Conference channel, published 2026-04-15; link found by Enrique 2026-11-25). The notes below come from the slides; the talk is not watched yet.
Read in full on 2026-11-24 from the slides Enrique supplied (133 pages, text extract; local copy in docs/sources/). Slide numbers are not printed, so points are given in talk order. Re-read on 2026-11-26 for the second M1 plan (definition, inputs, operation order, language pitfalls, floating-point summary): no corrections. Two details for the planner: "ensure input is in same order" (our tie-break depends on the order of the request's actions, so the caller must build that array in a fixed order), and padding in structs is unspecified, so a hash of a plan request or result is computed field by field, never over raw bytes.

- Opening story: some machines computed 42.0f where others got 23.0f for the same inputs. The cause was x87 80-bit extended precision on x86 release builds, rounding differently from 32-bit float.
- Time travel debugging exists (WinDbg TTD since late 2024, rr on Linux): record a run and step backwards. Limits: not on all platforms, about 60 fps down to 3, huge traces, and the bug must still reproduce while recording.
- Definition: "determinism is the absence of choice". Same inputs give the same observable outputs; intermediate steps may differ. It is not correctness: deterministically wrong is still deterministic. Test: are there choices you don't control, and can systems disagree about them?
- What it buys:
  - Verification: hash the end state and compare. Havok replaced 27 manual configuration tests with one platform plus an end-state hash.
  - Compression: the inputs are enough, so re-run instead of recording every step.
  - Snapshots: a frozen state plus inputs replays the same outcome, which is time travel. Customers send compressed snapshots and Havok reproduces them in a debug build on PC.
- Sources of non-determinism:
  - Inputs: frame-time-dependent behaviour (decouple simulation from frame time with fixed steps), true random generators, local time.
  - Hidden inputs: global state set from outside, such as the locale changing how numbers parse.
  - Operation order under multithreading: worker scheduling changes output order. Sort outputs or write to fixed output slots; build the task graph deterministically.
  - C++: implementation-defined (std::rand), unspecified (argument evaluation order, struct padding) and undefined behaviour.
  - Floating point: x87, fast-math (re-association and fused multiply-add), rounding mode and flush-to-zero flags set by other code, and sin, cos, pow and similar functions that IEEE 754 doesn't pin down, so they differ across platforms; Havok uses its own math library.
- Staying deterministic: any source, compiler or platform change can break it. Havok's DeterminismChecker runs in CI in a succinct mode (end-state hash plus a text trace of operation ids and payloads, about 10% overhead; diff the traces on a desync) and a detailed mode where a leader machine streams its trace to followers, which break into the debugger at the first value that differs.
- Other uses: replays, deterministic lockstep networking, rollback, stable build artefacts such as navmeshes.

Checked in the engine source (UnrealBuildTool, VCToolChain.cs): with default settings and BuildSettingsVersion V7 or later (our targets use V8), Editor and Program targets compile with /fp:precise, but Game targets compile with /fp:fast. So headless runs in UnrealEditor-Cmd and a packaged game do not use the same floating-point rules. A module can force FPSemantics = Precise in its Build.cs.

To consider in EcoSim:
- M7 reproducibility (the open question): for runs on one machine with one binary, the cross-platform floating-point section doesn't apply. What does apply: fixed timesteps with no frame time as input, a seeded RNG owned by the simulation, no local time or locale as inputs, agents updated in stable id order (never in TMap or TSet iteration order), and sorted outputs if work is ever spread over threads. AIController and CharacterMovement movement is not built for this. That points at reproducibility covering the simulation state plus movement through the reduced tier's path-following adapter (positions set along NavMesh paths at a fixed step), not the full tier. A recommendation to settle when the M7 design note is written.
- M7 regression tests: Havok's end-state hash idea. Run a headless scenario with a fixed seed, hash the final ecological state (populations, needs, genes), and compare against a stored hash; a change means behaviour changed. A cheap trace of agent id plus decision helps find where two runs split.
- M1 second plan: a test that plans the same request twice and asserts identical results, and possibly a hash of the result, since determinism of the planner is the base of everything above. Costs are summed as floats, so keep the order in which they are added fixed.
- M3 and M7: snapshot plus inputs as a replay is the same idea as Merrill's re-run on scrub; once the world state is plain structs, a saved state plus a seed can reproduce a bug report.
- Debugging tip: WinDbg time travel debugging for hard crashes, independent of all of the above.
- If Fab buyers ever want lockstep or cross-machine replays, the floating-point list becomes relevant (EcoPlanner would need FPSemantics = Precise and no reliance on platform sin, cos or pow). Not planned.

## Best Practices for Character Navigation (Ben Sunshine-Hill, Havok; GDC 2026; read 2026-11-25)
Slides with full speaker notes, 75 pages: https://aka.ms/bengdc26 (local copy in docs/sources/). Page numbers are PDF pages.
- Run a line-of-sight test before any A*. Small navmesh faces give visibly non-shortest paths (p11). Only data that changes A* belongs on navmesh faces; anything else goes in a separate grid or BVH (p15). A few navmesh buckets, each the lowest common denominator for its group of body sizes (p13).
- A* is slowest when it fails, because it explores everything reachable: check connected components first (caveats: one-way links count as two-way, and removing connections forces a rebuild) (p29–32).
- Multiplying the heuristic by a constant above 1 is a big speed win but can give visibly longer paths (p35). Iteration caps are not robust; distance-based cost limits are better. In development builds, search past the limit and report the paths it would have wrongly rejected (p36–37).
- Large "only if nothing else works" penalties blow up iteration counts. Use two phases: test reachability without the penalised faces, then allow them with little or no penalty (p38–39).
- Keep the corridor and re-run the funnel every frame; repath only when the character leaves the corridor (p41). Smoothing is best effort and needs a fallback (p42).
- Detect "stuck" when progress along the ideal direction stays below a target for n frames; the fallback is to shrink the radius step by step (p48–49).
- Force accumulation suits flocks only; context steering arbitrates better, and good avoidance resolves early (p50–53). Squads: one path for a leader proxy rather than RVO or ORCA (p56–58). Quadrupeds in open terrain can use a circular footprint and be treated like bipeds (p64).
- Time-slice pathfinding: a few frames of latency are fine, frame hitches are not (p72–73).

Checked in the UE 5.8 source: the engine already offers asynchronous path queries (`FindPathAsync`, NavigationSystem.h:668), a cost limit on a query with `ComputeCostLimitFromHeuristic` (NavigationSystemTypes.h), and a heuristic scale on the Recast navmesh (`ARecastNavMesh::HeuristicScale`, RecastNavMesh.h:984). No public connected-component (island) query was found in NavigationSystem's headers. Corrected on 2026-12-14: `UNavigationSystemV1::TestPathSync` with `EPathFindingMode::Hierarchical` tests reachability over the Recast NavMesh's clusters (`ARecastNavMesh::TestHierarchicalPath`, `dtNavMeshQuery::testClusterPath`), compiled in by default (`TargetRules.bCompileNavmeshClusterLinks`); it uses the default query filter and falls back to a full path test for any other. A search over clusters, not a label comparison; the targets note (notes/m2-targets.md, point 5) uses it.

To consider in EcoSim:
- M2 targets (confirms Nightingale): filter candidates by connected component, then rank by a cheap distance estimate. The island query may have to be our own.
- M2 locomotion interface (refines): IEcoLocomotion returns a stuck or failed status to the action; the adapter owns stuck detection, the radius fallback, repathing only on leaving the corridor, and time-sliced asynchronous queries with a cost limit, using the engine features above.
- M4 traits (refines Karlsson): a continuous body-size gene maps onto a few nav-agent size buckets, not one size per creature.
- M5 (new): territories, grass density and similar data stay out of nav areas, in the spatial grid.
- M6 fleeing (confirms Kogelnig): no large path penalties for foxes; a hard "avoid" is a filter first, then a fallback without it.

## GDC 2015 GOAP decks checked (2026-11-25)
Higley's (Shadow of Mordor) and Conway's (Tomb Raider) decks from archive.org, compared with the transcript-based notes above: no contradictions. Not in the slides themselves (they come from the talk audio): Conway's "2–3 weeks, 90% intact", Godfather as the source of motives, and the first-rock reaction. Details the notes missed:
- Higley: movement and head tracking are low-level systems outside the planner (p39–40), and sensors and target selection are planner-driving systems next to awareness (p43–44). Both back EcoSim's locomotion interface and its targets chosen outside the search. One action (GoToTarget) can satisfy both "at" and "near" (p7).
- Conway: plan candidates go into one A* "options pool" (p13), not separate searches. The closest object may not be best, because its requirements can need a longer plan (p14). The penalty on secondary targets is a multiplier tunable per goal, not an added cost (p15). Objects may advertise an effect that differs from what really happens (p10). Parents must not change requirements so that completion becomes impossible (p21). Abort also covers "a better target appeared" (p22). Success statistics are pooled per NPC type (p30). The debugger shows when each action started, why each finished, the status of actions not yet started (p38), why no better plan was taken while this one runs (p39), and the final state of the previous plan (p40).

To consider in EcoSim:
- M2 context costs: seed one search with one root per plan candidate instead of running one search per resource, and make the secondary-target penalty a per-goal multiplier.
- M2 executor: abort when a clearly better target appears, not only when the target becomes invalid.
- M3 decision history: action start times, why each completed action finished, the state of actions not yet started, and the final state of the previous plan.
- M7: success statistics pooled per species, next to the per-agent failure memory.

## CAPCOM Open Conference RE:2026 (2 October 2026), two talks
Summarised by the claude.ai planning chat from the Docswell decks, whose page text holds the full Japanese speaker script; the videos were not watched, so demos are only described. Claude Code checked every Hashimoto point below against the speaker script and spot-checked the Abe points (System 1 and 2, predicates, hard and soft constraints, entropy, the 10 m heatmap) on 2026-11-25. Slide numbers are the numbers printed on the slides; Docswell's page numbers run one higher. The decks are marked not downloadable, so there are no local copies. Lines marked [Claude] are planning-chat suggestions, not from the talks.

### Resident Evil Requiem: animation techniques that sync player and character to create fear and catharsis (Naoki Hashimoto, Capcom)
Slides: https://www.docswell.com/s/CAPCOM_RandD/5DM839-RE2026-EAST-4 · Video: https://www.youtube.com/watch?v=c5sYEaiPohE (segments worth watching, per the planning chat: slides 23–24 gaze debug view, 37 ragdoll deaths, 46 Oracle prototype, 52–53 reactions in gameplay)
- AdaptiveAwareness (slides 10–25): look-at driven by mental state × situation × character; what changes is the target, the turn speed and the hold time (13). Three layers: mental-state switching, per-target settings, pose limits per locomotion state. The pose limits are not new; the state-dependent relation to targets is (13).
- The team avoided the word "LookAt" on purpose: it frames the work as a pose tweak, and discussion stops at "it's looking, so it's fine" (14).
- Grace's states (15): calm (safe room), wary (outside, undetected), tense (in combat), near death; scared and panic are set by the level. Target categories have a fixed priority and each state filters which are watched; in combat, scenery points of interest are ignored (16). Each target has a category, a priority within it, a hold time and a turn speed; each character has per-state multipliers (scared: faster turns, shorter holds); angle and speed limits have a base with overrides for aim, walk, run and crouch.
- Gaze box: a camera-following region with a smaller sub-region limiting the next point, so the eyes never jump edge to edge; active while wary when idle or walking, off when running; lowest priority. Same system, different data: Leon calm and slow, Grace jittery. Future work: facial expression, and a better pose method than plain yaw and pitch (24).
- Physics-based Dead Actor Model (slides 26–37): existing death animations plus ragdoll, chosen by probability. The ragdoll follows the animation; velocity in the damage direction goes to the head and two spine joints and grows over time. When the centre of mass leaves the feet's support polygon, its side picks the pivot leg, which keeps following the animation while the other goes physical (32). Head shots give the other joints about 70% of the velocity (33). Follow strength drops by stages per body group: upper body to 0.2, then the free leg to 0.0, then full ragdoll (34). Animators set per clip, through events, whether it is eligible, the ragdoll start frame and a velocity multiplier.
- Oracle, damage-reaction selection (slides 38–53): matches the current pose against clip starts, and the desired displacement and direction against clip trajectories. One database per body part (Head, Body, Leg, Arm) replaced tags in one big database, and the end-pose key was dropped (46). Anti-repetition: a ban list with a timer, less-played clips first (47). The Motion Play Logger logs every played clip with its context and compares play counts with clips per cell to show where more are needed (48–50); it arrived late, so it helped little on Requiem (53). The debug view shows the top 3 candidate poses and a similarity ranking (52). Known weakness: investigating why a given reaction was chosen is hard (53).
- Closing (55–56): quality comes from polish per element or from quantity; quantity needs data on where to spend the effort.

### Neuro-symbolic AI for large 3D game development, the "Auto-play QA" talk (Kazuki Abe, Naohiro Nomura, Yudai Hirata, Capcom; Monster Hunter Stories 3)
Slides: https://www.docswell.com/s/CAPCOM_RandD/ZPR1YG-RE2026-WEST-3 · Video: https://www.youtube.com/watch?v=ZjUEaWQZfz0 (segments, per the planning chat: slides 34–35 state vector and behaviour tree, 42 navigation by image matching, 73–74 performance patrol)
- System 1 (slides 13–14, 33–36): perception reduced to a minimal state vector (screen-normalised coordinates, distance bands, HP percentage), turned into boolean or categorical predicates that a behaviour tree reads as conditions (33). Rules instead of reinforcement learning, because a balance change means editing one rule, not retraining (35).
- System 2 is an LLM layer, not a classic planner: a VLM plus RAG over strategy knowledge, on a scale of seconds, steering the reactive layer (44). The hard and soft constraints (58–59) and the decision-confidence entropy (63) apply to that LLM: hard constraints delete options, soft ones are appended to the system prompt, and entropy is measured over temperature sampling. None of it transfers to a deterministic planner.
- Performance agent (slides 68–76): mesh data gathered into a heatmap on a 10 m grid, navmesh nodes scored by rotating a camera at each (on the GPU), a patrol route biased to hotspots, FPS captured along it, and a web-based 3D heatmap viewer (an external tool, which our Unreal-only debug rule excludes).
- Operations (slides 83–86): a central CI service hands tasks to machines; a full test matrix plus hotspot tests built from recent bug tickets; views per audience; a daily summary.
- Not applicable: the YOLO and audio-spectrogram details, the turn-based combat knowledge base, the cutscene occlusion checks.

To consider in EcoSim:
- M3 plan explanation (refines): show the top 3 goal and target candidates with their scores and the margin between first and second; a small margin warns that the choice may flicker (Hashimoto, Oracle's top-3 view). Oracle's "hard to investigate why" weakness is the case for our explainability rule.
- M5 perception (confirms "the planner thinks in discrete facts"): perception results become facts through normalised bands such as ThreatNear and ThreatFar (Abe et al.). Each band costs one of the 64 facts. [Claude] Hysteresis at the band edges, which needs per-agent memory.
- M5 alertness (open question, see docs/open-questions.md): Hashimoto's mental states are derived from the situation, while the plan's M5 alertness levels (Shadow of Mordor) change and decay over time. [Claude] suggested deriving alertness and never storing it.
- M2 reactions (confirms only): System 1 and System 2 match the existing reaction-without-plan idea (Tomb Raider) and Côté's reactivity and deliberation chapter.
- M8 benchmark (new): a grid heatmap of frame cost and an automated camera route over the hotspots in a packaged build, logging FPS per cell (Abe et al.).
- M9 showcase, ideas for Samuel's animation work (not added scope): attention with species-tuned per-state multipliers, a scan area for grazing or wary prey, and idle look-around only in some states; kill deaths from existing death animations plus physical animation, with staged follow strength and a pivot chosen from the support feet; optional pose-search hit reactions with one database per body part and anti-repetition; animation variety by least-recently-played clips (Hashimoto). UE 5.8 has the Physical Animation component, the newer PhysicsControl plugin, the PoseSearch plugin, the LookAt anim node and Control Rig (checked in the engine folder, 2026-11-25).
- M7 recorder (mostly covered): the planner analytics task already counts action frequency and failed plans. The Motion Play Logger's plays-versus-variants comparison only applies to animations, so it belongs with the M9 ideas.
- [Claude] A skittishness gene scaling alertness thresholds and turn speed. It overlaps the M4 behavioural traits and the M7 "more alert with foxes present" scenario.
- Not adopted: least-recently-used targets on ties in M2 (float costs rarely tie, M1 already breaks ties deterministically, and M2 targets are deliberately sticky); decision entropy in M3 (LLM-specific); citing Abe's hard and soft constraints for M4 action sets (an LLM prompt technique; the action-set idea comes from Orkin); a pre-written M9 attention design note (design notes are written with Enrique before the task).


## Combining GOAP and MBTs to Create NPCs' Behaviors for Kingdom Come: Deliverance II (Matěj Marko, Warhorse; GDC 2025 Game AI Summit)
GDC Vault: https://gdcvault.com/play/1035576/Game-AI-Summit-Combining-GOAP. Watched by Enrique on 2026-11-30; Claude checked only the public abstract (no slides or transcript available locally).

From the abstract:
- Designers want to describe the result, not the steps, so the two layers split that way: Modular Behavior Trees (MBTs) say which state the NPC should be in and trigger the change of state; that desired state becomes the GOAP goal, and the planner finds the actions from the current state to it.
- How each NPC's state is represented is a topic of the talk.

What stood out to Enrique:
- It is GOAP applied to KCD2's needs; the behaviour trees were the less clear part (the abstract confirms they define the desired state, i.e. choose the goal).
- Every action costs 1.

Notes:
- Cost 1 for every action is the same choice as Shadow of Mordor ("path distance is a set cost per action", Higley): the planner returns the shortest plan, the plain fact-count heuristic is exact enough, and every preference lives in the goal layer. EcoSim differs on purpose: M2's distance-based costs let the cheapest target win, which is why the heuristic is scaled by the cheapest cost per effect.

To consider in EcoSim:
- Architecture comparison for the docs and the portfolio: KCD2 chooses goals with designer-authored trees (control for a story game), EcoSim chooses them from needs and utility (emergence). Same split between "what" and "how".
- M5 or M9: a designer override that forces a goal (a desired state) on a creature, above utility selection, for scripted moments in a showcase. A small extension point, not a second goal system.

## Automated AI Testing: Simple tests will save you time (Malte Skarupke, Game AI Pro Online Edition 2021, ch. 1)
Free PDF: http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf
Read by Claude (2026-11-15, re-read 2026-11-26 and 2026-11-27) and Enrique (2026-11-27).

What stood out to Enrique:
- Timed tests of AI in game scenarios (functional tests): wait until something becomes true, with a time-out.
- The test logic running alongside the game loop, so a test can be written as sequential code across many frames.
- Two agents make AI easy to test. Some behaviour is specific to the player, so some tests need a player (the chapter's answer is below).

Claude's notes, checked against the text:
- Two dimensions: easy or hard to write, and specific or vague about what broke. "Ten against five, the ten win" is easy but vague; a perception test (see through open ground, not through a wall, then through glass, then from a vehicle) tells you what broke. Make it dynamic: one walks behind a wall, the other stops seeing it, then investigates.
- Unit tests run in about 0 ms; over 10 ms, rewrite or delete. Writing and running a test should be faster than checking by hand.
- Most AI bugs reproduce with two characters, as most concurrency bugs with two threads (Lu 2008) and most distributed bugs with two or three machines (Yuan 2014).
- The framework is built on one function, WaitForOneFrame; WaitUntil(condition, message, time-out) is built on it. He uses a fiber, which runs on the game thread and yields once per frame. A thread also works, but it takes turns with the main thread through two semaphores and everything else sleeps while it runs, so the test never runs concurrently with the game: "nothing else is running".
- Time-outs are upper bounds ("becomes true within X seconds"), since exact timing varies by a few frames; tests then finish as soon as the condition holds.
- Pattern: one controlled character with a custom behaviour tree written for the test (waits for a global event, walks to a spot) and one normal character under test, so only one side's behaviour varies.
- The player question: their AI uses faction only to tell the player from other AI, so setting the controlled character's faction to PLAYER_FACTION gets player-specific behaviour (investigate) without a real player. A test can also ask for a real player character or ghost mode in its preconditions.
- Setup lives in content: a test level with the characters and a wall; preconditions name the level, camera and player or ghost mode. Unloading the level cleans up; state created in code needs RAII cleanup, because a test can stop at any point.
- Debugging: pause (stop calling the test; the time-out pauses, the game keeps running), cancel (an interrupted result checked after every wait, through a macro), restart and repeat to reproduce rare problems.
- Write tests only to iterate on a feature or to reproduce a bug; avoid slow catch-all tests ("spawn every vehicle"), which turn into maintenance; leave things that are hard to test (four-character squads) alone for now.
- Correction to Enrique's second point: the test does not run in parallel with the game thread. It runs in turns with it (a fiber, or a thread that alternates through semaphores), which is what makes it safe to read and change game state.

Checked in UE 5.8: CQTest's FTestCommandBuilder has Do, Then, Until(Query, Timeout) and StartWhen(Query, Timeout) (Engine/Source/Developer/CQTest/Public/Commands/TestCommandBuilder.h), the equivalent of WaitUntil with a time-out, run frame by frame by the automation framework. Unreal's Functional Testing framework (AFunctionalTest actors placed in test maps, Engine/Source/Developer/FunctionalTesting) is the content-first alternative.

To consider in EcoSim:
- M1 finishing plan: the benchmark is slow by design, so it lives under its own test prefix (EcoSim.Benchmark) outside RunTests.bat's default filter; each audit-bug regression test is specific and named after its bug.
- M2 graybox scenario tests (CQTest, already planned): two creatures on a small test map, one scripted (a fox that walks a fixed route, a resource that appears on a signal) and one normal under test; conditions with time-outs as upper bounds ("the rabbit drinks within 20 seconds"); creatures and resources spawned through RAII-style setup or placed in the map. Start with specific perception-style tests (a rabbit notices water in range, not behind a blocker) before scenario tests.
- M2: the player question maps onto EcoSim's threats. If creature logic only asks "is this a threat?" through threat tags (M4 relations), a test can tag a scripted creature as the threat instead of spawning a player; the player becomes one more tagged threat later.
- M2: choose between CQTest scenario tests and Functional Testing maps in the graybox task's design note; CQTest keeps tests in code next to the others, Functional Testing keeps setup in content as Skarupke prefers. (Settled 2026-12-24: our own test world, notes/m2-graybox.md, Question 4.)
- M3: pause, restart and repeat for scenario tests from the debug tools, to reproduce rare problems.

## Acting, Planning, and Learning (Malik Ghallab, Dana Nau, Paolo Traverso; Cambridge University Press, 2025)

Free preprint for personal use only (https://projects.laas.fr/planning/); local copy in docs/sources/. Found on a slide of Jacopin's AI Planning Analytics talk. Read by Claude on 2026-12-03: sections 1.1-1.2, 2.2.3, 2.6, 3.3, 3.5, 24.2-24.3. Not read by Enrique yet.

- Planning is open-loop search over predicted states; acting is a closed loop over observed states. "Replanning is normal and should be embedded in the design of an actor"; planning "sheds light on the road ahead, but does not lay an iron rail all the way to the goal" (1.1.3-1.1.4).
- Descriptive models (preconditions and effects, used to plan) and operational models (how to perform the action, and how to respond to exogenous events, used to act) are different things and should stay separate (1.2). That is EcoSim's split between `FEcoPlanAction` and the executing `FEcoAction`.
- Backward search (3.3, Definition 3.8, p51): an action is relevant to a goal if it makes at least one goal literal true, makes no goal literal false, and needs nothing false that the goal needs true and the action does not change. The regressed goal is the preconditions plus the goal literals the action does not achieve (Eq. 3.15). Footnote 7: implementations that skip the two consistency checks misclassify actions as relevant. Heuristics estimate the cost from the current state to the regressed goal. A stronger cycle check prunes a regressed goal that is a superset of one already seen.
- Acting procedures (2.6): Run-Lookahead replans before every action, which catches new opportunities but costs a plan per step; Run-Lazy-Lookahead replans only when a plan simulator says the rest of the plan will fail, which is cheaper but misses opportunities. Reactive-Execution keeps the plan and executes the shortest suffix that still reaches the goal from the observed state.
- Plan repair (2.6.4, 3.5): Incremental-Repair keeps the largest suffix of the old plan and plans only up to its regressed goal. Repair is about stability as well as speed: commitments to other actors, resources already acquired, and not confusing people watching with radical changes after trivial problems.
- Monitoring a sequential plan (24.2.2, Progress-Plan): goal regression gives an intermediate goal before each action; at every step, find the action closest to the goal whose intermediate goal holds now and perform it. The actor skips actions whose effects already hold and repeats one whose effect did not happen (Planex's triangle tables). Monitoring rules add conditions a plan cannot deduce, such as "the battery is below a threshold, so at most this much time remains".
- Goal reasoning (24.3) is monitoring one level up: check that goals stay feasible and relevant and pick alternatives; "motivated" actors select goals from internal value functions, which is what EcoSim's needs and utility do.

Checked against EcoSim (2026-12-03): the M2 search follows Definition 3.8 and Eq. 3.15 exactly. Restriction 1 is `bMakesANeededFactWrong`; restriction 2 is the contradiction check on the child (which also catches an action whose own preconditions conflict); the child masks are Eq. 3.15; the heuristic counts facts wrong in the current state, as the book suggests.

To consider in EcoSim:
- M2 executor and safety: the search already computes the intermediate goals. The nodes on the plan's path hold each step's needed-true and needed-false masks, so `FEcoPlanResult` could return them, and the executor could check them each step as in Progress-Plan: skip actions whose effects already hold, repeat or fail when a step's goal is lost, and replan when no intermediate goal holds. This is cheap (two masks per step) and gives F.E.A.R.'s "recheck before each action" a precise meaning.
- M2 replanning triggers: Lazy-Lookahead (replan when the rest of the plan stops holding) is the default; the opportunities it misses are covered by Conway's "abort when a clearly better target appears" and the periodic goal re-evaluation, not by replanning every step.
- M2 goal monitoring: Ghallab's monitoring rules match the needs' closed-form time to a threshold (m2-needs.md); a running plan can carry a rule such as "Thirst reaches the critical band in 40 s".
- Plan repair: not needed while plans are 1-5 actions and a plan costs about 1 µs; stability comes from goal and target hysteresis instead. Revisit if believability suffers from plans changing after trivial problems.
- M8 performance: subsumption pruning (a node needing a superset of the facts of a cheaper node at the same or lower depth is dominated) could cut nodes; measure first.

## AI Planning Analytics: From F.E.A.R. (2005) to Assassin's Creed Shadows (2025) (Éric Jacopin; AI and Games Conference 2025)

Watched by Enrique on 2026-12-03, who supplied the auto-generated transcript; the slides are not available. Names below that the transcript garbles are marked "(transcript)". Read by Claude from the transcript.

What stood out to Enrique: a general survey of GOAP and HTN use across games with analytics, nothing directly applicable.

- Sliding-window load (Shadow of Mordor): count the NPCs that call the planner within a sliding window (100 ms to 2 s). The feared limit of 50 calls was only reached in windows of about 2 s.
- Planning fails most of the time in shipped games (many failed requests over a 48-minute Assassin's Creed Shadows session), and players do not notice. A failed plan is normal, not an error.
- Variety: 15 plans for "target unreachable" and 86 ways to "hurt the player" in one 48-minute session. The number of distinct plans per goal measures how much control designers hand to the planner. Plans per goal and goals per game fall off very regularly (log scale).
- Plan stability: the longer the plan, the longer until the same plan is needed again (a 5-action plan returns after about 1,000 s). Many plans are a single action; HTN games show peaks at longer lengths because designers do not want a method to fail at once.
- Lifespan is not an argument against planners: NPCs live a couple of minutes on average, plans recur over tens of minutes. Choosing a planner is a software engineering decision.
- Frame rate: some frame drops correlate with heavy planner calls (Shadow of Mordor and another game); others do not.
- Goal frequencies fit Weibull distributions closely; Jacopin suggests designing levels from target distributions of goals, and measuring "planning entropy" to detect surprises. Research directions, not practice.
- Wrong preconditions or effects break the "drop in a new action and it just works" promise: the action set has to be designed as a whole.
- Immortals Fenyx Rising (transcript: "Immortals Phoenix Rising") prepared dialogue for plan steps far too early.
- Plans in games are almost never partially ordered.
- Pointers: the F.E.A.R. SDK and Orkin's paper; Dana Nau's GTPyhop (Jacopin ported it to C++ and Rust); Ghallab, Nau and Traverso's Acting, Planning, and Learning (in docs/sources/); a 30-year-old HTN book (the slide shows Qiang Yang's Intelligent Planning); Bram Ridder for planners (transcript: "Bram"; at Rebellion for his GDC 2021 talk on a planner that tests a game, at Kythera since), see docs/reading-map.md M7; an Unreal HTN graph editor built on behaviour trees, used in Eternal Strands.

To consider in EcoSim (suggestions; raise each in that task's design note):
- M2 goal selection and executor: NoPlan is an expected outcome. Goal selection falls back to the next goal, and a goal that keeps failing gets a discouragement (Graham) instead of being retried every evaluation.
- M2 executor: bind targets and prepare animations or sounds when an action starts, never for later steps (Immortals' early dialogue). This confirms the existing rule that the executor binds a target when the action starts. Changed on 2026-12-21 (planning-chat audit of M2.5.1, Question 3): EcoSim departs from this for targets, which are bound when the plan is made (Higley's Target X), so a move and the use after it read one target and the search can cost them; the rule stays for animations and sounds.
- M3 debugger and M7 recorder: count planner calls per sliding window, NoPlan rate per goal, distinct plans per goal, and plan length. These are cheap metrics that show load, failure and variety per species.
- M8 benchmark: report planner calls per sliding window next to frame time, so a spike in planning can be seen against a frame drop.
- M4 validation: Jacopin's "think the action set globally" supports using the planner as a checker (every goal reachable from typical start facts).

Pointers checked on 2026-12-03 (by a research agent; abstracts and pages, nothing watched): Ridder's GDC 2021 talk and AIIDE 2021 keynote, GTPyhop and Maisak's HTN plugin went into the reading map (M7, M3). Epic's experimental HTNPlanner plugin ships a Gameplay Debugger category, added to M2. Not added: Qiang Yang's Intelligent Planning (paywalled, little to offer for 1-5 action plans); Jacopin's GTRusthop and Brutal-Classical-Planner repositories (comparison only); the F.E.A.R. SDK (only unofficial mirrors with no licence; study only, never copy code from it).

## Executor chapters read by Claude (2026-12-03), ahead of Enrique's offline reading

### Separation of Concerns Architecture for AI and Animation (Bobby Anguelov, Game AI Pro 2, ch. 12)
Read by Enrique (reported 2026-12-10). What stood out: keep the animation system apart from the AI layer; the AI sends only the information animation needs, and animation runs its own state transitions whatever plan action triggered them. Claude's notes below.
- Reusing the gameplay state machine to drive animation couples code to animation data and hides a third state machine: the animation driver between the two (12.3-12.4).
- Move the translation of gameplay values (m/s, degrees) into animation parameters into the animgraph (in Unreal, the animation Blueprint), so animators can change graphs without code changes (12.5).
- An actuation layer sits between decision and animation (sense, decide, actuate): animation behaviours with start, execute and stop stages (plus postprocess); stop always cleans up and returns the graph to a neutral state (12.6).
- Gameplay issues fire-and-forget orders (a move order with target, speed, end orientation) and gets a handle back to poll completion or failure and why. Behaviour lifetime is independent of the gameplay state that ordered it (shared ownership) (12.6-12.7).
- The controller schedules behaviours on tracks (one full-body, several layered). A new order of the same type merges into the running behaviour (move to A becomes move to B); a different type terminates the old one through its stop stage, allowing cross-fades. Merging hides oscillation bugs, so detect order spam (12.7).

### A Control-Based Architecture for Animal Behavior (Michael Ramsey, Game AI Pro, ch. 44)
- Purposeful behaviour must stay believable when the world changes under it (World of Zoo's players rearranging enclosures); Romeo finds a way round the wall instead of pressing against it (44.1).
- Negative feedback control: perceive, compare with a reference, act on the error, continuously; a gain scales the response (44.2-44.3). Higher-order controllers set the references of lower ones (intelligent cruise control) (44.4).
- Hediger's flight zone: an animal flees only once a predator is within a distance, to restore its space; defence is continuous spatial assessment (44.5).
- Controllers for animals work on spatial semantics (food, obstacles, other creatures) and carry a priority; the gosling hands control to whichever of its controllers (stay near mother, food, flee, explore) is most urgent, with explore always active at low priority (44.6-44.7).

### Reactivity and Deliberation in Decision-Making Systems (Carle Côté, Game AI Pro, ch. 11)
Read by Enrique (reported 2026-12-03); Claude's notes below, Enrique's takeaways to add.
- Reactivity answers interruptions quickly; deliberation picks the action that can be sustained longest. A new deliberate decision is needed when the current action or plan completes, or the context invalidates it (11.3.1).
- Raw perception toggling (losing sight of a threat behind cover) makes behaviour oscillate; filter it into a logical state with hysteresis (11.3.1).
- Mixing reactions into the deliberation model multiplies transitions; keep separate reactivity and deliberation modules with an action selector that can interrupt the deliberate action (11.3.2-11.3.3). Involuntary reactions outrank cognitive ones; cognitive reactions depend on danger awareness (11.4.1).
- A three-layer hybrid: deliberating (manages tasks), sequencing (action selector), controlling (a pool of actions, each reactive in its own execution) (11.4.3).

To consider in EcoSim:
- M2 executor: the three layers map onto goal selection and the planner, the executor and plan cursor, and the actions; End(Aborted) is what lets a later reaction module interrupt cleanly (Côté). Actions poll order handles and never drive animation (Anguelov). Actions correct continuously in Tick and fail only when they cannot (Ramsey).
- M2 locomotion: IEcoLocomotion as orders plus handles; a new move order of the same type updates the running one; the adapter's stop stage always cleans up; order-spam detection in the debug view (Anguelov).
- M5 perception and threats: filter perception into logical facts with hysteresis (Côté); flight zones as distance bands (Ramsey, Hediger); reactions as their own module above the executor, involuntary before cognitive (Côté).

## Powering Up Behaviour Trees in Subnautica 2 (Antonio Muñoz Gallego, Unknown Worlds; AI and Games Conference 2025)

Transcript supplied by Enrique on 2026-12-03 (auto-generated; slides not seen). Read by Claude from the transcript.

- Creative goals set against Subnautica 1's feedback: fuzziness (creatures were too predictable), reactivity (robotic, no reaction to a bigger predator) and designer friendliness (designers depended on programmers with state machines).
- Behaviour trees kept for their readability and workflow; their weaknesses: a fixed top-to-bottom, left-to-right priority, binary decisions, the first valid branch always wins, tree duplication, and evaluation merged with execution.
- A utility selector node scores every child action (decision factors normalised to 0-1 and multiplied, so a 0 vetoes the action; they multiply rather than average because their game is "more binary"), then picks by highest score or weighted random, chosen per selector. Dual utility (Dill) gives designers ranks: higher-rank buckets are checked first (defend before breed or expand). Designers only trusted the system once ranks gave them control.
- One main tree per creature holds the decision making (ranks as columns, decision factors as decorators); each action is a sub-behaviour tree where the gameplay executes. An action that should always be available uses a constant utility factor.
- Example: the Halfmoon flees, wanders or is curious; weighted random makes some curious and others flee, its temper attribute tilts the choice, and a higher-rank flee takes over when the player is very close. The same creature and tree give different experiences.
- A utility service re-runs the same scoring every few milliseconds while an action executes and interrupts it when a more useful action appears (evaluation decoupled from execution). That made creatures flicker; the fix was two factors: a run time (utility held at 1 for some seconds after starting, a commitment) and a cooldown (utility held at 0 for some seconds after executing).
- Decision factors read generic data: attributes (hunger, health, temper, stamina) and per-creature archetype data that changes how an attribute affects behaviour; a target factor fed by perception with awareness, attack policy, filters on distance and bulk (flee only from larger creatures).
- The AI debugger shows every action's rank, score and each factor's output, coloured: red for zero utility, green for the selected action, orange for scored but not selected.
- Execution goes through the Gameplay Ability System, chosen for multiplayer replication and as a common language across departments; behaviour-tree tasks and services wrap abilities and effects. A bite reduces the creature's stamina, which makes another bite less likely. Replicated gameplay tags ("aggressive") drive the animation state machine on clients, so animators keep control of it; sometimes a sound is cheaper feedback than an animation.
- Takeaways: classic techniques are still powerful, extend the engine's own features, and listen to your game and your team (their designers' skills shaped the decisions).

To consider in EcoSim:
- M2 executor (confirms): decisions decoupled from execution, re-scoring while an action runs, and interrupting it when a clearly better goal appears; our inertia multiplier answers the flicker they hit.
- M2 debug view: colour each goal line by state, as their debugger does: green for the current goal, red for a score of 0, orange for scored but not chosen.
- M4 traits: attributes from per-species data modulating decision factors (their temper) fit traits scaling need curves or goal weights.
- M2 locomotion and animation: drive the animation Blueprint from state (tags or parameters) rather than playing montages from actions, so animators keep the state machine (matches Anguelov).
- M6 selection revisit: their per-selector choice between highest score and weighted random, plus ranks, is Dill's dual utility in an Unreal production; a "minimum commitment" (their run time) and a cooldown after success are alternatives to our inertia and discouragement if creatures still flicker.
- Not adopted: the Gameplay Ability System as the execution layer. Its main draw is multiplayer replication, which EcoSim does not target in version 1, and it would add a dependency and a second action model next to the planner's. Revisit only if multiplayer becomes a goal.

## Pixel art plant in 3D (brians.studio, Instagram reel; seen 2027-01-01)

Reel: https://www.instagram.com/reel/DhoNwJpunTM/

The look Enrique would like for the showcase world. A visual reference, not applied yet.

- A pixel art plant in a 3D view that can be seen from any side, with big square pixels, few colours and a soft shadow on the ground.
- It is not a 3D model: it is a 2D sprite with 32 directions, made with spritestar.app, and the picture changes as the camera turns. Its timeline has 16 frames, so 512 pictures for one plant.

To consider in EcoSim:
- Gate and M9: take the look, not the method, for the animals (docs/open-questions.md, the showcase's art style).

## Pixel art scenes in 3D (shanef3d, Instagram reels of December 2026; seen 2027-01-01)

Reels: https://www.instagram.com/shanef3d/reels/ (the style is that of the latest ones, 3 to 24 December 2026; the older ones are smooth 3D, not pixel art)
- Mushroom forest with a boat: https://www.instagram.com/shanef3d/reel/DgihuBrONOc/
- Glowing waterfall: https://www.instagram.com/shanef3d/reel/Dg0b7vPOhi2/
- Frog on a skull: https://www.instagram.com/shanef3d/reel/Dg_MBh6OI5w/
- Tree and bell over water: https://www.instagram.com/shanef3d/reel/Dgp-Wi6OY8k/

With the plant above, the look Enrique would like for the showcase world. Inspiration only, not applied yet: none of its scenes or characters are copied.

- Dark scenes in big pixels with few colours per surface. Most of the picture is almost black, and a few glowing things (mushrooms, water, a plant, a doorway) draw the eye. Small, simple, light-coloured characters stand out against it.
- Reflections in the water and small drifting lights are drawn in the same big pixels as the rest.
- The captions of four of them say "made with threejs and real-time gaussian splat": a real 3D scene drawn as pixel art in real time, not sprites. In the three checked at several moments, the camera barely moves.

To consider in EcoSim:
- Gate and M9: it supports Option 1 (docs/open-questions.md, the showcase's art style). Take the big pixels, the few colours and the strong light against dark, from ordinary low-poly models; Gaussian splats are not needed.
- Gate and M9: a savanna in daylight has none of that darkness, so try dusk or night next to daylight in the first test. Many glowing lights also cost performance.
