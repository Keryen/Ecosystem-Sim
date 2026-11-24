# Game AI Pro – reference map for the Ecosystem Simulation plugin

The user owns the four printed Game AI Pro 360 guides (Architecture; Movement and Pathfinding; Character Behavior; Tactics and Strategy). Those reprint a selection of chapters from Game AI Pro 1–3 with new chapter numbers. Chapters not reprinted there are free PDFs on gameaipro.com (copyright stays with CRC Press or the authors; links point to the official site).

Format: where to read it · original volume and chapter · title (authors) · why it matters. ★ = core chapter.

## M0 Groundwork

- Game AI Pro 360: Guide to Architecture, ch. 1 · Game AI Pro, ch. 4 · Behavior Selection Algorithms: An Overview (Dawe, Gargolinski, Dicken, Humphreys, Mark) · Where GOAP sits among FSMs, behaviour trees, utility and HTN
- Game AI Pro 360: Guide to Architecture, ch. 2 · Game AI Pro, ch. 5 · Structural Architecture: Common Tricks of the Trade (Kevin Dill) · General patterns for structuring AI code before you lay out the modules

## M1 Planner core

- ★ [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf) · Game AI Pro 2, ch. 22 · Introduction to Search for Games (Nathan R. Sturtevant) · Search fundamentals behind A* over world states
- ★ Game AI Pro 360: Guide to Architecture, ch. 20 · Game AI Pro 2, ch. 13 · Optimizing Practical Planning for Game AI (Éric Jacopin) · Making a planner fast in practice, the core of the M1 rewrite
- Game AI Pro 360: Guide to Architecture, ch. 9 · Game AI Pro, ch. 12 · Exploring HTN Planners through Example (Troy Humphreys) · The main alternative to GOAP, useful to know what you’re not choosing
- ★ [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf) · Game AI Pro Online Edition 2021, ch. 1 · Automated AI Testing: Simple tests will save you time (Malte Skarupke) · A testing approach for the planner and behaviours
- [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter04_Knowledge_is_Power_an_Overview_of_AI_Knowledge_Representation_in_Games.pdf) · Game AI Pro Online Edition 2021, ch. 4 · Knowledge is Power: an Overview of AI Knowledge Representation in Games (Daniel Brewer) · Options for representing facts before you commit to bitsets
- Talk · GDC 2025 · Combining GOAP and MBTs to create NPCs' behaviors for KCD2 (Matěj Marko) · GOAP in a shipped open world, cited by Smrcek's KCD talk; not reviewed yet

## M2 One creature lives

