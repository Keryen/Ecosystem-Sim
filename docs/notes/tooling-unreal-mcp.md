# Tooling: Unreal MCP (considered, deferred)

2026-12-07. Not adopted yet; revisit when M6 starts (graybox map), or earlier if running tests with the editor open would save time.

**What it is.** UE 5.8 ships an experimental Model Context Protocol server (`Engine/Plugins/Experimental/ModelContextProtocol`, present and built in our engine) plus toolset plugins (`AllToolsets` or a chosen subset). With them, Claude Code can drive the open editor: place and edit actors, create and fill assets, run automation tests, and trigger Live Coding.

**Where it would help.**
- M6 graybox maps: placing water, plants, obstacles and starting populations, and redoing placements while tuning. This is grunt work CLAUDE.md already lets Claude generate freely.
- Filling species data assets in M4–M6 from values Enrique decides, including values tuned in the browser playground.
- Tests and compiles without closing the editor: `RunTests.bat` needs the editor closed; through MCP, Claude can Live Coding compile and run the EcoSim test groups in the open editor. Keep `RunTests.bat` as the headless reference run.
- Debug setup (M3): opening the Gameplay Debugger category and Visual Logger on a chosen agent to reproduce a report.
- M9 showcase with Samuel: level dressing with external assets.

**Where it must not be used.** Framework code and design (planner, executor, needs, ecosystem, genetics, LOD) stay pair-coded as CLAUDE.md says. MCP edits go to the editor, not to reviewable source, so anything that has to be understood line by line doesn't go through it.

**How to enable (host project only).**
1. Enable `ModelContextProtocol` and `AllToolsets` in `EcoSimHost.uproject`, never in `EcoSim.uplugin`, so plugin users never depend on an experimental engine plugin.
2. Auto-start the server through the per-user `Saved/Config/WindowsEditor/EditorPerProjectUserSettings.ini` (`bAutoStartServer=True`), which stays out of git.
3. Generate `.mcp.json` from the editor console (`ModelContextProtocol.GenerateClientConfig ClaudeCode`). Decide whether to commit it; it only holds a localhost URL.

**Risks.** It's experimental, so expect API changes between engine versions. Editor edits aren't always undoable, so save before and after bulk changes. Assets changed through MCP still need Enrique's review in the editor before they're committed (LFS).
