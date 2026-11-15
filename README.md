# EcoSim

An ecosystem simulation plugin for Unreal Engine 5.8. Species are data assets, every creature's decisions come from a GOAP planner you can inspect in the debugger, and the world keeps living when the player isn't looking.

A Behavior Tree or StateTree is a hand-authored script of what to do. EcoSim instead gives a creature needs, goals and actions, lets it work out its own plan, and lets populations rise and fall from those choices. Offspring inherit their parents' traits with small mutations, so species adapt over generations. The first example world follows Sebastian Lague's: plants, rabbits and foxes.

Full brief, goals and glossary: [docs/brief.md](docs/brief.md).

## Status

Milestone **M1, planner core**: a small, tested C++ planner with no engine dependencies beyond Core, CoreUObject and GameplayTags. M0 (groundwork: plugin skeleton, audit of the previous GOAP port, brief, coding standards) closed on 2026-11-13.

- Milestones and progress: [docs/plan.md](docs/plan.md)
- Session log: [docs/status.md](docs/status.md)
- Decisions and why: [docs/decisions.md](docs/decisions.md)

This is a side project, roughly one session a week. Portfolio first, built so it could ship on Fab; that decision comes at a gate after M7.

## How it works

- **The planner reasons over discrete facts**: a GameplayTag-indexed bitset. Continuous needs (hunger, thirst) only decide which goal wins, through utility scoring with hysteresis. The search is regressive A*, from the goal's facts back to the current state, as in F.E.A.R. and Shadow of Mordor.
- **Actions are stateless structs** stored in the species asset; per-agent runtime data lives in instance data, as in StateTree. Execution runs through a few primitives: move, animate, use a resource.
- **Ecological state lives in plain structs** owned by a world subsystem; actors are views onto it. That is what makes simulation LOD and off-screen life possible.
- **Every decision is explainable** from the Gameplay Debugger.

Details and code sketches: [docs/architecture.md](docs/architecture.md).

## Layout

```
Plugins/EcoSim/
  EcoSim.uplugin
  Source/
    EcoPlanner/     runtime; facts, actions, A* search, plan cache; unit-tested without a world
    EcoSim/         runtime; agent component, world subsystem, data assets, debugger category
    EcoSimEditor/   editor; asset validation, asset actions, population graphs
Source/EcoSimHost/  the host project (empty C++ project that mounts the plugin)
docs/               brief, plan, architecture, decisions, references, notes and plans per task
```

Sample content (plants, rabbits, foxes) will live in a separate `EcoSample` plugin.

## Building

Requirements: Unreal Engine 5.8.4 and Visual Studio 2022 with the C++ game development workload.

1. Clone with Git LFS installed (`git lfs install` once; binary assets are LFS-tracked).
2. Run `GenerateProjectFiles.bat`, or right-click `EcoSimHost.uproject` and choose *Generate Visual Studio project files*.
3. Open `EcoSimHost.sln` and build the `EcoSimHostEditor` target (Development Editor, Win64).

Both batch files assume the engine at `C:\Unreal Engine\UE_5.8`; edit `ENGINE_DIR` at the top if yours is elsewhere.

## Tests

`RunTests.bat` builds the editor target and runs the `EcoSim.*` automation tests headless (`UnrealEditor-Cmd` with `-nullrhi`), then prints each result and exits non-zero on any failure. Pass a filter as the first argument to run a subset, for example `RunTests.bat EcoSim.Planner.Registry`. The same tests appear in the editor under *Tools › Session Frontend › Automation*.

Planner tests are plain automation tests inside `EcoPlanner`: pure calls with no world, each meant to run in under 10 ms. Tests that need a world will use CQTest from M2 on.

## Conventions

[docs/coding-standards.md](docs/coding-standards.md): Epic's standard plus a few house rules (const by default, minimal reflection, every `UPROPERTY` commented, no stub code in commits). Reading per milestone: [docs/reading-map.md](docs/reading-map.md); key takeaways from talks and chapters: [docs/references.md](docs/references.md).

## Author

Enrique Gonzalez Rodriguez ([Keryen](https://github.com/Keryen)), with a showcase world planned with Samuel Baltasar, technical game designer.
