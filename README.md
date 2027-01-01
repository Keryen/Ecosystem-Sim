# EcoSim

> **In development.** One creature works today: it chooses goals from its needs, plans its actions, walks to food and water, and shows its reasoning in Unreal's Gameplay Debugger. The ecosystem is planned, and so are species data assets, Blueprint actions, Visual Logger recording, the editor tools, off-screen simulation and the example world. The features below describe the finished plugin.

EcoSim is a C++ plugin for Unreal Engine 5.9 that simulates ecosystems. Creatures choose their own behaviour from what they need, a goal-oriented action planner works out how to get it, and populations rise and fall from those choices rather than from spawn scripts. The included example world has plants, rabbits and foxes.

**Try it in your browser:** the [ecosystem playground](https://keryen.github.io/Ecosystem-Sim/) is a sandbox for balancing a woodland food web. Small marks on the map show what the animals are doing; pick one to follow it, replay the latest kills in slow motion, and see in the charts how populations, food and causes of death change. Then change the rules and numbers, or run one of the six experiments, and watch what keeps predators and prey alive. Its animals use a deliberately simple decision rule, not EcoSim's planner.

<p>
  <img src="docs/media/playground-map.png" width="49%" alt="The playground's world map in pixel art under a banner with the season and the number of animals: rabbits, mice, deer, boars, foxes and wolves among grass, shrubs, browse and ponds, with small marks for eating, drinking, hunting and fleeing, and each population beside the map">
  <img src="docs/media/playground-populations.png" width="49%" alt="The playground's charts: a pixel-art landscape for the season above one large graph of the six populations, with a drought shaded and the key moments listed below">
</p>

## Features

- A goal-oriented action planner, in its own module.
- A creature component and a world subsystem that updates creatures on a time budget.
- Species data assets: needs, goals, actions, diet, threats, life cycle and inheritable traits.
- Editor tools: species asset validation and population graphs.
- A sample ecosystem with plants, rabbits and foxes, in a separate plugin.

## How it works

![How a creature decides: it chooses a goal from its needs, plans the cheapest chain of actions, runs the plan, and moves and animates through an adapter. Every step reads and writes one plain struct of agent state per creature, owned by the world subsystem; the actor only holds a handle to it. Species data is copied in when a creature is added, and the Gameplay Debugger reads the state.](docs/media/decision-loop.svg)

*How a creature decides. Colours show where each part lives: the planner module, the runtime, Unreal, or the designer's data.*

- **Facts, not numbers, in the planner.** The planner reasons over true-or-false facts named by GameplayTags and stored as one bit each. Continuous needs only decide which goal is worth pursuing.
- **Species are data.** A species is one data asset: needs, goals, actions, diet, threats, life cycle. New actions are small C++ structs or Blueprints and appear in every species asset.
- **Every decision is explainable.** The Gameplay Debugger shows each creature's needs, the goal it chose, its plan, and why the alternatives were rejected.
- **The world keeps going off-screen.** Simulation state lives outside the actors, so distant creatures can be simulated cheaply, down to a tier with no actor at all.
- **Species evolve.** Traits such as speed and sense range are inherited from both parents with small mutations.

## Example

A rabbit's actions, as the planner sees them:

| Action | Needs | Makes true | Cost |
|---|---|---|---|
| Explore | | KnowsWater | 5 |
| GoToWater | KnowsWater | AtWater | 2 |
| Drink | AtWater | Hydrated | 1 |

The rabbit is thirsty, so its goal is `Hydrated`. The planner searches backwards from the goal: `Drink` makes `Hydrated` true but needs `AtWater`; `GoToWater` gives `AtWater` but needs `KnowsWater`. It stops as soon as the remaining needs are already true.

- A rabbit that knows where water is gets `GoToWater → Drink`, cost 3.
- One that doesn't gets `Explore → GoToWater → Drink`, cost 8.

![Two rabbit plans for the same goal, Hydrated: Explore, GoToWater, Drink for a total cost of 8 when the rabbit does not know where water is, and GoToWater, Drink for a total cost of 3 when it does. The planner searches backwards from the goal.](docs/media/rabbit-plans.svg)

Nobody wrote that sequence; it falls out of the actions available. These two cases are among the planner's automated tests.

## Debugging decisions

Press the apostrophe key during Play In Editor to open the Gameplay Debugger, then select a creature. The EcoSim category shows its needs, the winning goal and the scores of the others, the current plan with the action being executed, the targets it chose, and why its last plan failed or was stopped. The Visual Logger records the same information over time, so a decision can be replayed after the fact.

## Performance and tests

The planner's benchmark, measured on 2026-12-29:

| Case | What it measures | Time per plan | Plans per second |
|---|---|---|---|
| 20 actions | An easy search: a plan of at most three actions, among random ones | 0.85 µs | 1,180,000 |
| 100 actions | The same kind of search, with 100 actions to choose from | 1.8 µs | 552,000 |
| Species-like, three needs | A plan of six actions that covers thirst, hunger and rest together, from 14 actions like an animal's | 20 µs | 49,900 |
| Species-like, far targets | The same goal when walking costs more, which makes the search try more steps | 27 µs | 37,200 |

The first two show how the search grows with the number of actions. The last two are deliberately hard, since a goal usually covers one need. The times are for the search alone, without scoring goals or choosing targets.

Measured on one thread of an Intel Core i9-9900K (3.6 GHz) under Windows 10, in a Development build of the Unreal Engine 5.9 editor. Each time is the best of five rounds of 1,000 searches.

On the same date all 453 automated tests passed. 444 are fast tests of the planner, needs, goals, actions, targets and movement; some compare the planner with an exhaustive search on 200 random problems. The other nine are scenarios with one rabbit in a test world, the longest for 30 simulated minutes. [Running the tests](#running-the-tests) has the commands for the tests and the benchmark.

## Documentation

The [user guide](docs/guide/README.md) is where to start:

- [Designer guide](docs/guide/designer/README.md): building agents in the editor without code, starting with a first agent (species, needs, goals, actions, movement and targets).
- [Programmer guide](docs/guide/programmer/README.md): extending EcoSim in C++ or Blueprint, and reading an agent from your own code.
- [Debugging guide](docs/guide/debugging/README.md): the in-game debug view and what each part means.

## Requirements

- Unreal Engine 5.9
- Visual Studio 2026 with the *Game development with C++* workload and the MSVC v14.50 toolset (Epic bans v14.51, the toolset of Visual Studio 18.10, for a compiler bug that corrupts memory)
- Git LFS

## Build

1. Clone the repository with Git LFS installed.
2. Run `GenerateProjectFiles.bat`.
3. Open `EcoSimHost.sln` and build `EcoSimHostEditor` (Development Editor, Win64).

The batch files read the engine folder from the `UE_ROOT` environment variable: set it to the UE 5.9 folder that contains `Engine` (for example `C:\Program Files\Epic Games\UE_5.9`).

## Running the tests

```
RunTests.bat                    the fast tests (EcoSim.Planner, EcoSim.Needs, EcoSim.Agents, EcoSim.Goals, EcoSim.Actions, EcoSim.Targets, EcoSim.Locomotion)
RunTests.bat EcoSim.Scenarios   one rabbit living in a test world, for up to 30 simulated minutes
RunTests.bat EcoSim.Benchmark   the planner and creature benchmarks (slow by design)
RunTests.bat EcoSim             everything
```

Builds the editor, runs the automation tests matching the name prefix headless, and exits non-zero on any failure. Benchmarks report their timings in `Saved/Logs/AutomationTests.log` (lines starting `EcoBenchmark`). The same tests are listed in the editor under *Tools › Session Frontend › Automation*.

## Repository layout

![EcoSim's modules: EcoSimEditor uses EcoSim; EcoSim uses EcoPlanner and the Unreal Engine modules; EcoPlanner uses only Core, CoreUObject and GameplayTags. The sample ecosystem, EcoSample, is its own plugin and uses EcoSim.](docs/media/modules.svg)

| Path | Purpose |
|---|---|
| `Plugins/EcoSim/Source/EcoSim` | Creatures, the world subsystem, species assets, debugger category |
| `Plugins/EcoSim/Source/EcoSimEditor` | Editor-only tools: asset validation, population graphs |
| `Plugins/EcoSim/Source/EcoPlanner` | The planner library: facts, world state, actions, search. No dependency on the Engine module, so it is tested without a world |
| `Plugins/EcoSample` | The sample ecosystem: plants, rabbits and foxes |
| `Source/EcoSimHost` | Minimal host project that loads the plugins |
| `docs/guide` | The user guide, for designers and programmers using EcoSim |
| `docs/playground` | The browser ecosystem playground, published to GitHub Pages |
| `docs` | The development record: architecture, decisions, plan and reading notes |

For how EcoSim is built, read the [architecture](docs/architecture.md): the modules, the planner, how actions are written, and how simulation state is kept outside the actors. [References](REFERENCES.md) lists the talks, papers and books behind the design.

## Project status

EcoSim is under active development. The public API and the species asset format may change between versions; release notes describe what changed and how to migrate.

Feedback and bug reports are welcome.

## Author

Enrique Gonzalez Rodriguez ([Keryen](https://github.com/Keryen))

## Third-party software

None. The plugin uses only Unreal Engine modules.

## License

Not chosen yet. Until a license is added, all rights are reserved.
