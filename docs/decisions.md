# Decision log

- 2026-10-28: Build it as an Unreal plugin, structured so it could ship on Fab. The selling decision waits for the gate after M7.
- 2026-10-28: The planner core is its own module that depends only on Core, so it is unit-testable and portable to your own engine.
- 2026-10-28: C++ first. New behaviour comes from subclassing; Blueprint exposure is deferred.
- 2026-10-28: The planner reasons over discrete facts. Continuous needs only drive which goal is chosen.
- 2026-10-28: Version 1 supports ground creatures on NavMesh only, behind a locomotion interface.
- 2026-10-28: The first example ecosystem follows Sebastian Lague’s (plants, rabbits, foxes) and starts simple. The hospital scenario is not used.
- 2026-10-28: Actions are stateless structs with per-agent instance data, StateTree-style, so one species asset can serve every agent.
- 2026-10-28: Code follows your coding standards: Epic’s standard plus your rules (const by default, minimal reflection, no needless components or Tick, validation that doesn’t crash the editor).
- 2026-10-28: The GOAP project stays as a read-only reference. The plugin starts fresh on UE 5.7.
- 2026-10-28: EcoPlanner depends on Core, CoreUObject and GameplayTags, but not Engine. Portability to my own engine is dropped. The module boundary and fast tests without a world are what matter. Search still runs on bitsets internally. Engine can be added later if a concrete need appears. Replaces the Core-only entry above.
- 2026-10-28: Side quest S (planner in my own engine) is dropped from the plan.
- 2026-10-28: The plugin targets UE 5.8 (started on 5.8.4) instead of 5.7. The legacy GOAP port stays on 5.7 as a read-only reference.
- 2026-10-28: Host project is `EcoSimHost` (C++, blank). The plugin lives in `Plugins/EcoSim` and stays self-contained so it can be split into its own repo later. Sample content will be a separate `EcoSample` plugin (decide for real at M6).

Add new decisions here (date, decision, why).
  - 2026-10-28: The planner uses regressive A* (from the goal's desired state back to the current state), as in F.E.A.R. and Shadow of Mordor; forward search is the HTN style and what the course port did. Trade-off: distance costs and procedural checks are evaluated against the current world, not a simulated future one, so actions recheck preconditions when they start. A forward variant for benchmarking is optional.
- 2026-10-30: Stay inside Unreal for now. Module dependencies are not restricted for portability; a module avoids a dependency only when there is a concrete reason such as testability (EcoPlanner without Engine).
- 2026-10-30: Editor-only code (asset validation, asset actions, population graphs) lives in its own `EcoSimEditor` module of type `Editor`, so it never ships in packaged builds.
- 2026-10-30: Module dependencies start in `Public` and move to `Private` when it is clearly better, to be reviewed at the end of a later milestone. For now `EcoSim` exposes EcoPlanner publicly.
- 2026-10-30: The plugin is `CanContainContent: false`. The framework has no assets; sample content lives only in `EcoSample`.
- 2026-10-30: Modules with no startup logic use `IMPLEMENT_MODULE(FDefaultModuleImpl, …)` and no module class; the "no empty stubs" rule needs no exception.
- 2026-10-30: `docs/plan.md` is the source of truth for progress. Claude Code ticks tasks with the completion date; planning chats update the tracker page from it after a sync.
- 2026-11-04: Core logic stays in C++ and behaviour is built from data. Blueprint subclassing is allowed as a secondary extension point, never the focus. Because Blueprint can't derive from USTRUCT actions, it would need a UObject-based wrapper like StateTree's Blueprint tasks (optional M4 task). Refines the "Blueprint exposure is deferred" entry above.
- 2026-11-04: Visual and debug tools (Gameplay Debugger category, graphs, overlays) may be generated with Claude; I write the systems they display. ImGui vs Gameplay Debugger and Slate is a spike in M3.
- 2026-11-04: Actions can be written in C++ or Blueprint, StateTree-style: planning data (preconditions, effects, cost) stays in the lightweight USTRUCT, and a wrapper runs a UObject-based Blueprint action for the execution logic. A required M4 task. Replaces the "secondary extension point" entry above.
- 2026-11-04: C++ actions are stateless. Blueprint actions are stateless by default too: one shared object per species asset, as with anim notifies, with per-agent state only in instance data, helper nodes to read and write it, and a validator that warns about mutable Blueprint variables. Why: no per-agent UObjects (flat GC and memory cost as agent counts grow), one model for the executor, and trivially copyable state for simulation LOD and save/load. Accepted cost: clunkier Blueprint authoring and no latent nodes, which matters less because actions only request primitives (move, animate, use a resource). Per-agent instancing as an opt-in per class (like GAS's instancing policy) is reconsidered in M4, based on the usability test. Refines the Blueprint entry above.
- 2026-11-04: Debug tools use only Unreal's systems (Gameplay Debugger, Visual Logger, Slate). No ImGui: an external plugin is a dependency the plugin would ship with. Replaces the M3 ImGui spike above.
- 2026-11-15: Planner tests use the classic automation macros (`IMPLEMENT_SIMPLE_AUTOMATION_TEST`) inside EcoPlanner, because `AutomationTest.h` lives in Core and the module stays Engine-free. CQTest is an extension of the same `FAutomationTestBase` (not a replacement; nothing is deprecated) but depends on Engine, so it is used from M2 for tests that need a world, in EcoSim or a test module. Revisit if the classic macros become a burden.
- 2026-11-04: Watch Blueprint's future in UE6 (Verse). Nothing to do now; keep the Blueprint layer a thin wrapper around C++ so it can be swapped, and revisit when UE6's direction is clear.
- 2026-11-04: Genetics is part of the core plan, no longer optional. Traits become per-agent data in M4, genes with inheritance and mutation arrive with births in M5, the M7 recorder measures trait drift, and M8 preserves gene distributions across simulation tiers.
- 2026-11-04: No fixed agent-count target. The M8 benchmark measures what the simulation sustains, and that number is used as a selling point if it is strong.