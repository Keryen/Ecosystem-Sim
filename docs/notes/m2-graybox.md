# M2.11 Graybox test: one rabbit keeps itself alive

Settled on 2026-12-24: Enrique took Option 1 on all six questions. Builds on m2-needs.md, m2-executor.md, m2-wander.md, m2-costs.md and m2-plan-checks.md. Sources checked by Claude on 2026-12-24: Skarupke, Automated AI Testing (re-read in full); Thompson's write-up of automated testing at Rare, part 4 (Masella's GDC 2019 talk itself was not checked: only its abstract could be opened); the UE 5.9 source of CQTest and Functional Testing.

## Design note (what and why)

- M2 is done when one creature runs for 30 simulated minutes without getting stuck or starving. Every part of that exists except one: no built-in action lowers a need, so today only a programmer can make a rabbit drink.
- This task adds that action, sets up one rabbit that explores, drinks, eats and rests, and tests it in a world, first in short scenarios and then for the 30 minutes.
- The short scenarios come first because they say what broke; a long run only says that something did (Skarupke, section 7). The long run is kept because it is the milestone's own condition.
- The same rabbit is then watched on screen, where three choices left open until now can be made (below).

## The rabbit

| Need | Seconds To Desperate | Goal (weight) | Plan |
|---|---|---|---|
| Thirst | 120 | Drink (10) | Go To Water, Drink |
| Hunger | 240 | Eat (10) | Go To Food, Eat |
| Fatigue | 480 | Rest (1) | Rest, where it stands |
| None | | Explore (0.2) | Wander |

The numbers are the guide's own examples; everything else stays at its default. With the default threshold of 0.5 it should drink about every minute, eat every two and rest every four, so 30 minutes hold about 25 drinks, 13 meals and 7 rests.

## What happens in each situation

| Situation | What the rabbit does |
|---|---|
| A need passes its threshold while it explores | Leaves Wander at the next re-score and deals with the need |
| Hunger passes its threshold while it drinks | Finishes the drink, then eats, unless hunger becomes clearly more urgent than thirst was when it began |
| It is interrupted while it drinks | Keeps what it has drunk; Hydrated stays false, so it comes back |
| No water in range | Explores, and goes to water once some is within Sense Range |
| Its plant disappears while it walks to it or eats | Ends the plan without a failure and goes to another plant (M2.8) |
| Two needs are past their thresholds | The more urgent goes first, then the other |

Only drinking, eating and resting themselves are new; the rest is built and has world-free tests. The scenarios check that it holds together in a world.

## Rules for the new action

1. One action type, **Relieve Need**, serves drinking, eating and resting (Question 1). With Target Kinds it works on a target; without, where the creature stands.
2. While it runs, the need falls at a steady rate instead of growing. It uses `FEcoNeedState::SetRate`, which exists for this and nothing used before: `Start` keeps the rate the need had (`GetRate`) and sets the falling one, `End` gives the first back, however the action ended. No arithmetic each frame, and it cannot run forever because a need grows faster than it is relieved.
3. It succeeds when the need reaches **Done At**. The existing check still applies: an action that makes a need's Satisfied Fact true must leave the need below its threshold.
4. It fails with `NeedMissing` if the creature does not have the need, and the log warns each time. Checking the settings before play waits for M4's validation (review of M2.11.1, Question 1; Enrique).
5. It does not accept a new target: once it drinks, it finishes (m2-plan-checks.md, rule 3).
6. It changes nothing in the target. Water and plants do not run out in M2 (Question 3).

## What the engine already does

- **CQTest**: waits measured in real time (`FWaitUntil` compares `FDateTime::UtcNow`), so 30 simulated minutes would take 30 real ones unless time is sped up. `FMapTestSpawner` opens a map and starts Play In Editor; `FActorTestSpawner` makes a world without a navigation system.
- **Functional Testing**: a test is an actor placed in a map (`AFunctionalTest`), with a time limit in the world's time; `AFunctionalAITest` can wait for the NavMesh. It needs a map asset, and it also runs at the game's speed.
- **Our own `FNavMeshTestWorld`** (M2.9) builds ground, a NavMesh and a world in code, and ticks at 30 frames per simulated second as fast as the computer can. Wander's test simulates at least 12 seconds in 0.11 s with the world's setup, so 30 minutes should take about 15 seconds or less. Measured in M2.11.3: 12 s with nothing else running, up to 53 s beside other builds.
- Random points come from `FMath::FRand`, which `FMath::RandInit` seeds.

## Settings and debug view

| Setting | What it does | Default |
|---|---|---|
| **Need** | The need it lowers. | None |
| **Seconds To Relieve** | Seconds to bring the need from desperate (1) to satisfied (0). The mirror of the need's Seconds To Desperate. | 5 |
| **Done At** | The need's value at which it is done. | 0 |

Label names each use (Drink, Eat, Rest). The debug view needs nothing new: it shows the action by its Label, and the need's value falling.

## Pieces

- M2.11.1 Relieve Need: the action, its world-free tests, its guide section.
- M2.11.2 Scenarios: the rabbit in code, and four short tests with upper limits in simulated time: it drinks; it finds water that appears while it explores; it finishes its drink while hunger passes its threshold; it goes to another plant when its own disappears.
- M2.11.3 Thirty minutes: the long run (Question 5), and how the slow tests are run (Question 6).
- M2.11.4 On screen: the same rabbit on a local map. To look at there: whether a failed goal may interrupt a Wander early (m2-plan-checks.md, Question 4); a creature spawned in the air, which reads `OffNavMesh` (open-questions.md); whether Sense Range (20 m) and the rabbit's rhythm look right; whether the short wait after a target fails looks like hesitation (decisions.md, 2026-12-24).
- M2.11.5 Another target at once: after a failure blamed on a target, the goal goes for another target or way in the same update (m2-blocked-targets.md). Added after M2.11.4.

