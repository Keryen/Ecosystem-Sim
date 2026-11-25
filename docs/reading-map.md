# Reading map for the Ecosystem Simulation plugin

The user owns the four printed Game AI Pro 360 guides (Architecture; Movement and Pathfinding; Character Behavior; Tactics and Strategy). Those reprint a selection of chapters from Game AI Pro 1–3 with new chapter numbers. Every chapter of Game AI Pro 1–3 and the Online Editions, reprinted or not, is also a free PDF on gameaipro.com (copyright stays with CRC Press or the authors; links point to the official site). Talks and papers are listed with their venue; local copies of supplied slides and every freely downloadable reference are in docs/sources/, with an INDEX.md by milestone (not on GitHub).

Format: grade · category · where to read it · original venue · title (authors) · why it matters. Fifteen Game AI Pro chapters added on 2026-11-25 (reactions, Dragon Age, reaction time, spatial queries, perception, search, chase, avoidance, squads, smooth paths, illusion of intelligence) were graded from their introductions after a scan of all 158 free chapters, not from a full read.

Grades:
- **Essential**: read before building that milestone. Marked [core] in docs/plan.md.
- **Recommended**: read when its task comes up.
- **Optional**: background.

Categories: Planning, Decision-making, Architecture, Navigation and steering, Debugging and tools, Testing and reproducibility, Knowledge and perception, Ecosystem and simulation, Groups and herds, Balancing, Scale and simulation LOD, Animation.

## M0 Groundwork

