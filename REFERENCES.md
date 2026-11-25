# References

The talks, papers and book chapters that shaped EcoSim's design. This is a curated list of the most important ones, not everything that was read, and it changes as the plugin grows. Every entry links to where the work is published; no copies are distributed with this repository.

## Planning

- Jeff Orkin, [*Three States and a Plan: The A.I. of F.E.A.R.*](https://gdcvault.com/play/1013394/Three-States-and-a-Plan) (GDC 2006). The planner as A* over world states with actions as edges, and execution through a few simple states.
- Peter Higley, Chris Conway and Éric Jacopin, [*Goal-Oriented Action Planning: Ten Years Old and No Fear!*](https://www.gdcvault.com/play/1022019/Goal-Oriented-Action-Planning-Ten) (GDC 2015). Regressive search from the goal, as in Middle-earth: Shadow of Mordor; small fact sets; targets chosen outside the planner.
- Éric Jacopin, [*Optimizing Practical Planning for Game AI*](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter13_Optimizing_Practical_Planning_for_Game_AI.pdf) (Game AI Pro 2, ch. 13). World states as bitsets, actions without variables, and search budgets.
- Nathan R. Sturtevant, [*Introduction to Search for Games*](https://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter22_Introduction_to_Search_for_Games.pdf) (Game AI Pro 2, ch. 22). Search beyond pathfinding: storing the chain of actions rather than copies of states, and no allocations during search.
- Amit Patel, [*Introduction to A\**](https://www.redblobgames.com/pathfinding/a-star/introduction.html) (Red Blob Games). The mechanics of the search.

## Testing and determinism

- Malte Skarupke, [*Automated AI Testing: Simple tests will save you time*](https://www.gameaipro.com/GameAIProOnlineEdition2021/GameAIProOnlineEdition2021_Chapter01_Automated_AI_Testing_Simple_tests_will_save_you_time.pdf) (Game AI Pro Online Edition 2021, ch. 1). Small, fast tests that run without a world.
- Richard Kogelnig, [*Debugging Across Time and Platforms: The Power of Determinism*](https://www.havok.com/presentations-and-sessions/) (AI and Games Conference 2025). The same request always produces the same plan.

## Debugging

- Mika Vehkala and Bill Merrill, [*Out of Sight, Out of Mind: Improving Visualization of AI Info*](https://gdcvault.com/play/1020590/Out-of-Sight-Out-of) (GDC 2014). Record small events and the inputs to each decision, so any past decision can be re-run and shown in full.

## Needs and goal choice

- David "Rez" Graham, [*An Introduction to Utility Theory*](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf) (Game AI Pro, ch. 9). Scoring which need becomes the goal.
- Richard Evans, [*Modeling Individual Personalities in The Sims 3*](https://www.youtube.com/watch?v=DVMs5_B611E) (GDC 2010). Tiered motive weights, so survival outranks everything else.

## Ecosystem and simulation

- Sebastian Lague, [*Coding Adventure: Simulating an Ecosystem*](https://www.youtube.com/watch?v=r_It_X7v-1E). The first example world: plants, rabbits and foxes.
- Tarn Adams, [*Simulation Principles from Dwarf Fortress*](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter41_Simulation_Principles_from_Dwarf_Fortress.pdf) (Game AI Pro 2, ch. 41). Keeping a simulation interesting rather than merely complex.

## Simulation level of detail

- Petr Smrcek, [*Supporting Thousands of NPCs in Kingdom Come: Deliverance 1 and 2*](https://gdcvault.com/play/1035718/Supporting-Thousands-of-NPCs-in) (GDC 2026). Simulating distant characters cheaply and without visible jumps.
- Ben Sunshine-Hill, [*Alibi Generation: Fooling All the Players All the Time*](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter37_Alibi_Generation_Fooling_All_the_Players_All_the_Time.pdf) (Game AI Pro, ch. 37). Making off-screen state believable when a creature comes back into view.
