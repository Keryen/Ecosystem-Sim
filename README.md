# EcoSim

EcoSim is an Unreal Engine 5.8 plugin for ecosystem simulation. Creatures choose their own behaviour from what they need, a goal-oriented action planner works out how to get it, and populations rise and fall from those choices rather than from spawn scripts.

The first example world follows Sebastian Lague's [Coding Adventure: Simulating an Ecosystem](https://www.youtube.com/watch?v=r_It_X7v-1E): plants, rabbits and foxes.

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

Nobody wrote that sequence; it falls out of the actions available. These two cases are among the planner's automated tests.

## How it works

```mermaid
flowchart LR
    Needs["Needs<br/>hunger, thirst, fear"] --> Goal["Goal selection<br/>most urgent need wins"]
    Goal --> Planner["Planner<br/>cheapest action sequence"]
    Planner --> Executor["Executor<br/>move, animate, use"]
    Executor --> World["World<br/>resources, populations"]
    World --> Needs
```

- **Facts, not numbers, in the planner.** The planner reasons over true-or-false facts named by GameplayTags and stored as one bit each. Continuous needs only decide which goal is worth pursuing.
- **Species are data.** A species is one data asset: needs, goals, actions, diet, threats, life cycle. New actions are small C++ structs or Blueprints and appear in every species asset.
- **Every decision is explainable.** The Gameplay Debugger shows each creature's needs, the goal it chose, its plan, and why the alternatives were rejected.
- **The world keeps going off-screen.** Simulation state lives outside the actors, so distant creatures can be simulated cheaply, down to a tier with no actor at all.
- **Species evolve.** Traits such as speed and sense range are inherited from both parents with small mutations.

The design in more depth is in [docs/architecture.md](docs/architecture.md).

## Requirements

- Unreal Engine 5.8.4
- Visual Studio 2026 with the *Game development with C++* workload
- Git LFS

## Build

1. Clone the repository with Git LFS installed.
2. Run `GenerateProjectFiles.bat`.
3. Open `EcoSimHost.sln` and build `EcoSimHostEditor` (Development Editor, Win64).

The batch files expect the engine at `C:\Unreal Engine\UE_5.8`; edit `ENGINE_DIR` at the top of each if yours is elsewhere.

## Tests

```
RunTests.bat                    all EcoSim tests
RunTests.bat EcoSim.Planner     a subset, by name prefix
```

Builds the editor, runs the automation tests headless and exits non-zero on any failure. The same tests are listed in the editor under *Tools › Session Frontend › Automation*.

## Repository layout

| Path | Purpose |
|---|---|
| `Plugins/EcoSim/Source/EcoPlanner` | The planner: facts, world state, actions, search. No dependency on the Engine module, so it is tested without a world |
| `Plugins/EcoSim/Source/EcoSim` | Creatures, the world subsystem, species assets, debugger category |
| `Plugins/EcoSim/Source/EcoSimEditor` | Editor-only tools: asset validation, population graphs |
| `Source/EcoSimHost` | Minimal host project that loads the plugin |
| `docs` | Architecture, decisions, plan and reading notes |

## References

- Jeff Orkin, *Three States and a Plan: The A.I. of F.E.A.R.* (GDC 2006): the planner's design.
- Peter Higley, Chris Conway and Éric Jacopin, *GOAP: Ten Years of AI Programming* (GDC 2015): Shadow of Mordor and Tomb Raider in practice.
- Sebastian Lague, *Coding Adventure: Simulating an Ecosystem*: the first example world.

## Author

Enrique Gonzalez Rodriguez ([Keryen](https://github.com/Keryen))