- Recommended · Decision-making · Game AI Pro 360: Guide to Architecture, ch. 1 · Game AI Pro, ch. 4 · Behavior Selection Algorithms: An Overview (Dawe, Gargolinski, Dicken, Humphreys, Mark) · Where GOAP sits among FSMs, behaviour trees, utility and HTN
- Recommended · Architecture · Game AI Pro 360: Guide to Architecture, ch. 2 · Game AI Pro, ch. 5 · Structural Architecture: Common Tricks of the Trade (Kevin Dill) · General patterns for structuring AI code before you lay out the modules
- Recommended · Planning · [Course](https://www.udemy.com/course/ai_with_goap/) · Udemy · Goal-Oriented Action Planning (Penny de Byl) · The baseline the legacy port followed; audited in docs/m0-audit.md, lectures 20 and 32 in docs/references.md

## M1 Planner core

- Essential · Planning · [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf) · Game AI Pro 2, ch. 22 · Introduction to Search for Games (Nathan R. Sturtevant) · Search fundamentals behind A* over world states
- Essential · Planning · Game AI Pro 360: Guide to Architecture, ch. 20 · Game AI Pro 2, ch. 13 · Optimizing Practical Planning for Game AI (Éric Jacopin) · Making a planner fast in practice, the core of the M1 rewrite
- Essential · Planning · [Slides](https://www.gamedevs.org/uploads/three-states-plan-ai-of-fear.pdf) · GDC 2006 · Three States and a Plan: The A.I. of F.E.A.R. (Jeff Orkin) · The origin of the architecture: facts, regressive planning, a three-state executor
- Essential · Testing and reproducibility · [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf) · Game AI Pro Online Edition 2021, ch. 1 · Automated AI Testing: Simple tests will save you time (Malte Skarupke) · A testing approach for the planner and behaviours
- Recommended · Planning · [Web](https://www.redblobgames.com/pathfinding/a-star/introduction.html) · Red Blob Games · Introduction to A* (Amit Patel) · A visual intuition for A*
- Recommended · Planning · [Talk](https://www.gdcvault.com/play/1022019/Goal-Oriented-Action-Planning-Ten), [slides](https://archive.org/details/GDC2015Conway2/GDC2015-Conway2/) · GDC 2015 · GOAP: Ten Years of AI Programming (Peter Higley, Chris Conway, Éric Jacopin), listed on GDC Vault as "Goal-Oriented Action Planning: Ten Years Old and No Fear!" · Shadow of Mordor's regressive A*, Tomb Raider's extensions, analytics on plan lengths and planning load. Notes checked against the transcript in docs/references.md
- Recommended · Planning · [Talk](https://gdcvault.com/play/1035576/Game-AI-Summit-Combining-GOAP) · GDC Game AI Summit · Combining GOAP and MBTs to create NPCs' behaviors for KCD2 (Matěj Marko) · GOAP in a shipped open world, cited by Smrcek's KCD talk; not reviewed yet (a full talk video may also exist)
- Optional · Planning · Game AI Pro 360: Guide to Architecture, ch. 9 · Game AI Pro, ch. 12 · Exploring HTN Planners through Example (Troy Humphreys) · The main alternative to GOAP, useful to know what you’re not choosing
- Optional · Knowledge and perception · [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter04_Knowledge_is_Power_an_Overview_of_AI_Knowledge_Representation_in_Games.pdf) · Game AI Pro Online Edition 2021, ch. 4 · Knowledge is Power: an Overview of AI Knowledge Representation in Games (Daniel Brewer) · Options for representing facts before you commit to bitsets

## M2 One creature lives

- Essential · Decision-making · Game AI Pro 360: Guide to Architecture, ch. 6 · Game AI Pro, ch. 9 · An Introduction to Utility Theory (David “Rez” Graham) · Scoring goals from needs
- Essential · Decision-making · Game AI Pro 360: Guide to Architecture, ch. 26 · Game AI Pro 3, ch. 13 · Choosing Effective Utility-Based Considerations (Mike Lewis) · Designing need curves and considerations
- Essential · Decision-making · [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter03_Dual-Utility_Reasoning.pdf) · Game AI Pro 2, ch. 3 · Dual-Utility Reasoning (Kevin Dill) · Choosing among goals without always taking the top score
- Essential · Decision-making · Talk (GDC Vault 1034572, video) · GDC 2024 AI Summit · Practical Utility AI (David “Rez” Graham) · Inputs and curves normalised to 0–1, curves anchored on 0.5, geometric mean, choosing the action before the target, time-sliced re-evaluation. Takeaways in docs/references.md
- Essential · Decision-making · Talk (GDC Vault 1034564, video) · GDC 2024 AI Summit · The Simplest AI Trick in the Book, Graham's segment (four speakers) · Discouragements: a second list of factors that multiply instead of joining the geometric mean, so binary gates don't inflate scores
- Essential · Decision-making · [Talk (free video)](https://www.youtube.com/watch?v=DVMs5_B611E) · GDC 2010 · Modeling Individual Personalities in The Sims 3 (Richard Evans) · Tiered motive weights, traits as extra motives, temperature-based selection, counterfactual debug sliders. Read again at M3
- Essential · Architecture · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter44_A_Control-Based_Architecture_for_Animal_Behavior.pdf) · Game AI Pro, ch. 44 · A Control-Based Architecture for Animal Behavior (Michael Ramsey) · The only chapter specifically about animal behaviour
- Essential · Architecture · Game AI Pro 360: Guide to Architecture, ch. 19 · Game AI Pro 2, ch. 12 · Separation of Concerns Architecture for AI and Animation (Bobby Anguelov) · Backs the locomotion and animation adapter boundary
- Recommended · Navigation and steering · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 21 · Game AI Pro 3, ch. 18 · A Unified Theory of Locomotion (Graham Pentheny) · Shaping the locomotion interface
- Recommended · Navigation and steering · [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 12–29 and 65–66 (Richard Kogelnig) · Corridor, path and path following as three layers: what belongs behind the locomotion interface. Read before the IEcoLocomotion design note
- Recommended · Navigation and steering · [Slides](https://aka.ms/bengdc26) · GDC 2026 · Best Practices for Character Navigation (Ben Sunshine-Hill) · A* on navmeshes, cost limits, stuck detection, time-sliced queries; reviewed, takeaways in docs/references.md
- Recommended · Navigation and steering · Slides · GDC 2016 AI Summit · On All Fours: Creating Realistic Quadruped Locomotion, slides 6–13 and 53–57 (Tobias Karlsson) · Nav radius from shoulder width, the path pipeline, animation footprint checks, breadcrumbs out of dead ends. Skim before the NavMesh adapter
- Recommended · Testing and reproducibility · [Talk (free video)](https://gdcvault.com/play/1026366/Automated-Testing-of-Gameplay-Features) · GDC 2019 · Automated Testing of Gameplay Features in Sea of Thieves (Robert Masella) · Unit and integration tests on Unreal's automation system, including AI behaviour tests on test maps. Read before the CQTest world tests
- Recommended · Decision-making · [Free PDF](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter11_You_had_me_at_AAAAHHH_On_the_importance_of_reactions_in_game_AI.pdf) · Game AI Pro Online Edition 2021, ch. 11 · You had me at 'AAAAHHH': On the importance of reactions in game AI (Sergio Ocio Barriales) · Reactions as their own layer next to decision making; backs the M2 short reaction below an urgency threshold
- Recommended · Decision-making · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter31_Behavior_Decision_System_Dragon_Age_Inquisition%E2%80%99s_Utility_Scoring_Architecture.pdf) · Game AI Pro 3, ch. 31 · Behavior Decision System: Dragon Age Inquisition's Utility Scoring Architecture (Sebastian Hanlon, Cody Watts) · A shipped utility scoring architecture for many characters with 2 to 20 options each
- Optional · Decision-making · Game AI Pro 360: Guide to Architecture, ch. 8 · Game AI Pro, ch. 11 · Reactivity and Deliberation in Decision-Making Systems (Carle Côté) · Letting fleeing interrupt a plan cleanly
- Optional · Decision-making · Talks · GDC AI Summit · Dave Mark’s talks on utility AI · Now largely covered by Graham 2024 and Lewis

## M3 See inside the brain

- Essential · Debugging and tools · Slides · GDC 2014 AI Summit · Out of Sight, Out of Mind: Improving Visualization of AI Info (Mika Vehkala, Bill Merrill) · Merrill's part, pages 26–32: record atomic events and inputs, store ids instead of strings, re-run on scrub. Read before the decision history and Visual Logger tasks
- Essential · Debugging and tools · Unreal docs · Unreal Engine documentation · Gameplay Debugger and Visual Logger · The two tools the M3 category and logging are built on
- Recommended · Debugging and tools · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter03_Logging_Visualization_in_FINAL_FANTASY_XV.pdf) · Game AI Pro 3, ch. 3 · Logging Visualization in FINAL FANTASY XV (Johnson, Gravot, Minamino, Guðmundsson, Skubch, Miyake) · What production AI debug visualisation looks like
- Recommended · Debugging and tools · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter06_Debugging_AI_with_Instant_In-Game_Scrubbing.pdf) · Game AI Pro 3, ch. 6 · Debugging AI with Instant In-Game Scrubbing (David Young) · Recording and rewinding decisions
- Recommended · Debugging and tools · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter07_How_to_Build_Robust_AI_for_Your_Game.pdf) · Game AI Pro 3, ch. 7 · But, It Worked on My Machine! How to Build Robust AI for Your Game (Sergio Ocio Barriales) · Defensive habits for AI code

## M4 Species as data

- Recommended · Architecture · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter05_Six_Factory_System_Tricks_for_Extensibility_and_Library_Reuse.pdf) · Game AI Pro 3, ch. 5 · Six Factory System Tricks for Extensibility and Library Reuse (Kevin Dill) · Patterns for the extension points users will subclass
- Recommended · Architecture · Game AI Pro 360: Guide to Architecture, ch. 21 · Game AI Pro 3, ch. 8 · Modular AI (Kevin Dill and Christopher Dragert) · Building behaviour from reusable modules, like species from parts
- Recommended · Debugging and tools · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter42_Building_Custom_Static_Checkers_Using_Declarative_Programming.pdf) · Game AI Pro 3, ch. 42 · Building Custom Static Checkers Using Declarative Programming (Horswill, Zubek, Viglione) · Ideas for edit-time data validation
- Recommended · Debugging and tools · Unreal docs · Unreal Engine documentation · Data Validation · The framework edit-time validation plugs into
- Optional · Decision-making · [Free PDF](https://philarchive.org/archive/EVARPT) · Paper, 2011 · Representing Personality Traits as Conditionals (Richard Evans) · Traits as conditionals from world state to emotion; why actions tagged per type with the motives they promise made Sims repeat failures. Reviewed; takeaways in docs/references.md

## M5 Ecosystem layer

- Essential · Ecosystem and simulation · [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter41_Simulation_Principles_from_Dwarf_Fortress.pdf) · Game AI Pro 2, ch. 41 · Simulation Principles from Dwarf Fortress (Tarn Adams) · Design principles for emergent world simulation
- Essential · Ecosystem and simulation · [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter02_Efficient_Event_Based_Simulations.pdf) · Game AI Pro Online Edition 2021, ch. 2 · Efficient, Event-Based Simulations (David “Rez” Graham) · Cheap simulation updates for life cycle and the abstract tier
- Essential · Ecosystem and simulation · [Video](https://www.youtube.com/watch?v=r_It_X7v-1E) · Coding Adventure, 2019 · Simulating an Ecosystem (Sebastian Lague) · The first example world: needs, mating, genes, and the extinction EcoSim must avoid
- Recommended · Knowledge and perception · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter33_Asking_the_Environment_Smart_Questions.pdf) · Game AI Pro, ch. 33 · Asking the Environment Smart Questions (Mieszko Zieliński) · Spatial queries, from the author of Unreal’s EQS
- Recommended · Knowledge and perception · Game AI Pro 360: Guide to Architecture, ch. 14 · Game AI Pro 2, ch. 7 · Possibility Maps for Opportunistic AI and Believable Worlds (John Manslow) · Opportunistic behaviour from what the world offers
- Recommended · Decision-making · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter03_Advanced_Randomness_Techniques_for_Game_AI.pdf) · Game AI Pro, ch. 3 · Advanced Randomness Techniques for Game AI (Rabin, Silva, Goldblatt) · Variation between individuals without chaos
- Recommended · Groups and herds · [Write-up](https://www.gamedeveloper.com/design/behind-the-ai-of-horizon-zero-dawn-part-1-) · Game AI North 2017 · The AI of Horizon Zero Dawn (Arjen Beij), via Tommy Thompson's write-up; the original slides are images · Herds as bodiless group agents with roles, regrouping into flee and combat groups
- Recommended · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter05_Agent_Reaction_Time_How_Fast_Should_An_AI_React.pdf) · Game AI Pro 2, ch. 5 · Agent Reaction Time: How Fast Should an AI React? (Steve Rabin) · Reaction delays (about 0.2 to 0.4 s for humans) between noticing and acting; a candidate trait or gene for prey alertness
- Recommended · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter26_Guide_to_Effective_Auto-Generated_Spatial_Queries.pdf) · Game AI Pro 3, ch. 26 · Guide to Effective Auto-Generated Spatial Queries (Eric Johnson) · Generating and scoring candidate positions at runtime, as Unreal's EQS does: finding resources, cover and flee points
- Optional · Knowledge and perception · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter34_A_Simple_and_Robust_Knowledge_Representation_System.pdf) · Game AI Pro, ch. 34 · A Simple and Robust Knowledge Representation System (Phil Carlisle) · Per-agent knowledge without heavy perception
- Optional · Knowledge and perception · [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter04_Vision_Zones_and_Object_Identification_Certainty.pdf) · Game AI Pro 2, ch. 4 · Vision Zones and Object Identification Certainty (Steve Rabin) · How prey might notice predators
- Optional · Knowledge and perception · Game AI Pro 360: Guide to Tactics and Strategy, ch. 7 · Game AI Pro 2, ch. 28 · Modeling Perception and Awareness in Tom Clancy’s Splinter Cell Blacklist (Martin Walsh) · A production perception model, to borrow from selectively
- Optional · Ecosystem and simulation · Game AI Pro 360: Guide to Character Behavior, ch. 5 · Game AI Pro 2, ch. 37 · Using Queues to Model a Merchant’s Inventory (John Manslow) · Stock-and-flow modelling, also useful for the abstract tier
- Optional · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter31_Crytek's_Target_Tracks_Perception_System.pdf) · Game AI Pro, ch. 31 · Crytek's Target Tracks Perception System (Rich Welsh) · A production perception system turning stimuli into tracked targets
- Optional · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter32_How_to_Catch_a_Ninja_NPC_Awareness_in_a_2D_Stealth_Platformer.pdf) · Game AI Pro, ch. 32 · How to Catch a Ninja: NPC Awareness in a 2D Stealth Platformer (Brook Miles) · Noticing things other than a target; awareness levels
- Optional · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter27_The_Role_of_Time_in_Spatio-Temporal_Reasoning.pdf) · Game AI Pro 3, ch. 27 · The Role of Time in Spatio-Temporal Reasoning (Baylor Wetzel, Kyle Anderson) · Reasoning about how things move over time; examples from tower defense
- Optional · Groups and herds · [Free PDF](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter12_Squad_Coordination_in_Days_Gone.pdf) · Game AI Pro Online Edition 2021, ch. 12 · Squad Coordination in Days Gone (Tobias Karlsson) · Group goals, picking the best member for each role, positions relative to enemies and friends

