# References

The talks, papers, books and code that shaped EcoSim's design. Only references already applied to the code or its design are listed; new ones join when a task puts them to use. Entries link to where the work is published when a public link exists; no copies are distributed with this repository.

## Planning

- Jeff Orkin, [*Three States and a Plan: The A.I. of F.E.A.R.*](https://gdcvault.com/play/1013394/Three-States-and-a-Plan) (GDC 2006). The planner as A* over world states with actions as edges, and execution through a few simple states; explaining a lack of action ("I've got nowhere to go!"); after a failure, remembering what failed and planning for the same goal another way.
- Peter Higley, Chris Conway and Éric Jacopin, [*Goal-Oriented Action Planning: Ten Years Old and No Fear!*](https://www.gdcvault.com/play/1022019/Goal-Oriented-Action-Planning-Ten) (GDC 2015). Regressive search from the goal, as in Middle-earth: Shadow of Mordor; small fact sets; mutually exclusive facts; the questions a planner debugger answers (Tomb Raider): what is it doing, and why isn't it doing something else. Targets chosen outside the planner and held by the plan (Shadow of Mordor), and switched to a better one while the plan runs (Tomb Raider). There, a multiplier per goal weighs plans for other targets when the plan is chosen; using it on a running plan is EcoSim's own. A running plan replaced by one that costs less than what is left of it (Tomb Raider).
- Éric Jacopin, [*Optimizing Practical Planning for Game AI*](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter13_Optimizing_Practical_Planning_for_Game_AI.pdf) (Game AI Pro 2, ch. 13). World states as bitsets, and how to measure a planner. His budgets are time and memory; limits on nodes and depth are EcoSim's own.
- Éric Jacopin, [*AI Planning Analytics: From F.E.A.R. (2005) to Assassin's Creed Shadows (2025)*](https://www.youtube.com/watch?v=33yHDnPAMGw) (AI and Games Conference 2025). Prepare what an action needs (animations, sounds) when it starts, never for later steps of the plan. EcoSim binds targets when the plan is made instead, as Shadow of Mordor does.
- Malik Ghallab, Dana Nau and Paolo Traverso, [*Acting, Planning, and Learning*](https://projects.laas.fr/planning/) (Cambridge University Press, 2025). Relevant and consistent actions for backward search with facts that can become false, used to check the search; planning models kept apart from acting models; checking that the rest of a plan still works before each step, and planning again only if it does not.
- Nathan R. Sturtevant, [*Introduction to Search for Games*](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf) (Game AI Pro 2, ch. 22). Search beyond pathfinding: storing the chain of actions instead of copies of states, and no allocations during search. EcoSim's nodes keep the action and its parent, plus two 64-bit masks of what is still needed.
- Amit Patel, [*Introduction to A\**](https://www.redblobgames.com/pathfinding/a-star/introduction.html) (Red Blob Games). The mechanics of the search.
- urosidoki, [*HTN Planner*](https://github.com/urosidoki/htn_planner) (C++ library, GitHub). A plan cursor separate from the planner, and a decomposition trace recorded as plain data for any debugger to show.
- Penny de Byl, [*Goal-Oriented Action Planning*](https://www.udemy.com/course/ai_with_goap/) (Udemy course). Its Unity project, ported to Unreal, was audited before EcoSim started fresh: what to keep and what to fix. From its lectures: an action must release what it claimed however it ends.

## Needs and goal choice

- David "Rez" Graham, [*An Introduction to Utility Theory*](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf) (Game AI Pro, ch. 9). Scoring which need becomes the goal; goals within a tenth of the best score count as options too.
- Kevin Dill, [*Dual-Utility Reasoning*](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter03_Dual-Utility_Reasoning.pdf) (Game AI Pro 2, ch. 3). Keep only the options that score at least a set share of the best one, and choose among those by something else: here, the cheapest plan.
- Mike Lewis, [*Choosing Effective Utility-Based Considerations*](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter13_Choosing_Effective_Utility-Based_Considerations.pdf) (Game AI Pro 3, ch. 13). Inputs normalised to 0–1 and remapped by a designer-editable response curve: the need's urgency curve, and how good a target is at each distance.
- David "Rez" Graham, [*Efficient, Event-Based Simulations*](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter02_Efficient_Event_Based_Simulations.pdf) (Game AI Pro Online Edition 2021, ch. 2). Needs stored as a value and a rate, evaluated when read instead of updated every frame.
- Richard Evans, [*Modeling Individual Personalities in The Sims 3*](https://www.youtube.com/watch?v=DVMs5_B611E) (GDC 2010). Goal weights in tiers, each about ten times the next, so that survival usually comes first.
- David "Rez" Graham, [*Practical Utility AI*](https://gdcvault.com/play/1034572) (GDC 2024). Re-score on a timer rather than every frame; choose the goal before its target.
- Jackson Barr, David "Rez" Graham, Daniel Brewer and Jeff Orkin, [*The Simplest AI Trick in the Book*](https://gdcvault.com/play/1034564) (GDC 2024). Graham's discouragements: a goal that just failed is scored down for a while.
- Kevin Dill, in [*The Simplest AI Trick in the Book*](https://gdcvault.com/play/1020832) (GDC 2014). Modular targets: filters first, then a score, to choose which target an action goes for.

## Plan execution

- Richard Evans, [*Representing Personality Traits as Conditionals*](https://philarchive.org/archive/EVARPT) (2011). Characters that repeat an action that never delivers what it promises: why an agent remembers an action that failed and tries it last.
- Carle Côté, [*Reactivity and Deliberation in Decision-Making Systems*](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter11_Reactivity_and_Deliberation_in_Decision-Making_Systems.pdf) (Game AI Pro, ch. 11). Deciding, sequencing and acting as separate layers; decide again when a plan completes or is invalidated.
- Bobby Anguelov, [*Separation of Concerns Architecture for AI and Animation*](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter12_Separation_of_Concerns_Architecture_for_AI_and_Animation.pdf) (Game AI Pro 2, ch. 12). Actions issue orders and poll a handle; they never drive movement or animation directly. Gameplay values become motion below the decision layer, so an action only triggers effects whose tags the animation reads. His orders do carry a speed; a gait in its place is EcoSim's own.
- Michael Ramsey, [*A Control-Based Architecture for Animal Behavior*](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter44_A_Control-Based_Architecture_for_Animal_Behavior.pdf) (Game AI Pro, ch. 44). Actions keep correcting toward their target and fail only when they cannot.
- Daniel Brewer, in [*The Simplest AI Trick in the Book*](https://gdcvault.com/play/1018059/) (GDC 2013). Action results that carry the reason they failed, for the debugger.
- Petr Smrcek, [*Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2*](https://gdcvault.com/play/1035718/Supporting-Thousands-of-NPCs-in) (GDC 2026). A character's behaviour is cleaned up gracefully when its level of detail changes. EcoSim ends an action the same way whenever it is stopped early.
- Antonio Muñoz Gallego, [*Powering Up Behaviour Trees in Subnautica 2*](https://www.youtube.com/watch?v=uqFBbbRfAgI) (AI and Games Conference 2025). Re-scoring that keeps running while an action executes and interrupts it, with commitment against flicker; goal lines coloured by state in the debugger.
- Unreal Engine's StateTree. Per-task instance data, the model for actions that keep no state of their own.

## Movement

- Richard Kogelnig, [*Stepping off the shortest path*](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) (AI and Games Conference 2026). Corridor, path and path following stay behind the locomotion interface; actions give a destination and never see path points.
- Arta Seify and Nathan Sturtevant, [*Living in Procedural Worlds: Creature Movement and Spawning in Nightingale*](https://gdcvault.com/play/1028930/AI-Summit-Living-in-Procedural) (GDC 2023). Rule out unreachable targets before choosing one.
- Ben Sunshine-Hill, [*Best Practices for Character Navigation*](https://aka.ms/bengdc26) (GDC 2026). The movement layer reports being stuck or failing to the action, and owns stuck detection.
- Graham Pentheny, [*A Unified Theory of Locomotion*](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter18_A_Unified_Theory_of_Locomotion.pdf) (Game AI Pro 3, ch. 18). Navmesh, path and avoidance as restrictors and directors combined inside the movement layer, so the action only states where to go.

## Testing and determinism

- Malte Skarupke, [*Automated AI Testing: Simple tests will save you time*](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf) (Game AI Pro Online Edition 2021, ch. 1). Small, fast tests that run without a world; short scenarios in one, each step with a time limit.
- Richard Kogelnig, [*Debugging Across Time and Platforms: The Power of Determinism*](https://www.youtube.com/watch?v=H3B_C0qV3ok) (AI and Games Conference 2025). The same request always produces the same plan.

## Debugging

- Mika Vehkala and Bill Merrill, [*Out of Sight, Out of Mind: Improving Visualization of AI Info*](https://gdcvault.com/play/1020590/Out-of-Sight-Out-of) (GDC 2014). Record small events and the inputs to each decision, so that a decision can be run again and shown in full where that is possible.

## Ecosystem

- Sebastian Lague, [*Coding Adventure: Simulating an Ecosystem*](https://www.youtube.com/watch?v=r_It_X7v-1E). The first example world: plants, rabbits and foxes.
