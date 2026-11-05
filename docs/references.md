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