## M6 First ecosystem

- Essential · Navigation and steering · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 14 · Game AI Pro 2, ch. 18 · Context Steering: Behavior-Driven Steering at the Macro Scale (Andrew Fray) · Fleeing and herding movement
- Essential · Navigation and steering · [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 62–84 (Richard Kogelnig) · Why creatures queue to a shared target, context steering inside a navigation corridor, and the drawbacks of path costs. Read after Fray and before the fleeing task
- Recommended · Knowledge and perception · Game AI Pro 360: Guide to Tactics and Strategy, ch. 9 · Game AI Pro 2, ch. 30 · Modular Tactical Influence Maps (Dave Mark) · Danger and territory maps for prey and predators
- Recommended · Groups and herds · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 16 · Game AI Pro 2, ch. 20 · Hierarchical Architecture for Group Navigation Behaviors (Clodéric Mars and Jérémy Chanut) · Moving herds as groups
- Recommended · Navigation and steering · Slides · GDC 2013 AI Summit · Crowd Simulation through Steering Behaviors and Flow Fields, slides 14–25, 49 and 51–53 (Graham Pentheny) · Agents sharing a path create an artificial choke point; flow fields for shared destinations; the four debug overlays. Read before herds
- Recommended · Navigation and steering · [Free PDF](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter09_Obstacle_avoidance_for_robots_of_multiple_sizes_and_forms_in_Horizon_Zero_Dawn.pdf) · Game AI Pro Online Edition 2021, ch. 9 · Obstacle avoidance for robots of multiple sizes and forms in Horizon Zero Dawn (Carles Ros Martínez) · Avoidance for elongated, animal-shaped creatures where circles fit badly: rabbits next to foxes
- Recommended · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter27_Looking_for_Trouble_Making_NPCs_Search_Realistically.pdf) · Game AI Pro 2, ch. 27 · Looking for Trouble: Making NPCs Search Realistically (Rich Welsh) · Triggering and phasing a search; a fox looking for a rabbit it lost sight of
- Recommended · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter06_Flooding_the_Influence_Map_for_Chase_in_Dishonored_2.pdf) · Game AI Pro Online Edition 2021, ch. 6 · Flooding the Influence Map for Chase in Dishonored 2 (Laurent Couvidou) · Influence maps for chasing a target through space: hunting and fleeing
- Optional · Groups and herds · Game AI Pro 360: Guide to Tactics and Strategy, ch. 3 · Game AI Pro, ch. 28 · Beyond the Kung-Fu Circle: A Flexible System for Managing NPC Attacks (Michael Dawe) · Predator slots and reservations
- Optional · Groups and herds · [Free PDF](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter06_Preventing_Animation_Twinning_Using_a_Simple_Blackboard.pdf) · Game AI Pro 2, ch. 6 · Preventing Animation Twinning Using a Simple Blackboard (Michael Dawe) · Herds that don’t move in lockstep
- Optional · Navigation and steering · [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter41_The_Heat_Vision_System_for_Racing_AI.pdf) · Game AI Pro, ch. 41 · The Heat Vision System for Racing AI: A Novel Way to Determine Optimal Track Positioning (Nic Melder) · The 1-D map across a track that corridor steering borrows; background for Fray
- Optional · Ecosystem and simulation · Game AI Pro 360: Guide to Architecture, ch. 18 · Game AI Pro 2, ch. 11 · Smart Zones to Create the Ambience of Life (de Sevin, Chopinaud, Mars) · Waterholes as places that drive behaviour
- Optional · Decision-making · Game AI Pro 360: Guide to Character Behavior, ch. 11 · Game AI Pro 3, ch. 35 · Ambient Interactions: Improving Believability by Leveraging Rule-Based AI (Hendrik Skubch) · Small touches that make creatures feel alive
- Optional · Knowledge and perception · [Free PDF](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter05_Taming_Spatial_Queries_Tips_for_Natural_Position_Selection.pdf) · Game AI Pro Online Edition 2021, ch. 5 · Taming Spatial Queries: Tips for Natural Position Selection (Eric Johnson) · Oscillation, artificial boundaries and normalisation pitfalls when choosing positions such as flee points
- Optional · Navigation and steering · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter19_RVO_and_ORCA_How_They_Really_Work.pdf) · Game AI Pro 3, ch. 19 · RVO and ORCA: How They Really Work (Ben Sunshine-Hill) · The local avoidance Unreal's crowd systems build on; read if herds jostle

