# Reference usage log

Where each reference has actually been applied: code, decisions, design notes and implementation plans. Ideas only written into future tasks in docs/plan.md are not logged until the task uses them. Newest first.

Columns: date · where it was applied · reference · what was used · checked against the source (and when) · read by.

## M2 One creature lives

| Date | Applied in | Reference | What was used | Checked | Read by |
|---|---|---|---|---|---|
| 2026-12-03 | Design note m2-needs.md (urgency curve) | Graham, An Introduction to Utility Theory (Game AI Pro, ch. 9) | Normalised 0-1 scores (9.2.1); a response curve converts a game value into utility (9.5); hand-tuned piecewise-linear curves so designers can ignore a need until a threshold, as The Sims did for hunger (9.5.4) | Yes, sections 9.2 and 9.5 re-read by Claude, 2026-12-03 | Enrique, Claude |
| 2026-12-03 | Design note m2-needs.md (urgency curve) | Lewis, Choosing Effective Utility-Based Considerations (Game AI Pro 3, ch. 13) | Inputs normalised to [0, 1] with bookends, then remapped by a data-driven response curve to a [0, 1] score (13.1); most curves in Heart of Thorns were standard presets (13.5), which matches shared `UCurveFloat` assets | Yes, sections 13.1 and 13.5 re-read by Claude, 2026-12-03 | Enrique, Claude |
| 2026-12-03 | Check of code: EcoPlanSearch.cpp relevance, consistency and child masks (M2 action contract) | Ghallab, Nau and Traverso, Acting, Planning, and Learning | Definition 3.8 (relevant and consistent actions) and Eq. 3.15 (regressed goal) for backward search with negative literals: the committed search matches; no change needed | Yes, section 3.3 read, 2026-12-03 | Claude |
| 2026-12-03 | Design note m2-needs.md | Graham, Efficient, Event-Based Simulations (Game AI Pro Online Edition 2021, ch. 2) | Needs evaluated on demand from a stored value instead of updated every frame (p1); time to a threshold in closed form, as an event queue needs (p3-6); time-slicing spreads cost but does not reduce it (p2). The queue itself is deferred | Yes, full chapter, 2026-12-03 | Claude |
| 2026-12-02 | Code: EcoWorldCheck.h, EcoPlanSearch.cpp; design note m2-action-contract.md | Orkin, Three States and a Plan (GDC 2006) | Procedural preconditions evaluated on demand, only for actions the search considers, as `IEcoWorldCheck` (p11-13) | Yes, p11-13 re-read, 2026-12-01 | Enrique, Claude |
| 2026-12-01 | Code: EcoActionDef.h, EcoPlanSearch.cpp, EcoFactRegistry; design note m2-action-contract.md | Orkin, Three States and a Plan (GDC 2006) | World-state properties with assigned values (p11) as the model for exclusive groups: setting one member makes the others false | Yes, p11-13 re-read, 2026-12-01 | Enrique, Claude |
| 2026-12-01 | Code: EcoActionDef.h, EcoPlanSearch.cpp; design note m2-action-contract.md | Jacopin, Optimizing Practical Planning for Game AI | Negative literals in preconditions and effects (p121-122): false preconditions and false effects as separate bit masks | Yes, p121-122 re-read, 2026-12-01 | Enrique, Claude |
| 2026-12-01 | Design note m2-action-contract.md; decisions.md: exclusive groups | Higley, Conway and Jacopin, GOAP: Ten Years Old and No Fear! (GDC 2015) | Shadow of Mordor folded about 40 exclusive booleans into one enum: the problem exclusive groups answer, solved here with false effects instead of a second fact type | Transcript and deck, 2026-11-25 | Enrique, Claude |

## M1 Planner core