- ★ Game AI Pro 360: Guide to Architecture, ch. 6 · Game AI Pro, ch. 9 · An Introduction to Utility Theory (David “Rez” Graham) · Scoring goals from needs
- ★ Game AI Pro 360: Guide to Architecture, ch. 26 · Game AI Pro 3, ch. 13 · Choosing Effective Utility-Based Considerations (Mike Lewis) · Designing need curves and considerations
- ★ [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter03_Dual-Utility_Reasoning.pdf) · Game AI Pro 2, ch. 3 · Dual-Utility Reasoning (Kevin Dill) · Choosing among goals without always taking the top score
- ★ [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter44_A_Control-Based_Architecture_for_Animal_Behavior.pdf) · Game AI Pro, ch. 44 · A Control-Based Architecture for Animal Behavior (Michael Ramsey) · The only chapter specifically about animal behaviour
- ★ Game AI Pro 360: Guide to Architecture, ch. 19 · Game AI Pro 2, ch. 12 · Separation of Concerns Architecture for AI and Animation (Bobby Anguelov) · Backs the locomotion and animation adapter boundary
- Game AI Pro 360: Guide to Architecture, ch. 8 · Game AI Pro, ch. 11 · Reactivity and Deliberation in Decision-Making Systems (Carle Côté) · Letting fleeing interrupt a plan cleanly
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 21 · Game AI Pro 3, ch. 18 · A Unified Theory of Locomotion (Graham Pentheny) · Shaping the locomotion interface
- [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 12–29 and 65–66 (Richard Kogelnig) · Corridor, path and path following as three layers: what belongs behind the locomotion interface. Read before the IEcoLocomotion design note; takeaways in docs/references.md
- [Slides](https://aka.ms/bengdc26) · GDC 2026 · Best Practices for Character Navigation (Ben Sunshine-Hill) · Recommended by the Kogelnig talk for A* on navmeshes; not reviewed yet
- ★ Talk (GDC Vault 1034572, video) · GDC 2024 AI Summit · Practical Utility AI (David “Rez” Graham) · Inputs and curves normalised to 0–1, curves anchored on 0.5, geometric mean, choosing the action before the target, time-sliced re-evaluation. Read before needs and goal selection; takeaways in docs/references.md
- ★ Talk (GDC Vault 1034564, video) · GDC 2024 AI Summit · The Simplest AI Trick in the Book, Graham's segment (four speakers) · Discouragements: a second list of factors that multiply instead of joining the geometric mean, so binary gates don't inflate scores. Read before goal scoring
- ★ Talk (GDC 2010, video) · GDC 2010 · Modeling Individual Personalities in The Sims 3 (Richard Evans) · Tiered motive weights, traits as extra motives, temperature-based selection, counterfactual debug sliders. Read before goal selection, again at M3
- Slides · GDC 2016 AI Summit · On All Fours: Creating Realistic Quadruped Locomotion, slides 6–13 and 53–57 (Tobias Karlsson) · Nav radius from shoulder width, the rough path, string pulling, subdivision and smoothing pipeline, animation footprint checks, breadcrumbs out of dead ends. Skim before the NavMesh adapter

## M3 See inside the brain

- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter03_Logging_Visualization_in_FINAL_FANTASY_XV.pdf) · Game AI Pro 3, ch. 3 · Logging Visualization in FINAL FANTASY XV (Johnson, Gravot, Minamino, Guðmundsson, Skubch, Miyake) · What production AI debug visualisation looks like
- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter06_Debugging_AI_with_Instant_In-Game_Scrubbing.pdf) · Game AI Pro 3, ch. 6 · Debugging AI with Instant In-Game Scrubbing (David Young) · Recording and rewinding decisions
- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter07_How_to_Build_Robust_AI_for_Your_Game.pdf) · Game AI Pro 3, ch. 7 · But, It Worked on My Machine! How to Build Robust AI for Your Game (Sergio Ocio Barriales) · Defensive habits for AI code
- ★ Slides · GDC 2014 AI Summit · Out of Sight, Out of Mind: Improving Visualization of AI Info (Mika Vehkala, Bill Merrill) · Merrill's part, pages 26–32: record atomic events and inputs, store ids instead of strings, re-run on scrub. Read before the decision history and Visual Logger tasks

## M4 Species as data

- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter05_Six_Factory_System_Tricks_for_Extensibility_and_Library_Reuse.pdf) · Game AI Pro 3, ch. 5 · Six Factory System Tricks for Extensibility and Library Reuse (Kevin Dill) · Patterns for the extension points users will subclass
- Game AI Pro 360: Guide to Architecture, ch. 21 · Game AI Pro 3, ch. 8 · Modular AI (Kevin Dill and Christopher Dragert) · Building behaviour from reusable modules, like species from parts
- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter42_Building_Custom_Static_Checkers_Using_Declarative_Programming.pdf) · Game AI Pro 3, ch. 42 · Building Custom Static Checkers Using Declarative Programming (Horswill, Zubek, Viglione) · Ideas for edit-time data validation

## M5 Ecosystem layer

- ★ [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter41_Simulation_Principles_from_Dwarf_Fortress.pdf) · Game AI Pro 2, ch. 41 · Simulation Principles from Dwarf Fortress (Tarn Adams) · Design principles for emergent world simulation
- ★ [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter02_Efficient_Event_Based_Simulations.pdf) · Game AI Pro Online Edition 2021, ch. 2 · Efficient, Event-Based Simulations (David “Rez” Graham) · Cheap simulation updates for life cycle and the abstract tier
- [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter33_Asking_the_Environment_Smart_Questions.pdf) · Game AI Pro, ch. 33 · Asking the Environment Smart Questions (Mieszko Zieliński) · Spatial queries, from the author of Unreal’s EQS
- [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter34_A_Simple_and_Robust_Knowledge_Representation_System.pdf) · Game AI Pro, ch. 34 · A Simple and Robust Knowledge Representation System (Phil Carlisle) · Per-agent knowledge without heavy perception
- [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter04_Vision_Zones_and_Object_Identification_Certainty.pdf) · Game AI Pro 2, ch. 4 · Vision Zones and Object Identification Certainty (Steve Rabin) · How prey might notice predators
- Game AI Pro 360: Guide to Tactics and Strategy, ch. 7 · Game AI Pro 2, ch. 28 · Modeling Perception and Awareness in Tom Clancy’s Splinter Cell Blacklist (Martin Walsh) · A production perception model, to borrow from selectively
- Game AI Pro 360: Guide to Architecture, ch. 14 · Game AI Pro 2, ch. 7 · Possibility Maps for Opportunistic AI and Believable Worlds (John Manslow) · Opportunistic behaviour from what the world offers
- Game AI Pro 360: Guide to Character Behavior, ch. 5 · Game AI Pro 2, ch. 37 · Using Queues to Model a Merchant’s Inventory (John Manslow) · Stock-and-flow modelling, also useful for the abstract tier
- [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter03_Advanced_Randomness_Techniques_for_Game_AI.pdf) · Game AI Pro, ch. 3 · Advanced Randomness Techniques for Game AI (Rabin, Silva, Goldblatt) · Variation between individuals without chaos