## What was seen on screen (M2.11.4, 2026-12-24)

Four local maps (tooling-unreal-mcp.md), in a separate copy of the project at 452841b, with a temporary log of each action's start.

- **Rhythm** (`Rabbit`, the ground of the 30 minutes): it drinks every minute, eats every two and rests at four, for about 2.6 s each time. It stands still 63 % of the time, in pauses of 1 to 3 s, and walks at 6 m/s, the Character's default speed. Nothing to change in the plugin.
- **Sense Range** (`RabbitThirsty`, the only water 30 m away and the plant 60 m from it): it finds the water while it explores and goes to it from 20 m. After drinking it wanders off and does not know the water any more: its thirst reaches 1.00 with the water 47.8 m away. A longer range only moves that distance; what is missing is a memory (open-questions.md).
- **Spawned in the air** (`RabbitsFalling`, eight thirsty rabbits from 1 to 30 m): only Explore fails, with `OffNavMesh`, every half second. Drink does not: in the air the agent cannot tell which water it can reach, so it has no target. Each one goes to the water within half a second of coming near the ground, some just before they land.
- **After a target fails** (`RabbitBlockedPlant`, the nearest plant behind a wall the NavMesh does not know): no hesitation, but something else. In the half second Eat waits, Explore starts a Wander in a random direction, which then stops for the other plant; in two of four runs it walked against the same wall.
- **A failed goal behind a Wander** (`RabbitsFalling`, four of the eight walks stopped once from outside): those four wander beside the water for 30 s, their thirst rising from 0.62 to 0.87, while the others drink within 3 s. Nothing in the graybox stops a walk by itself; a Blueprint that stops the movement, or gives the AI Controller another one, does.

The last two were settled the same day (Enrique; decisions.md). A failed goal still may not interrupt a Wander early. The next target is tried at once (M2.11.5): on the same map, in two runs, the rabbit turns from the wall straight to the other plant, with no Wander between.

## Left out

- Water and plants that run out and grow back, and how much a plant feeds: M5's resources.
- A Gameplay Effect while it drinks, as Move To Target has while it walks: with the first animation that needs it. One property when that comes.
- Resting in a burrow, foxes, more than one rabbit: M6.
- The rabbit as a species asset: M4. Until then the test and the map each set it up.

## Questions (settled: Option 1 on all six)

**Question 1. What lets the rabbit drink, eat and rest?**
- Option 1 (Claude's lean): one built-in action in the plugin, Relieve Need. It is the "use a resource" primitive the architecture names, and designers can build a whole living creature without code. In M5 it also takes from the resource.
- Option 2: three built-in actions, Drink, Eat and Rest. Clearer names in the list, but the same code three times until they differ in M5.
- Option 3: an action only the tests have. The least work, but the plugin still cannot make a creature that drinks, and the map in M2.11.4 cannot be set up by a designer.

**Question 2. How is its speed set?**
- Option 1 (Claude's lean): Seconds To Relieve, as in the table. It reads like the need's own setting, and is exact, as the need stops growing meanwhile.
- Option 2: relief per second, as the guide's C++ example does. The need keeps growing underneath, so a relief slower than the growth would never end.

**Question 3. Does water or food run out in M2?**
- Option 1 (Claude's lean): no. One scenario removes a plant to check that case. Regrowth needs the rules M5 will design.
- Option 2: a plant disappears after a meal and another appears elsewhere. The rabbit would move around more, but by a rule written only for this test.

**Question 4. What are the world tests written with?** (plan.md and decisions.md, 2026-11-15, say CQTest.)
- Option 1 (Claude's lean): our own test world, as the 71 locomotion tests. It is the only one that runs 30 minutes in seconds, it can be reviewed in a diff, and the plugin gains no dependency. It changes the 2026-11-15 decision.
- Option 2: CQTest on a small map. The engine's own tool with ready-made waits, but limited by real time, and it needs a map asset.
- Option 3: Functional Testing on a map. Setup in content, as Skarupke prefers, so designers can see and change it. Worth another look when species are assets (M4).

**Question 5. What makes the 30-minute run pass?**
- Option 1 (Claude's lean): no need ever reaches 0.65 (1 until 2026-12-25: decisions.md); no plan fails or is stopped on the way; each of Drink, Eat and Rest finishes at least once in every 10 minutes, and none of them ends unfinished; and the rabbit never stays 15 seconds in one place. The last two catch a rabbit that lives but is stuck: in a loop, or standing still. Run with one fixed random seed, so that a failure can be repeated. (The stopped plan, the unfinished ones and the 15 seconds were added on 2026-12-24, after the reviews of M2.11.3 and M2.11.4: decisions.md.)
- Option 2: the same with several seeds. It finds more, and costs about 15 s for each. Easy to add if the first run finds problems.

**Question 6. When do the slow tests run?**
- Option 1 (Claude's lean): they get their own prefix, `EcoSim.Scenarios`. RunTests.bat's default stays as it is, since its world tests are fast (71 in about 2 s), and the scenarios run once at the end of each piece, next to the full suite. It needs one line in CLAUDE.md.
- Option 2: split by world or no world, as plan.md says. The fast set would then lose the locomotion tests, which cost almost nothing.