## M7 Balancing harness

- Recommended · Balancing · [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter10_AI-Driven_Autoplay_Agents_for_Prelaunch_Game_Tuning.pdf) · Game AI Pro Online Edition 2021, ch. 10 · AI-Driven Autoplay Agents for Prelaunch Game Tuning (Igor Borovikov) · Automated runs for tuning
- Recommended · Testing and reproducibility · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter40_Vintage_Random_Number_Generators.pdf) · Game AI Pro 3, ch. 40 · Vintage Random Number Generators (Éric Jacopin) · Deterministic, reproducible runs
- Recommended · Testing and reproducibility · [Video](https://www.youtube.com/watch?v=H3B_C0qV3ok), slides ([Havok presentations](https://www.havok.com/presentations-and-sessions/)) · AI and Games Conference 2025 · Debugging Across Time and Platforms: The Power of Determinism (Richard Kogelnig) · Determinism as "absence of choice", end-state hashing as a regression test, snapshots plus inputs as time travel, the sources of non-determinism (fixed steps, seeds, hidden inputs, thread output order, fast-math). Input for the M7 reproducibility question; takeaways in docs/references.md, local copy in docs/sources/
- Optional · Balancing · [Free PDF](http://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter17_Game_Balancing_using_Genetic_Algorithms_to_Generate_Player_Agents.pdf) · Game AI Pro Online Edition 2021, ch. 17 · Game Balancing using Genetic Algorithms to Generate Player Agents (Kazuko Manabe and Youichiro Miyake) · Searching parameter space automatically
- Optional · Balancing · Slides · RimWorld: Contrarian, Ridiculous, and Impossible Game Design Methods (Tynan Sylvester) · Loss and recovery as part of the story: a crash followed by recovery counts as success. Five minutes

## M8 Simulation level of detail

- Essential · Scale and simulation LOD · Game AI Pro 360: Guide to Architecture, ch. 11 · Game AI Pro, ch. 14 · Phenomenal AI Level-of-Detail Control with the LOD Trader (Ben Sunshine-Hill) · The basis for budgeted tier selection
- Essential · Scale and simulation LOD · Game AI Pro 360: Guide to Character Behavior, ch. 10 · Game AI Pro 3, ch. 34 · 1000 NPCs at 60 FPS (Robert Zubek) · Scaling many simulated characters
- Essential · Scale and simulation LOD · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter37_Alibi_Generation_Fooling_All_the_Players_All_the_Time.pdf) · Game AI Pro, ch. 37 · Alibi Generation: Fooling All the Players All the Time (Ben Sunshine-Hill) · What off-screen creatures were doing when they reappear
- Essential · Scale and simulation LOD · Slides · GDC 2026 · Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2 (Petr Smrcek) · Pages 34–51: three LODs, a far tier that selects behaviour without running the trees, budget-based tier selection with hysteresis, staged switching. Pages 15–31: the KCD1 failure of putting LOD inside the behaviour tree
- Recommended · Scale and simulation LOD · [Free PDF](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter36_Breathing_Life_into_Your_Background_Characters.pdf) · Game AI Pro, ch. 36 · Breathing Life into Your Background Characters (David “Rez” Graham) · Cheap behaviour for distant characters
- Recommended · Scale and simulation LOD · Slides · GDC 2015 · Massive Crowd on Assassin's Creed Unity: AI Recycling (François Cournoyer, Antoine Fortier) · Pages 7–13, 24–26 and 31–43: low-res, puppet and autonomous states, a pool of actors re-dressed on promotion, stable ids instead of pointers. Read before promotion and demotion
- Recommended · Scale and simulation LOD · [Tutorial](https://dev.epicgames.com/community/learning/tutorials/JXMl/unreal-engine-your-first-60-minutes-with-mass) · Epic · Your first 60 minutes with Mass · Before the Mass spike
- Optional · Scale and simulation LOD · [Free PDF](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter02_Creating_the_Past_Present_and_Future_with_Random_Walks.pdf) · Game AI Pro 3, ch. 2 · Creating the Past, Present, and Future with Random Walks (John Manslow) · Plausible off-screen state
- Optional · Navigation and steering · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 13 · Game AI Pro 2, ch. 17 · Advanced Techniques for Robust, Efficient Crowds (Graham Pentheny) · If herds get large
- Optional · Navigation and steering · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 7 · Game AI Pro, ch. 23 · Crowd Pathfinding and Steering Using Flow Field Tiles (Elijah Emerson) · If many agents share destinations
- Optional · Navigation and steering · [Unreal docs](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/NavCorridor) · Unreal Engine API reference · NavCorridor plugin · Unreal’s navigation corridors, which Mass Navigation uses according to the Kogelnig talk; check before the Mass spike
- Optional · Navigation and steering · Slides · GDC 2023 · Living in Procedural Worlds: Creature Movement and Spawning in Nightingale (Arta Seify, Nathan Sturtevant) · UE5: an abstract graph over Recast, connected components for constant-time reachability, k-means placement of creatures. The reachability part also matters at M2, the placement part at M5

## M9 Showcase

- Essential · Animation · Slides · GDC 2016 AI Summit · On All Fours: Creating Realistic Quadruped Locomotion, slides 42–57 (Tobias Karlsson) · Spineflex instead of rotating a quadruped like a biped, a speed-dependent head lead, easing turns in at the front and out at the rear
- Recommended · Animation · Game AI Pro 360: Guide to Character Behavior, ch. 4 · Game AI Pro 2, ch. 36 · Realizing NPCs: Animation and Behavior Control for Believable Characters (Jeet Shroff) · Animation and behaviour working together, for the demo polish
- Recommended · Animation · [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 47–61 (Richard Kogelnig) · Path smoothing options (arc, spline, polyline with pure pursuit) so turns suit the animations
- Optional · Animation · [Free PDF](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter25_Animation-Driven_Locomotion_with_Locomotion_Planning.pdf) · Game AI Pro, ch. 25 · Animation-Driven Locomotion with Locomotion Planning (Jarosław Ciupiński) · Fitting animations to a refined path, if the showcase uses animation-driven movement
- Optional · Animation · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter20_Optimization_for_Smooth_Paths.pdf) · Game AI Pro 3, ch. 20 · Optimization for Smooth Paths (Mark Langerak) · Path smoothing in a corridor by convex optimisation, the technique Karlsson's talk uses
- Optional · Decision-making · [Free PDF](https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter01_The_Illusion_of_Intelligence.pdf) · Game AI Pro 3, ch. 1 · The Illusion of Intelligence (Steve Rabin) · Tricks that make behaviour read as intelligent, for the showcase

## Later, after version 1

- Optional · Navigation and steering · Game AI Pro 360: Guide to Movement and Pathfinding, ch. 24 · Game AI Pro 3, ch. 21 · 3D Flight Navigation Using Sparse Voxel Octrees (Daniel Brewer) · For flying creatures
- Optional · Navigation and steering · [Slides](https://github.com/rikogeln-havok/HavokAig26Presentation-stepping-off-the-shortest-path) · AI and Games Conference 2026 · Stepping off the shortest path, slides 85–100 (Richard Kogelnig) · Choice routing and via paths: several distinct routes to one goal, chosen by utility, for groups that should split up
- Optional · Navigation and steering · [GDC Vault](https://gdcvault.com/play/1035587/Game-AI-Summit-Navigating-Expansive) · GDC 2025 Game AI Summit · Navigating Expansive Worlds: Implementing Custom Large World Support in Unreal (Richard Kogelnig) · From the abstract only: navigation data for very large Unreal worlds without stutters or memory blow-ups, traversal analysis, cluster graphs and global region pruning. For a showcase world larger than version 1's; the cluster graph may also bear on the reachability check that Unreal lacks a public query for (M2). Found by Enrique 2026-11-25; not the 2025 determinism talk

## Follow-ups, not reviewed yet

- Optional · Scale and simulation LOD · [Talk](https://gdcvault.com/play/1015405) · GDC 2012 · Off the Beaten Path: Non-Traditional Uses of AI, Ben Sunshine-Hill's LOD segment · The supplied "Motion Blobs" file is Chris Jurney's Kinect segment of the same session; the part worth watching is Sunshine-Hill's
- Optional · Decision-making · [Talk](https://www.gdcvault.com/play/1021848/building-a-better-centaur-ai) · GDC 2015 · Building a Better Centaur: AI at Massive Scale (Dave Mark, Mike Lewis) · Mostly covered by Graham 2024 and Lewis
- Optional · Navigation and steering · Book · Artificial Intelligence for Games, steering chapter (Ian Millington, John Funge) · The steering reference Pentheny cites, including the seek-as-force correction
- Optional · Navigation and steering · Paper · AIIDE 2019 · Pathfinding and Abstraction With Dynamic Terrain Costs (Nathan Sturtevant et al.) · The abstraction behind Nightingale's navigation graph
- Optional · Navigation and steering · Talk · AI and Games Conference 2026 · Navigation in Kingdom Come: Deliverance (Matěj Marko) · Navigation in a large open world; video due on the conference's channel
- Optional · Groups and herds · Talk · AI and Games Conference 2026 · From NPCs to Armies: An Introduction to Crowd Simulation for Games (Piotr Gieroba) · Crowd simulation basics; video due on the conference's channel

Ben Sunshine-Hill, Best Practices for Character Navigation (GDC 2026), is listed under M2.

## Not relevant to this project
Racing (except Melder’s heat vision chapter, listed under M6), Kinect and depth-camera tracking (Jurney's segment of Off the Beaten Path, GDC 2012), shooter combat, RTS and strategy search (MCTS, minimax), narrative and analytics chapters, and grid pathfinding optimisations that Unreal's NavMesh already covers.

## Game AI Uncovered (CRC Press, print and ebook only)

Volume Three's full contents were checked on Routledge (https://www.routledge.com/Game-AI-Uncovered-Volume-Three/Roberts/p/book/9781032532561); grades come from titles and the publisher's blurb, not a read. Volumes One and Two: no full contents found online; partial listings mention an Unreal AI framework for Hood: Outlaws and Legends and NPC tethering (Volume One), and decision-making architectures and automated testing with AI planning (Volume Two), which would be worth checking if you have the books.

- Recommended · Decision-making · Book · Game AI Uncovered 3, ch. 16 · Character Utility Behaviour Graph (David Wooldridge) · Utility-based behaviour selection, for M2 goal scoring
- Recommended · Navigation and steering · Book · Game AI Uncovered 3, ch. 19 · Creature Navigation in the Air and on the Ground (Jason Lok Heng Chin) · Creature ground locomotion, for the M2 adapter
- Recommended · Debugging and tools · Book · Game AI Uncovered 3, ch. 20 · Debug: Identifying and Presenting Useful Information (Dale Green) · M3 debugger presentation
- Recommended · Architecture · Book · Game AI Uncovered 3, ch. 6 · Creating Characters Using Components (John Reynolds) · Component-built characters, for M4 species as data
- Recommended · Testing and reproducibility · Book · Game AI Uncovered 3, ch. 9 · Automated Testing for All Developers (Matthias Siemonsmeier) · Test workflow, for M2 world tests and M7
- Recommended · Ecosystem and simulation · Book · Game AI Uncovered 3, ch. 15 · AI Spawning Fundamentals (Bruno Rebaque) · Spawn and despawn mechanics for births, deaths and M8 tier changes; not a population-keeping spawner
- Optional · Architecture · Book · Game AI Uncovered 3, ch. 14 · Behaviour Engine and Language: A Heterogeneous State Machine System (Eric S. Le Saux) · Possibly relevant to the M2 executor
- Optional · Animation · Book · Game AI Uncovered 3, ch. 11 · Animation-Driven Behaviour (Johan Holthausen) · Possible link between locomotion and animation
- Optional · Architecture · Book · Game AI Uncovered 3, ch. 21 · Not All AIs Are Made the Same (Tobias Karlsson) · Possibly per-species variation
- Optional · Navigation and steering · Book · Game AI Uncovered 3, ch. 12 · JP-DRS: Jump-Point Directed Recursion Search (Paul Roberts) · Path search variant; background only
- Optional · Navigation and steering · Book · Game AI Uncovered 3, ch. 4 · A Simple 3D Waypoint Grid in Eve: Valkyrie (Allan Bruce) · Only if creatures ever need 3D paths

## Recordings to check later

Talks whose recording was not available or not found on 2026-11-25. Check again when the related milestone starts.
- Ben Sunshine-Hill, Best Practices for Character Navigation (GDC 2026): GDC Vault recording not accessible yet (M2)
- AI and Games Conference 2026 talks (all seen in person by Enrique; transcripts to be added when the videos are public): Kogelnig, Stepping off the shortest path; Marko, Navigation in Kingdom Come: Deliverance; Gieroba, From NPCs to Armies; Erode Mani, SCUM's wildlife; Orkin, narrative planning with HTNs; Seth, cognitive models; Moya García, perception and reaction at scale; Brown, climbing navigation; Fray, test automation workshop
- Kogelnig, Debugging Across Time and Platforms (AI and Games 2025): https://www.youtube.com/watch?v=H3B_C0qV3ok (M7; link found by Enrique 2026-11-25; Claude worked from the slides, the talk is not watched yet)
- Matěj Marko, Combining GOAP and MBTs (KCD2): GDC Vault page found; a full talk video may also exist (M1)
- Vehkala and Merrill, Out of Sight, Out of Mind (GDC 2014), GDC Vault: https://gdcvault.com/play/1020590/Out-of-Sight-Out-of (M3; Claude has read the slides, Enrique has not seen the talk yet)

## AI and Games Conference 2026 (London, 10–11 November 2026)

Enrique attended the event, so every 2026 talk counts as seen, including Kogelnig's, Marko's and Gieroba's listed earlier. Enrique will add the video transcripts when they are public; takeaways are recorded in docs/references.md then. Programme: https://www.aiandgamesconference.com/ (talk pages at /schedule/<title-slug>/). Recordings are due on the conference's YouTube channel; none was verified on 2026-11-25. Grades come from titles. The 2025 programme was not found online (the site shows only 2026, and YouTube blocked automated access); Enrique to send the 2025 playlist.

- Recommended · Ecosystem and simulation · Talk · AI and Games 2026 · The Making of SCUM's Wildlife: Scaling AI for a Live Multiplayer Game (Jayanth Erode Mani, Splash Damage) · Wildlife AI across many creatures (M4, M5, M8)
- Recommended · Planning · Talk · AI and Games 2026 · I Plan to Tell You a Story: Narrative Planning with HTNs (Jeff Orkin, Bitpart AI) · F.E.A.R.'s planner author on planning over world state today (M1)
- Recommended · Decision-making · Talk · AI and Games 2026 · From Utility AI to Computational Cognition: Building Believable NPCs with Cognitive Models (Shammi Seth, Heriot-Watt University) · Beyond utility scoring of needs (M2)
- Recommended · Knowledge and perception · Talk · AI and Games 2026 · Perception and reaction systems for large amounts of NPCs (Alejandro Moya García, Grip Studios) · Perception and reactions at scale, for fleeing and LOD (M6, M8)
- Optional · Navigation and steering · Talk · AI and Games 2026 · Climbing Up The Walls: Navigation for Characters That Defy Gravity (Chris Brown, Kythera AI) · Navigation beyond ground NavMesh, after version 1
- Optional · Testing and reproducibility · Workshop · AI and Games 2026 · Creating test automation feedback loops with agents and GameDriver (Andrew Fray, Automated AF) · Automated game testing (M7)

Kogelnig's, Marko's and Gieroba's 2026 talks are listed earlier in this map. All 2026 talks are on the "Recordings to check later" list until their videos and transcripts are out.