## M6 Savanna vertical slice

- Game AI Pro 360: Guide to Tactics and Strategy, ch. 3 · Game AI Pro, ch. 28 · Beyond the Kung-Fu Circle: A Flexible System for Managing NPC Attacks (Michael Dawe) · Predator slots and reservations
- Game AI Pro 360: Guide to Tactics and Strategy, ch. 9 · Game AI Pro 2, ch. 30 · Modular Tactical Influence Maps (Dave Mark) · Danger and territory maps for prey and predators
- [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter06_Preventing_Animation_Twinning_Using_a_Simple_Blackboard.pdf) · Game AI Pro 2, ch. 6 · Preventing Animation Twinning Using a Simple Blackboard (Michael Dawe) · Herds that don’t move in lockstep
- ★ Game AI Pro 360: Guide to Movement and Pathfinding, ch. 14 · Game AI Pro 2, ch. 18 · Context Steering: Behavior-Driven Steering at the Macro Scale (Andrew Fray) · Fleeing and herding movement
- ★ [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 62–84 (Richard Kogelnig) · Why creatures queue to a shared target, context steering inside a navigation corridor, and the drawbacks of path costs. Read after Fray and before the fleeing task; takeaways in docs/references.md
- [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter41_The_Heat_Vision_System_for_Racing_AI.pdf) · Game AI Pro, ch. 41 · The Heat Vision System for Racing AI: A Novel Way to Determine Optimal Track Positioning (Nic Melder) · The 1-D map across a track that corridor steering borrows; optional background for Fray
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 16 · Game AI Pro 2, ch. 20 · Hierarchical Architecture for Group Navigation Behaviors (Clodéric Mars and Jérémy Chanut) · Moving herds as groups
- Game AI Pro 360: Guide to Architecture, ch. 18 · Game AI Pro 2, ch. 11 · Smart Zones to Create the Ambience of Life (de Sevin, Chopinaud, Mars) · Waterholes as places that drive behaviour
- Game AI Pro 360: Guide to Character Behavior, ch. 11 · Game AI Pro 3, ch. 35 · Ambient Interactions: Improving Believability by Leveraging Rule-Based AI (Hendrik Skubch) · Small touches that make creatures feel alive
- Slides · GDC 2013 AI Summit · Crowd Simulation through Steering Behaviors and Flow Fields, slides 14–25, 49 and 51–53 (Graham Pentheny) · Agents sharing a path create an artificial choke point; flow fields for shared destinations; the four debug overlays. Read before herds

## M7 Balancing harness

- [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter10_AI-Driven_Autoplay_Agents_for_Prelaunch_Game_Tuning.pdf) · Game AI Pro Online Edition 2021, ch. 10 · AI-Driven Autoplay Agents for Prelaunch Game Tuning (Igor Borovikov) · Automated runs for tuning
- [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter17_Game_Balancing_using_Genetic_Algorithms_to_Generate_Player_Agents.pdf) · Game AI Pro Online Edition 2021, ch. 17 · Game Balancing using Genetic Algorithms to Generate Player Agents (Kazuko Manabe and Youichiro Miyake) · Searching parameter space automatically
- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter40_Vintage_Random_Number_Generators.pdf) · Game AI Pro 3, ch. 40 · Vintage Random Number Generators (Éric Jacopin) · Deterministic, reproducible runs
- Slides · RimWorld: Contrarian, Ridiculous, and Impossible Game Design Methods (Tynan Sylvester) · Loss and recovery as part of the story: a crash followed by recovery counts as success in balancing. Five minutes

## M8 Simulation level of detail