| Date | Applied in | Reference | What was used | Checked | Read by |
|---|---|---|---|---|---|
| 2026-11-27 | Code: EcoPlanBenchmarkTests.cpp, EcoPlanTypes.h (M1 finishing plan 2.3, 2.5) | Jacopin, Optimizing Practical Planning for Game AI | Benchmark method: microseconds, repeated runs, 4 significant digits, scaling and competition cases, measurement code kept out of the planner; a fixed-size inline array for plans | Yes, full chapter re-read, 2026-11-26 | Enrique, Claude |
| 2026-11-27 | Code: EcoPlanSearchTests.cpp, EcoPlanSearch.h (M1 finishing plan 2.2) | Kogelnig, Debugging Across Time and Platforms (AI and Games 2025) | Same request twice gives an identical result; costs summed in a fixed order; the result depends on the order of the request's actions, documented on Plan | Yes, slides re-read, 2026-11-26 | Claude (Enrique watching the talk) |
| 2026-11-27 | Code: EcoPlanTrace.h (M1 finishing plan 2.4) | Vehkala and Merrill, Out of Sight, Out of Mind (GDC 2014) | Trace entries hold ids into static data (action index, fact mask), never strings | Yes, Merrill's part re-read, 2026-11-26 | Claude |
| 2026-11-27 | Code: EcoPlanTrace.h, EcoPlanTypes.h (M1 finishing plan 2.3, 2.4) | HTN Planner (urosidoki, GitHub) | Caller-owned trace object that captures the search without changing it; caller-owned scratch memory with usage reported per call and a chosen overflow policy (grow) | README re-read, 2026-11-26 | Claude |
| 2026-11-27 | Tests: regressions, benchmark prefix (M1 finishing plan 2.1, 2.5) | Skarupke, Automated AI Testing | One specific test per audit bug, named after it; slow benchmarks kept outside the fast suite | Yes, re-read 2026-11-27 | Enrique, Claude |
| 2026-11-26 | Code: EcoPlanSearch.cpp (M1 Task 4) | Sturtevant, Introduction to Search for Games | Nodes hold a parent index and an action index, not copies of states; buffers reserved up front | Yes, full chapter re-read, 2026-11-26 | Enrique, Claude |
| 2026-11-26 | Code: EcoPlanSearch.cpp (M1 Task 4) | Red Blob Games, Introduction to A* | Priority-queue open list, goal test on pop, re-push on a cheaper path with a best-cost map instead of a closed list | Yes, web page re-read, 2026-11-26 | Enrique, Claude |
| 2026-11-26 | Code: EcoPlanSearch.cpp (M1 Task 4) | Orkin, Three States and a Plan (GDC 2006) | A* over world states with actions as edges and a cost per action, effects matched to unsatisfied facts | Yes, planner section re-read, 2026-11-26 | Enrique, Claude |
| 2026-11-26 | Code: EcoPlanSearch.cpp (M1 Task 4) | Jacopin, Optimizing Practical Planning for Game AI | States as bit masks with set operations as bitwise operations; a record of visited states; search backwards from the goal (p117) | Yes, full chapter re-read, 2026-11-26 | Enrique, Claude |
| 2026-11-26 | Code: EcoPlanSearch.cpp (M1 Task 4) | Higley, Conway and Jacopin, GOAP: Ten Years Old and No Fear! (GDC 2015) | Regressive A* with the heuristic as the count of unsatisfied facts (Higley) | Transcript and deck, 2026-11-25 | Enrique, Claude |
| 2026-11-26 | decisions.md: regressive A* source note | Jacopin, Optimizing Practical Planning for Game AI | Written statement that GOAP applies actions backwardly from the goal (p117) | Yes, full chapter re-read, 2026-11-26 | Claude |
| 2026-11-25 | M1 plan, Task 4 notes | Sturtevant, Introduction to Search for Games | Search as state + valid operators + apply; store the action chain, not copies of states; avoid allocations during search | Yes, full chapter, 2026-11-25; re-read 2026-11-26 | Enrique, Claude |
| 2026-11-25 | M1 plan, Task 4 notes | Red Blob Games, Introduction to A* | Open and closed list mechanics | Yes, web page, re-read by Claude 2026-11-26 (goal test on pop; re-push on a cheaper path) | Enrique, Claude |
| 2026-11-25 | M1 plan, Task 4 notes; decisions.md source note | Orkin, Three States and a Plan (GDC 2006) | A* over world states with actions as edges, cost per action, fixed-size world-state arrays, procedural preconditions; search direction only implied | Yes, full paper, 2026-11-25; planner section re-read 2026-11-26 | Enrique, Claude |
| 2026-11-24 | M1 plan, Task 4 constraint | Merrill, Out of Sight (GDC 2014) | Decisions re-runnable from stored inputs, so no TSet or TMap iteration order in the search | Yes, slides, 2026-11-24 | Claude |
| 2026-11-24 | M1 plan, out-of-scope list and second-plan items | Kogelnig, Debugging Across Time and Platforms (AI and Games 2025) | Same request planned twice gives identical results; costs summed in a fixed order | Yes, full slides, 2026-11-24 | Claude |
| 2026-11-24 | M1 plan, out-of-scope list | HTN Planner (urosidoki, GitHub) | Development-only search trace as plain data; caller-owned reusable buffers; extension without breaking Plan(Request) | README only (docs pages did not load) | Claude |
| 2026-11-24 | Code: EcoWorldState.h | Jacopin, Optimizing Practical Planning for Game AI | One uint64 bitset per state; equality and hash as integer operations; a closed set of visited states in Task 4 | Yes, full chapter, 2026-11-16 | Enrique, Claude |
| 2026-11-24 | Code: EcoPlanTypes.h | Jacopin; GDC 2015 GOAP talk (Jacopin's analytics) | Node and depth budgets; budget defaults sized for plans of 1–3 actions | Jacopin yes; analytics from the transcript | Enrique, Claude |
| 2026-11-20 | Code: EcoFactRegistry.h and .cpp | Jacopin | The sharing pattern: intern each fact once, a position as its id, a hash map for lookup | Yes, 2026-11-16 | Enrique, Claude |
| 2026-11-16 | decisions.md: propositional planner | Jacopin; Orkin; GDC 2015 GOAP talk (Higley) | No variables in actions (Jacopin's hot spots are the cost of variables); targets chosen outside the planner (Orkin p12, Higley p43–44); handle-valued facts as the extension path (Mordor, F.E.A.R. AtNode) | Jacopin 2026-11-16; Orkin 2026-11-25; Higley transcript and deck 2026-11-25 | Enrique, Claude |
| 2026-11-15 | Design note m1-planner-tests.md; RunTests.bat; registry and world-state tests | Skarupke, Automated AI Testing | Pure tests with no world, under 10 ms each, one case per test, tests only for iterating or reproducing bugs, fast pipeline | Yes, full chapter, 2026-11-15; re-read 2026-11-27 | Claude, Enrique (read 2026-11-27) |

## M0 Groundwork and earlier decisions

| Date | Applied in | Reference | What was used | Checked | Read by |
|---|---|---|---|---|---|
| 2026-10-28 | decisions.md: regressive A* | GDC 2015 GOAP talk (Higley); Orkin | Regressive A* from the goal's desired state, heuristic = unsatisfied facts | Higley transcript and deck 2026-11-25; Orkin 2026-11-25 (direction implied) | Enrique, Claude |
| 2026-10-28 | decisions.md and plan: bitset facts, about 10–20 facts | GDC 2015 GOAP talk (Higley) | Planning cost scales with the number of world-state variables; 40 exclusive booleans folded into one enum | Transcript and deck 2026-11-25 | Enrique, Claude |
| 2026-10-30 | m0-audit.md | Penny de Byl, GOAP course | Baseline for the audit of the legacy port | Course final solution audited | Enrique |
| 2026-11-13 | M0 close | Game AI Pro 360 Architecture ch. 1 and 2 (Behavior Selection Algorithms; Structural Architecture) | M0 reading | Read | Enrique |
