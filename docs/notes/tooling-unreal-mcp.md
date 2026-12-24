# Tooling: Unreal MCP

Considered on 2026-12-07; in use since 2026-12-23, first for the on-screen checks (Enrique; CLAUDE.md).

**What it is.** UE 5.9 ships an experimental Model Context Protocol server (`Engine/Plugins/Experimental/ModelContextProtocol`, present and built in our engine) plus toolset plugins (`AllToolsets` or a chosen subset). With them, Claude Code can drive the open editor: place and edit actors, create and fill assets, run automation tests, and trigger Live Coding.

**Where it would help.**
- M6 graybox maps: placing water, plants, obstacles and starting populations, and redoing placements while tuning. This is grunt work CLAUDE.md already lets Claude generate freely.
- Filling species data assets in M4–M6 from values Enrique decides, including values tuned in the browser playground.
- Tests and compiles without closing the editor: `RunTests.bat` needs the editor closed; through MCP, Claude can Live Coding compile and run the EcoSim test groups in the open editor. Keep `RunTests.bat` as the headless reference run.
- Debug setup (M3): opening the Gameplay Debugger category and Visual Logger on a chosen agent to reproduce a report.
- M9 showcase with Samuel: level dressing with external assets.

**Where it must not be used.** Framework code and design (planner, executor, needs, ecosystem, genetics, LOD) stay pair-coded as CLAUDE.md says. MCP edits go to the editor, not to reviewable source, so anything that has to be understood line by line doesn't go through it.

**How it is set up.**
- In 5.9 `ModelContextProtocol` and `AllToolsets` are enabled by default, so neither `EcoSimHost.uproject` nor `EcoSim.uplugin` names them. Only the server is off by default.
- The per-user `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini` starts it with the editor (`bAutoStartServer=True`), and `.mcp.json` points Claude Code to it. Neither is in git.
- `Content/LocalChecks/` holds the maps for on-screen checks and is not in git. `DebugView`: a creature, a plant and water, with the tests' tags. `FailedTargets`: a plant behind a wall the NavMesh does not know, a far one, and one a script can move close. For M2.11 (what each shows is in m2-graybox.md): `Rabbit`, `RabbitThirsty`, `RabbitsFalling` and `RabbitBlockedPlant`.

**What to know for on-screen checks.**
- The Gameplay Debugger's text is drawn on a layer the capture tools leave out: capture the game window through Windows instead. `gdt.Enable 1` opens the debugger, `gdt.EnableCategoryName <name> 0` hides a category.
- The editor slows down in the background; `bThrottleCPUWhenNotForeground` in its performance settings turns that off. Put it back afterwards.
- After changing a NavMesh Bounds Volume from a script, run `RebuildNavigation`. For a few seconds after a map loads the engine refuses it (`AsyncLoadLock`, only a warning in the log), so ask again until the NavMesh is there.
- A script cannot load a map or build its NavMesh while a play session runs: stop it first.
- To check while others build the project, open a separate copy with `-ModelContextProtocolPort=<port>`, so that neither the binaries nor the port collide.

**Risks.** What the server sends is Licensed Technology under the Unreal EULA (section 6(e)), so it must not be used as training input for a model; the editor logs this at each start. Any program on this computer can reach the server while the editor is open, and its tools can run Python. It's experimental, so expect API changes between engine versions. Editor edits aren't always undoable, so save before and after bulk changes. Assets changed through MCP still need Enrique's review in the editor before they're committed (LFS).