- ★ Game AI Pro 360: Guide to Architecture, ch. 11 · Game AI Pro, ch. 14 · Phenomenal AI Level-of-Detail Control with the LOD Trader (Ben Sunshine-Hill) · The basis for budgeted tier selection (also in the Project)
- ★ Game AI Pro 360: Guide to Character Behavior, ch. 10 · Game AI Pro 3, ch. 34 · 1000 NPCs at 60 FPS (Robert Zubek) · Scaling many simulated characters
- ★ [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter37_Alibi_Generation_Fooling_All_the_Players_All_the_Time.pdf) · Game AI Pro, ch. 37 · Alibi Generation: Fooling All the Players All the Time (Ben Sunshine-Hill) · What off-screen creatures were doing when they reappear
- [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter02_Creating_the_Past_Present_and_Future_with_Random_Walks.pdf) · Game AI Pro 3, ch. 2 · Creating the Past, Present, and Future with Random Walks (John Manslow) · Plausible off-screen state
- [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter36_Breathing_Life_into_Your_Background_Characters.pdf) · Game AI Pro, ch. 36 · Breathing Life into Your Background Characters (David “Rez” Graham) · Cheap behaviour for distant characters
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 13 · Game AI Pro 2, ch. 17 · Advanced Techniques for Robust, Efficient Crowds (Graham Pentheny) · If herds get large
- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 7 · Game AI Pro, ch. 23 · Crowd Pathfinding and Steering Using Flow Field Tiles (Elijah Emerson) · If many agents share destinations
- [Unreal docs](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NavCorridor) · Unreal Engine API reference · NavCorridor plugin · Unreal’s navigation corridors, which Mass Navigation uses according to the Kogelnig talk; check before the Mass spike
- ★ Slides · GDC 2026 · Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2 (Petr Smrcek) · Pages 34–51: three LODs, a far tier that selects behaviour without running the trees, budget-based tier selection with hysteresis, staged switching. Pages 15–31: the KCD1 failure of putting LOD inside the behaviour tree. Read before tier selection; takeaways in docs/references.md
- Slides · GDC 2015 · Massive Crowd on Assassin's Creed Unity: AI Recycling (François Cournoyer, Antoine Fortier) · Pages 7–13, 24–26 and 31–43: low-res, puppet and autonomous states, a pool of actors re-dressed on promotion, stable ids instead of pointers. Read before promotion and demotion
- Slides · GDC 2023 · Living in Procedural Worlds: Creature Movement and Spawning in Nightingale (Arta Seify, Nathan Sturtevant) · UE5: an abstract graph over Recast (200k polygons to 50k nodes), connected components for constant-time reachability, k-means placement of creatures. Thin without the talk audio; the reachability part also matters at M2, the placement part at M5

## M9 Showcase

- Game AI Pro 360: Guide to Character Behavior, ch. 4 · Game AI Pro 2, ch. 36 · Realizing NPCs: Animation and Behavior Control for Believable Characters (Jeet Shroff) · Animation and behaviour working together, for the demo polish
- [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 47–61 (Richard Kogelnig) · Path smoothing options (arc, spline, polyline with pure pursuit) so turns suit the animations
- [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter25_Animation-Driven_Locomotion_with_Locomotion_Planning.pdf) · Game AI Pro, ch. 25 · Animation-Driven Locomotion with Locomotion Planning (Jarosław Ciupiński) · Fitting animations to a refined path, if the showcase uses animation-driven movement
- ★ Slides · GDC 2016 AI Summit · On All Fours: Creating Realistic Quadruped Locomotion, slides 42–57 (Tobias Karlsson) · Spineflex instead of rotating a quadruped like a biped, a speed-dependent head lead, easing turns in at the front and out at the rear

## Later, after version 1

- Game AI Pro 360: Guide to Movement and Pathfinding, ch. 24 · Game AI Pro 3, ch. 21 · 3D Flight Navigation Using Sparse Voxel Octrees (Daniel Brewer) · For flying creatures, after version 1
- [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 85–100 (Richard Kogelnig) · Choice routing and via paths: several distinct routes to one goal, chosen by utility, for groups that should split up

## Not relevant to this project
Racing (except Melder’s heat vision chapter, listed under M6), Kinect and depth-camera tracking (Double Fine’s Motion Blobs, GDC 2012), shooter combat, RTS and strategy search (MCTS, minimax), narrative and analytics chapters, and grid pathfinding optimisations that Unreal's NavMesh already covers.
