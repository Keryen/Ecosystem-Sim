# EcoSim

Ecosystem simulation for Unreal Engine 5.8. Define a species as data, give it needs, goals and actions, and let it decide for itself. Populations grow, hunt, flee, breed and die from those decisions, and the world keeps living when nobody is looking.

> **Status: in development.** The planner core is being built and the plugin is not yet usable in a project. Watch the repository for the first release.

## What it does

**Species are data.** A species is one data asset: its needs and how they change over time, the goals those needs drive, the actions it can take, what it eats, what it fears, and its life cycle. Adding a new species takes no code.

**Creatures plan.** Each creature chooses a goal by how urgent its needs are, then a GOAP planner finds the cheapest sequence of actions that reaches it. A thirsty rabbit that knows a river goes there and drinks; one that doesn't explores first. Behaviour is not scripted per creature; it falls out of the actions available and the state of the world.

**Everything is explainable.** For any creature, the Gameplay Debugger shows its needs, the goal it chose, the plan it is running, the step it is on, and why other goals and plans were rejected. "Why did it do that?" is answered without a breakpoint.

**Populations regulate themselves.** Plants regrow, water has capacity, creatures reserve what they are about to use so two foxes don't chase the same rabbit. Births and deaths come from the simulation, not from spawn scripts; population limits exist only as a safety net.

**Species evolve.** Traits such as speed, sense range and gestation time are genes: inherited from both parents, mutated slightly, and shaped by who survives.

**The world lives off-screen.** Distant or unseen creatures are simulated at lower cost, down to an abstract tier with no actor at all, so a region you left keeps changing while you are away.

## Extending it

- **Designers** create species assets and tune needs, goals, costs and ecological relations in the editor. Edit-time validation catches unreachable goals and missing effects before play.
- **Programmers** add behaviour by deriving a small action struct in C++, or by writing the action's logic in Blueprint. Either way the new action appears in every species asset. Actions are stateless; per-creature data lives in instance data, in the style of StateTree.
- **Movement** goes through a locomotion interface. Version 1 ships an adapter for ground creatures on NavMesh; other locomotion can be plugged in behind the same interface.

## Design in brief

- The planner reasons over discrete facts stored as a GameplayTag-indexed bitset and searches backwards from the goal, as in F.E.A.R. and Shadow of Mordor. Continuous needs only decide which goal wins.
- The planner is a standalone module with no dependency on the Engine module, so it is unit-tested without a world.
- Ecological state lives in plain structs owned by a world subsystem; actors are views onto it. That is what makes simulation LOD and off-screen life possible.
- Debug tooling uses only Unreal's own systems: Gameplay Debugger, Visual Logger and Slate. No third-party dependencies.

Design documents, decisions and references live in the `docs` folder.

## Requirements

- Unreal Engine 5.8.4
- Visual Studio 2022 with the *Game development with C++* workload
- Git LFS, for the binary assets in this repository

## Building from source

1. Clone the repository with Git LFS installed.
2. Run `GenerateProjectFiles.bat`, or right-click `EcoSimHost.uproject` and choose *Generate Visual Studio project files*.
3. Open `EcoSimHost.sln` and build the `EcoSimHostEditor` target (Development Editor, Win64).

`EcoSimHost` is a minimal host project; the plugin itself is in `Plugins/EcoSim`. The batch files assume the engine at `C:\Unreal Engine\UE_5.8`; change `ENGINE_DIR` at the top of each if yours is elsewhere.

## Running the tests

`RunTests.bat` builds the editor target, runs the automation tests headless and exits non-zero on any failure. Pass a filter as the first argument to run a subset, for example `RunTests.bat EcoSim.Planner`. The same tests appear in the editor under *Tools › Session Frontend › Automation*.

## Roadmap

1. Planner core with tests and benchmarks
2. One creature that keeps itself alive: needs, goal selection, plan execution, locomotion
3. Debug tools: Gameplay Debugger category, Visual Logger, decision history
4. Species as data assets, with validation and Blueprint actions
5. Ecosystem layer: resources, life cycle, genes, events
6. First ecosystem: plants, rabbits, foxes
7. Balancing harness: headless accelerated runs and population graphs
8. Simulation level of detail
9. Showcase world

## Author

Enrique Gonzalez Rodriguez ([Keryen](https://github.com/Keryen)). Showcase world in collaboration with Samuel Baltasar, technical game designer.
