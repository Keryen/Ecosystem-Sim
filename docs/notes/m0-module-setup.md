# M0: plugin and module setup

## Design note (what and why)

- One plugin, `EcoSim`, with three modules. A module is the unit Unreal compiles, links and loads, so module boundaries are dependency boundaries.
- `EcoPlanner` (Runtime) holds facts, actions and the A* search. It depends on Core, CoreUObject and GameplayTags but not Engine, so its tests run without a world and nothing in it can reach for actors or components.
- `EcoSim` (Runtime) holds the agent component, world subsystem, data assets and base actions. It depends on EcoPlanner, never the other way round.
- `EcoSimEditor` (Editor) holds asset validation, asset actions and graphs. Type Editor keeps it out of packaged builds, so runtime code can never depend on editor-only modules by accident.
- All modules use the Default loading phase. Nothing needs to exist before the engine finishes starting, and `Build.cs` dependencies already order loading between our own modules.
- Modules with no startup logic use `IMPLEMENT_MODULE(FDefaultModuleImpl, …)` and have no module class.
- Dependencies start Public and move to Private when a later milestone shows they should. `CanContainContent` is false; sample content goes in a separate `EcoSample` plugin.
