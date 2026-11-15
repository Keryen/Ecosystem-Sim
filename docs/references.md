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

- Execution FSM with three states: GoTo, Animate, UseSmartObject.
- About 70 goals with context-dependent priority functions; 120 actions; designers assign actions per character type.
- Plan safety: validate on a copy of world state; per-goal ReplanRequired; recheck preconditions at action activation.
- Plans usually 1–2 actions long.
- Rats replanning far from the player wasted CPU (found by Jacopin; his chapter is Game AI Pro 360: Architecture, ch. 20). Motivates M8.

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
- GOAP course (baseline, Unity): Penny de Byl, Goal-Oriented Action Planning (Udemy). Final solution audited in docs/m0-audit.md; lectures 20 and 32 above.
- Unreal Mass intro: https://dev.epicgames.com/community/learning/tutorials/JXMl/unreal-engine-your-first-60-minutes-with-mass
- Red Blob Games A*: https://www.redblobgames.com/pathfinding/a-star/introduction.html
- Game AI Pro chapters: docs/reading-map.md

## GOAP: Ten Years of AI Programming (GDC 2015: Higley, Conway, Jacopin)

Shadow of Mordor (Peter Higley):
- Fixed-priority goals with IsValid checks; regressive A* from the goal's desired world state to the current state; heuristic = unsatisfied variables.
- Planning cost scales with the number of world state variables: about 40 mutually exclusive booleans folded into one enum, about 10 variables in total.
- Keep plans short by moving logic out of the planner: low-level (weapon sheathing as animation transitions), mid-level "planner-driving" systems (awareness levels swap goal lists), high-level systems (investigation system assigns roles; the planner only reacts to its role).
- They never throttled the planner directly; throttling the systems that trigger replans was enough.

Tomb Raider (Chris Conway):
- GOAP library written in 2–3 weeks and still about 90% intact years later; the real work is goals and actions.
- Situational costs (distance-based GoTo cost makes melee vs ranged emerge).
- Sims-style motives (hunger, fear) gate goals; actions change motives.
- One plan candidate per usable object or target; the cheapest wins. Objects can inject their own requirements.
- Parent actions or goals monitor child actions: finish early, change requirements, cancel.
- Open-ended actions report a remaining cost so replanning can still switch.
- Success statistics per action tune costs over time.
- Debugger answers: what is it doing, why not something else, and why did it do X earlier (timestamped history).

Analytics (Eric Jacopin):
- Plans are 1–2 actions, rarely 3.
- Shadow of Mordor had up to 150 concurrently planning NPCs; bursts reached a 50-planner limit within 0.4 s windows.
- 80/20: a handful of actions account for most plans; optimise those.
- Q&A: planning frequency by relevance (on screen plans more often); distance-ordered event handling so the closest NPC reacts first.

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

Also noted: Tomb Raider and Deus Ex: Human Revolution moved to forward search, "which seems easier to debug". We keep regressive search; the M3 debugger has to pay for that.

To apply in EcoSim:
- M1 world state: one uint64 bitset; equality and hash are integer operations; a closed set of visited states in the search.
- M1 registry: already the sharing pattern; FEcoFactId as int32 is fine at 64 facts, shrink only if memory ever matters.
- M1 types: FEcoActionDef with positive preconditions and effects only for now; negative effects (Drink makes Thirsty false) come up when needs arrive in M2 and are decided then, with Mordor's enum facts as the alternative.
- M1 plan result and search nodes: inline allocators sized for short plans (TInlineAllocator<8>) instead of heap-growing arrays.
- M1 benchmark task: measure in microseconds with FPlatformTime, repeat runs, report 4 significant digits; keep the measurement code behind a macro. Add a scaling test (many actions sharing the same effect) and a competition test (many equal-cost plans) next to the 20/50/100-action benchmark.
- M3: the debugger must show the regressive chain, since we do not get forward search's easier debugging.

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
- M2 context costs: rank plan candidates with a cheap distance estimate. A real path query per candidate can flood fill.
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
