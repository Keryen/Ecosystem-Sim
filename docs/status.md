# Session log

Newest first. Keep the last ~10 entries; older ones are summarised at the bottom.

## 2026-12-07

**Done**
- M2 executor, piece 1 (bf9be83): `FEcoAgentState::UpdateSatisfiedFacts` sets a need's satisfied fact false once the value reaches its threshold and reports the change once; a goal whose required facts all hold scores 0 (`bIsMet`), shown in the debugger as "met"; a fallback with no required facts is never met and idles. 7 tests, mutations caught. Designer guide: new Actions page (facts, the 64-fact limit, starting facts, exclusive groups), satisfied facts on Needs, met goals and Required Facts on Goals.
- Planning-chat audit of b506625..d29fb81 settled with Enrique: fallback goals and the threshold edges (m2-executor.md points 20-21, in decisions.md under 2026-12-06), tooltip examples, the guide pages above, and a benchmark re-run after the M1 search fixes, with no regression.
- Project settings and the project-file hook (52dc992): `.claude/settings.json` denies `git push` and turns off attribution; `regenerate-project-files.ps1` tested by hand (eight silent cases, three regenerating, one failing build) and seen firing live in the session.
- Ecosystem playground added to `docs/playground/` (767b46b): a self-contained browser page from the planning chat (woodland food web, simple decision rule, batch tests across seeds). Reviewed before committing: no network access or `eval` of input, preset names escaped, pasted setup codes reduced to known numeric settings; the page mounts in headless Edge. The README's Node check was not run (Node is not installed here).
- GitHub Pages workflow (4fa2f51): `.github/workflows/playground-pages.yml` uploads only `docs/playground`, on pushes to master touching it or by hand. Action majors checked against their GitHub releases: checkout v7, configure-pages v6, upload-pages-artifact v5, deploy-pages v5.
- No plugin code changed by the playground or the workflow.

**Decisions** (also in decisions.md)
- Project settings block `git push` and attribution; a hook regenerates the project files.
- The playground is published on GitHub Pages through its own workflow, so only `docs/playground` is public as a web page; the rest of `docs/` stays repository-only.

**Open questions** (for planning)
- Whether README.md links the playground: Enrique is deciding.
- `docs/playground/ui.js` says "artifact links can't carry settings themselves", which reads oddly on GitHub Pages.
- Carried over: as in the entry below.

**Next task**
- M2 executor, piece 2: subsystem wiring (threshold check, `EcoPlanExecution::Tick`, `UpdateIfDue`, planning on goal change, an empty plan counting as the goal met) with audit points 3 and 4.

**Numbers**: 147 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 34 agents (11 store, 16 planning, 4 component, 3 debug), 17 goals (4 definition, 13 selection) and 13 actions (8 execution, 5 action). Benchmark re-run after the M1 search fixes: 20 actions 1.22e+06 plans per second, 50 actions 7.86e+05, 100 actions 5.92e+05.

## 2026-12-06 (session spanning 2026-12-04 to 2026-12-06)

**Done**
- `EcoPlanExecution::Tick` committed (f9ef029), no longer in review: starts or ticks the running action, chains finished actions in the same frame, applies effects on success, discourages the goal on failure and requests a re-score when a plan ends; `EcoGoals::RequestEvaluation`; `FEcoActionResult::Failed` ensures a reason. 8 execution tests and 1 action test, mutations caught.
- Planning-chat audit of 48d04e7..b31a819, items 2-6, settled with Enrique (m2-executor.md points 14-18). Built so far:
  - Unknown ids: a fact past the 64-fact limit stays in its action or goal as `INDEX_NONE`, making it unusable instead of easier (632a147, 1 test).
  - Exclusive groups as parent tags on the component; `Build` registers every fact, then the groups, then expands false effects (b506625, 3 tests, two mutations caught).
  - Starting facts on the component, and each need's `SatisfiedFact` and `SatisfiedThreshold` on its definition, set when a creature is added; facts no action or goal mentions are ignored; two starting facts in one exclusive group fire an ensure, which is audit point 4c (d66c7ea, 5 tests, five mutations caught).
- Still to build from those items: End(Aborted) on removal with the re-entry guard; `AddReferencedObjects` for action definitions and instance data; the creature's handle and the subsystem in the action context.
- Planning-chat audit of 48d04e7..b506625: point 1 (goal facts never become false again) decided with Enrique, below; point 2 is this entry; points 3 (one End when an action removes its own creature, abort or goal change from inside an action, clear `FailureReason` when a plan starts) and the rest of 4 (`IsValidIndex` in the executor's ensure, a parent tag left out of its own group) go into the subsystem wiring.
- Coding standards: a blank line after each `for`, `while` or `if` block followed by more code, applied across the plugin (ee85c54).
- Fresh-eyes reviewer: a project agent (`.claude/agents/fresh-eyes-reviewer.md`) that reads the code, README and guide before the decisions and notes. Its first run reviewed M1 (docs/audits/m1-fresh-review.md): ten findings, all confirmed against the code and triaged by Enrique. Fixed so far:
  - RunTests.bat reported success when the editor crashed; it now checks the exit code, the final log line and found versus passed counts. Its old "no tests matched" check could never fire, since this engine version does not write the line it searched for (20e4829).
  - A negative planning budget crashed the editor in `TArray::Reserve`; `Plan` now reads it as 0 with an ensure (1 test). Two stale comments and the M1 search note corrected (e85b6cc).
  - A depth cut counted actions whose child needs a fact both ways, so an impossible plan read as BudgetExhausted; now NoPlan (5e2f118, 1 test).
  - The trace records two rejections it missed: an action that undoes a needed fact, and a child needing a fact both ways (2 tests, two mutations caught).
  - Every finding triaged "now" is fixed; findings 3, 4, 5, 6 and 8 are scheduled (audit record).
- Tracker playground tab and its population finding: see the planning-chat entry below.

**Decisions** (also in decisions.md)
- Goal facts become false again through needs: a need names a satisfied fact and a threshold given as a need value; the subsystem sets the fact false at the threshold and only actions set it true; a goal already met scores 0; an empty plan counts as the goal met, with no re-score request; the crossing is checked during each creature's update, and Graham's min-heap waits for M8's profiling (m2-executor.md point 19).
- Each milestone closes with a fresh-eyes review before the quiz; Claude checks every finding against the code, and the triage goes in docs/audits/.
- Blank line after each `for`, `while` or `if` block (docs/coding-standards.md).

**Open questions** (for planning)
- From the M1 review, scheduled: a species-like benchmark and dominance pruning, and what the world check receives (context-costs task); float equality in cost ties (context-costs task); a compiled planning domain with private search internals (M4); freezing the registry once groups exist.
- Carried over: what stabilises the ecosystem (M5/M7, from the playground finding); goal selection mode (M6); context costs and plan candidates (context-costs task); fact budget per species; brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2 executor: the threshold check during each creature's update and the 0 score for a goal already met, then the subsystem wiring with audit points 3 and 4.

**Numbers**: 140 tests passing: 70 planner (8 registry, 5 world state, 36 search, 4 regression, 4 scratch, 9 trace, 4 cursor), 13 needs (8 state, 5 definition), 31 agents (11 store, 13 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 13 actions (8 execution, 5 action). Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-04 (planning chat: tracker playground)

**Done**
- Playground tab added to the tracker artifact: a browser sandbox of the plants, rabbits and foxes world with a deliberately naive placeholder brain (flee if a fox is in sight, otherwise the most urgent need wins), for balancing needs and population dynamics. Its code is the artifact's own `playground.js`, loaded the first time the tab opens by a `renderPlayground`/`ensurePlayground` loader in `index.html`.
- CLAUDE.md, under "Current status": tracker syncs keep the loader and never rewrite or remove `playground.js`.
- No planner or runtime code changed.

**Decisions** (also in decisions.md)
- The balancing playground is a tab in the tracker artifact, in its own file, not a separate artifact.

**Open questions** (for planning)
- Finding, not a decision: in the naive sandbox, populations kept collapsing (foxes overshot and ate every rabbit) until two mechanics were added: rabbit refuges (burrows foxes cannot see into) and a mating urge that grows more slowly when hungry. With both, the default seed cycles for over an hour of simulated time. Question for M5/M7: what will stabilise EcoSim's ecosystem, given that population control is only a safety net?
- Carried over: as in the entry below.

**Next task**
- Unchanged: see the entry below.

**Numbers**: 119 tests passing at b31a819: 66 planner (8 registry, 5 world state, 34 search, 4 regression, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 23 agents (11 store, 5 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 4 actions; 128 with the executor piece in review. Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-04

**Done**
- Plan executor, in reviewed pieces:
  - `FEcoAction` contract and the Wait action (stateless USTRUCT: Start, Tick and End with a context and a result carrying a reason; per-creature instance data): 4 tests.
  - `FEcoAgentPlanning`: a creature's actions and goals turned into planner data when it is added, every tag becoming a fact; actions on the component as `TArray<TInstancedStruct<FEcoAction>>`, copied into `FEcoAgentDefinitions`: 5 tests.
  - Store fix: a creature added during the subsystem's tick crashed `AddAgent` (Find returns nothing until the loop ends); the store now staggers the first re-score when it creates the creature. 1 test, mutation caught.
  - `FEcoRunningPlan` (goal, cursor, started flag, instance data, failure reason) on each creature, and a test-only action that reports its lifecycle calls.
  - In review, not yet committed: `EcoPlanExecution::Tick` (start or tick the current action; on finish End, then effects and the next action in the same frame, or failure with discouragement; a re-score request when a plan ends) and `EcoGoals::RequestEvaluation`: 8 tests, five mutations caught. `FEcoActionResult::Failed` ensures a reason is given (1 test).
- Rename: `FEcoActionDef` → `FEcoPlanAction`, `FEcoGoal` → `FEcoPlanGoal`, `FEcoActionMasks` → `FEcoPlanActionMasks`, `EEcoPlanStatus` → `EEcoPlanSearchStatus`.
- README reordered with the user guide linked and an "In development" line; REFERENCES.md lists every reference applied so far and nothing ahead of use (YouTube links added for Jacopin's analytics talk and Subnautica 2); design-note headers name the decisions and sources only.
- Remote Control: `remoteControlAtStartup` set in the user settings; it works for terminal sessions (`claude --remote-control`), not the Visual Studio integration.
- Planning-chat audit of 48d04e7..b31a819: items 1 and 7 fixed; items 2-6 (removal and End(Aborted), garbage collection of action data, facts past the limit, exclusive groups, starting facts and the action context) answered with options, decisions pending.

**Decisions** (also in decisions.md)
- Naming: `FEcoPlan…` is what the planner reads, `…Definition` is what designers author; one-file helpers in anonymous namespaces.
- REFERENCES.md holds every applied reference, linked where possible, added in the commit that applies it.
- The README's one "In development" line changes only when a major part starts working.
- Executor: free functions in `EcoPlanExecution` with the state in `FEcoRunningPlan`; an action that finishes starts the next one in the same frame.

**Open questions** (for planning)
- Audit items 2-6, to decide before the subsystem wiring piece.
- Carried over: goal selection mode (M6); context costs and plan candidates (context-costs task); fact budget per species; brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2: the plan executor, next piece: wire `EcoPlanExecution::Tick` into the subsystem before goal re-scoring, plan when the chosen goal changes (shared scratch, NoPlan falling through the ranking) and abort the running action with End(Aborted), after deciding audit items 2-6.

**Numbers**: 119 tests passing at b31a819: 66 planner (8 registry, 5 world state, 34 search, 4 regression, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 23 agents (11 store, 5 planning, 4 component, 3 debug), 13 goals (4 definition, 9 selection) and 4 actions; 128 with the executor piece in review. Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-03

**Done**
- Needs design note (docs/notes/m2-needs.md), settled with Enrique: subsystem-owned need state with a handle in the agent component, a deficit from 0 to 1, evaluated when read from value, rate and time, one Unreal urgency curve.
- Needs code, in reviewed pieces:
  - `FEcoNeedState`: GetValue, Reduce, SetRate and GetSecondsUntil, no tick. 7 tests, six mutations caught.
  - `FEcoNeedDefinition` (USTRUCT): Need.* tag, seconds to desperate, starting value, urgency curve (linear 0-1 by default), designer tooltips. 5 tests, five mutations caught. EcoSim's CoreUObject, Engine and GameplayTags dependencies became public; project files regenerated after that Build.cs change and after each new source file (Build.bat -projectfiles).
  - `FEcoAgentStore` with generational `FEcoAgentHandle`s and `FEcoAgentState` (a creature's needs by tag): 4 tests, six mutations caught.
  - `UEcoSimSubsystem` (world subsystem owning the store; time is world time through `GetTimeSeconds`) and `UEcoAgentComponent` (adds the creature on BeginPlay, removes it on EndPlay, holds the handle; needs set on the component until the species asset exists): 2 world tests on `EcoSimTests::FTestWorld`, a test world modelled on CQTest's `FActorTestSpawner`; four mutations caught.
  - After the planning-chat audit: `Reduce` clamps to 0-1 (new test), const parameters in headers, "simulation time" wording, time to desperate in seconds (`SecondsToDesperate`, default 180 s).
  - RunTests.bat's default filter is now EcoSim.Planner+EcoSim.Needs+EcoSim.Agents (the fast tests).
- Goal selection, in reviewed pieces: `FEcoGoalDefinition` (tag, required facts, driving need, tiered weight); `EcoGoals` scoring (urgency × weight × inertia × discouragement, ties by goal order, buffer reused), choosing, staggered re-scoring; `FEcoGoalMemory` with one failure time per goal; definitions copied per creature; the subsystem became a tickable world subsystem re-scoring due creatures; the component gained Goals and GoalSelection. 16 new tests, mutations checked.
- Design note docs/notes/m2-goal-selection.md; highest score in M2, dual utility the first candidate in M6.
- User guide skeleton in docs/guide/ (designer, programmer, debugging indexes) and the designer Needs page.
- Designer Goals page.
- Minimal debug view, part one: the "EcoSim" Gameplay Debugger category shows the selected creature's needs and goal scores by tag name (`EcoDebug::DescribeAgent`, 3 tests); debugging guide page. Plan and running action come with the executor. A Rewind Debugger evaluation added to M3. Needs and goal-selection tasks ticked; Enrique will check the view in the editor once there is something to watch.
- Debug view goal lines coloured as in Subnautica 2's debugger: green for the current goal, orange for scored but not chosen, red for a score of 0.
- Plan executor design note settled (docs/notes/m2-executor.md): stateless `FEcoAction` with Start, Tick (a result with a reason) and an End that always runs; one instance-data struct per running action; the plan cursor in EcoPlanner; planning on goal change and when a plan ends, NoPlan through the goal ranking; effects applied on success; graceful abort; actions order adapters and poll handles.
- `FEcoPlanCursor` in EcoPlanner (Running, Completed, Failed; finished plans ignore later calls): 4 tests, five mutations caught.
- References:
  - Enrique read Graham's An Introduction to Utility Theory and Lewis's Choosing Effective Utility-Based Considerations; Claude re-checked the sections the needs note uses.
  - Graham's Efficient, Event-Based Simulations re-read by Claude for the needs note.
  - Ghallab, Nau and Traverso, Acting, Planning, and Learning: read by Claude (sections 1.1-1.2, 2.6, 3.3, 3.5, 24.2-24.3). The M2 search matches the book's definition of backward search; per-step regressed goals noted as an executor idea.
  - Jacopin's AI Planning Analytics talk watched by Enrique (a general survey); a few practical metrics noted from the transcript. Its pointers were checked: Epic's HTN debugger category (M2), Maisak's HTN plugin and GTPyhop (M3), Ridder's GDC 2021 talk (M7) added to the reading map.
  - New reading-map grade "Claude checks" for long code, book and plugin references.
  - For the executor, read by Claude: Côté (Enrique had read it), Anguelov and Ramsey (Enrique reads them offline), the Subnautica 2 talk from Enrique's transcript, and Brewer's 2013 trick segment from the planning chat's slide scrape. The Sims 3 talk moved to M3's reading; the GDC 2024 discouragements segment became optional.
- Docs-vs-docs audit from the planning chat: needs wording in plan.md and brief.md, KCD2 entries, usage rows for the utility chapters.

**Decisions** (also in decisions.md)
- The five needs decisions from m2-needs.md.
- Mutation checks stay manual; tests that confirm invalid setups are rejected keep being added.
- `Reduce` clamps to 0-1; the clock is world time behind one subsystem function; no default constructor on `FEcoNeedState` yet; time to desperate in seconds; no REFERENCES.md change for the needs design yet.
- An action's cost has an editor minimum of 0.01, the same floor as computed costs.
- Tasks are referred to by name, never by number.
- Goal selection: highest score after an inertia multiplier, staggered re-scoring, a fading discouragement; goal logic in plain functions; definitions copied per creature until M4; the evaluation reuses its buffer, no inline allocators until M8 measures.
- The minimal debug view is a Gameplay Debugger category; a Rewind Debugger track is evaluated against the Visual Logger in M3.
- The plan executor's design (see the note); the Gameplay Ability System is not used as the execution layer.

**Open questions** (for planning)
- Goal selection mode: highest score in M2; revisit weighted random or dual utility in M6 if behaviour looks mechanical. Also decide then whether creatures get a per-creature spread (starting-value range, jitter on rates).
- Context costs: lean is costs computed by the caller before the search from the current position. Also decide whether `IEcoWorldCheck` is still needed once one path query gives both cost and reachability.
- Plan candidates: decisions.md and architecture.md say one candidate per nearby resource, plan.md says candidates are roots of one search (Conway). Decide in the context-costs task, then align the docs.
- An exclusive group declared before its facts are registered silently drops them; fine while EcoSim registers all tags first.
- Fact budget: 64 facts per species; each exclusive group value costs one. Set each M2 species' budget in its first design note.
- Carried over: brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2: the plan executor, next piece: the `FEcoAction` base struct (planning data, Start, Tick and End with a result and reason, the instance-data hook) with a test action. The minimal debug view task stays open until the executor shows the plan and the running action.

**Numbers**: 104 tests passing: 66 planner (8 registry, 5 world state, 38 search, 4 scratch, 7 trace, 4 cursor), 13 needs (8 state, 5 definition), 12 agents (5 store, 4 component, 3 debug) and 13 goals (4 definition, 9 selection). Benchmark unchanged since 2026-12-02: 20 actions 1.20e+06 plans per second, 50 actions 6.96e+05, 100 actions 5.81e+05.

## 2026-12-02 (session spanning 2026-12-01 to 2026-12-02)

**Done**
- M2 reading for the action contract; design note docs/notes/m2-action-contract.md, settled with Enrique on 2026-12-01 and 2026-12-02.
- M2 task "Action contract, part 2", test-first, code by Claude in reviewed pieces:
  - `FEcoActionDef`: `PreconditionsTrue`, `PreconditionsFalse`, `EffectsTrue`, `EffectsFalse`, `Cost`, `bHasWorldCheck`, in that order. All test actions use designated initializers.
  - Search: nodes hold facts still needed true and still needed false (facts true now no longer drop out, which fixes the rabbit resting at the food); relevance, children, goal test and heuristic cover both; nodes needing a fact both ways are pruned; the state key is a struct (needed true, needed false, depth).
  - `FEcoFactRegistry::AddExclusiveGroup` and `GetExclusiveEffectsFalse`.
  - `IEcoWorldCheck` (EcoWorldCheck.h): nullable pointer in the request, asked only for flagged actions and only for children the search would add; `FailedWorldCheck` trace event; trace entries hold NeededTrue and NeededFalse.
  - Cost guard: costs of 0 or less are unusable, with a development `ensure`. The test uses Core's `FEnsureScope`, because an ensure logs about 20 error lines that expected-error filters cannot match.
  - Oracle: a third run with false preconditions and effects, overlaps included. Eight search mutations, each caught by at least one test.
- Benchmarks about 15-20% slower than M1, from the larger state key; not optimised (plan cache and speed are M8 questions).
- architecture.md aligned with the new action contract.

**Decisions** (also in decisions.md)
- False preconditions and effects, with exclusive groups in the registry; replaces the enum-facts question.
- Plan treats costs of 0 or less as unusable, with a development ensure; an unknown fact needed false counts as false.
- `IEcoWorldCheck` answers valid or not; no cache of its results in Plan.
- `FEcoActionDef` stays an aggregate with designated initializers; no convenience constructors.

**Open questions** (for planning)
- Context costs: lean is costs computed by the caller before the search from the current position, since a regressive search does not know where an action starts and the heuristic needs fixed costs. Also decide whether `IEcoWorldCheck` is still needed once one path query gives both cost and reachability.
- Plan candidates: decisions.md and architecture.md say one candidate per nearby resource, plan.md says candidates are roots of one search (Conway). Decide in the context-costs task, then align the docs.
- An exclusive group declared before its facts are registered silently drops them; fine while EcoSim registers all tags first.
- Fact budget: 64 facts per species; each exclusive group value costs one. Set each M2 species' budget in its first design note.
- Carried over: brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2: agent component and needs. Reading list with the matching "To consider in EcoSim" items, then the design note.

**Numbers**: 62 planner tests passing (8 registry, 5 world state, 38 search, 4 scratch, 7 trace). Benchmark (Development Editor): 20 actions 1.20e+06 plans per second (0.836 µs), 50 actions 6.96e+05 (1.438 µs), 100 actions 5.81e+05 (1.723 µs); scaling with 10/30/60 dead ends 1.531/5.925/17.97 µs; competition 3.132 µs.

## 2026-11-30

**Done**
- M1 quiz done in chat and reviewed. Worth re-reading before M2: the admissibility rule behind the heuristic, and what negative effects do to backward search.
- Docs-vs-code audit from the planning chat, all wording fixes, no decisions or code changed:
  - plan.md: M1 "Regressive A*" now names the scaled heuristic; M1 "Micro-benchmark" describes the performance-filtered tests instead of "measurement code behind a macro".
  - brief.md: "Fact" no longer mentions enum facts (an open M2 decision); goals renumbered 1-8.
  - decisions.md: two entries moved to Superseded: "Visual and debug tools may be generated… I write the systems they display" (replaced by the CLAUDE.md working agreement; generating debug tools freely is still the rule there) and "Watch Blueprint's future in UE6" (resolved by the 2026-11-27 wrapper decision).
  - notes/m1-planner-second-plan.md: benchmark wording, and the final count of 46 tests in the Outcome.
  - notes/m1-planner-tests.md: dated note that enum facts moved to M2.
  - notes/m1-regressive-search.md: dated pointers in the Heuristic and Open list bullets to the Settled updates.
  - plans/2026-11-26-m1-planner-second.md: an "As built" line under the title.
  - references.md: Red Blob note says the best-cost key is state and depth.

**Open questions** (for M2's design notes, raised by the audit)
- Plan candidates: decisions.md and architecture.md say "one plan candidate per nearby resource"; plan.md's context-costs task says candidates are seeded as roots of one search (Conway). `Plan()` takes one goal with a single root at cost 0, and in a regressive search all candidates share the goal facts while a target's cost sits in the first action to run. Decide in that task's design note, then align all three docs.
- Runtime costs: `FEcoActionDef::Cost` must be greater than zero but nothing enforces it. Distance-based costs can reach 0 at the resource; a zero cost makes the scaled heuristic 0 (still correct, but uniform-cost search), and a negative cost breaks optimality. Decide a floor for computed costs, and whether `Plan` should `ensure` positive costs in development builds.
- Procedural check: needs a hook in the request that keeps EcoPlanner Engine-free (an EcoPlanner-side interface or function reference that EcoSim implements).
- Negative effects or enum facts: either changes the search's assumptions (positive-only effect masks; facts already true dropping out). Extend the oracle test in the same task.
- Fact budget: 64 facts per species, and M5's perception bands each cost one. Set each M2 species' budget in its first design note.
- Module dependencies: decisions.md (2026-10-30) reviews Public dependencies "at the end of a later milestone". EcoSim gets its first real code in M2: review now or at the end of M2?
- Carried over: brief non-goals (save/load, multiplayer); genes blend or pick (M5); M7 reproducibility scope; M5 alertness stored or derived; M9 attention selector location; M2 graybox tests with CQTest or Functional Testing maps.

**Next task**
- M2 (One creature lives): reading list with the matching "To consider in EcoSim" items, then the first design note.

**Numbers**: 46 planner tests passing (5 registry, 5 world state, 27 search, 4 scratch, 5 trace). Benchmark unchanged since 2026-11-27: 20 actions 1.23e+06 plans per second, 50 actions 8.61e+05, 100 actions 6.84e+05 (latest run after the retrospective fixes).

## 2026-11-27

**Done**
- M1 finishing plan (docs/plans/2026-11-26-m1-planner-second.md) complete, written by Claude in reviewed pieces:
  - 2.1 Audit regressions: one test per M0 audit bug, each mutation-checked where a faithful mutation exists.
  - 2.2 Determinism: same request twice is identical; equal-cost ties go to the node created first, documented on `Plan`.
  - 2.3 Reusable scratch: `Plan(Request, Scratch)` reuses caller-owned buffers; plans use an inline array of 8.
  - 2.4 Search trace: `FEcoPlanTrace`, development-only (`ECOPLANNER_WITH_TRACE`), ids only. At Enrique's suggestion the scratch became a plain struct in EcoPlanTypes.h, with no friend struct or private namespace.
  - 2.5 Benchmark: `EcoSim.Benchmark.Search.*`, outside the fast suite (`RunTests.bat EcoSim.Benchmark`).
  - 2.6 Oracle test, added at Enrique's request: 200 seeded random domains checked against an exhaustive forward search, plus a forward replay of each plan.
- Final review by a fresh reviewer: no bugs in the production code. Two scratch tests could not fail for the bugs they guard (open-list leak, kept capacity); both strengthened and mutation-checked. Deferred minors are in the progress record.
- Three design improvements from a retrospective, test-first: the heuristic is scaled by the cheapest cost per effect (fractional costs stay cheapest; a second oracle run uses fractional costs); unknown fact ids are unreachable instead of silently satisfied; equal-cost ties prefer fewer actions. Each new test failed first for its reason.
- Product direction from Enrique: designers are the main users, programmers extend (simple changes in Blueprint, complex ones in C++). Added an audience section and an "easy to use and extend" goal to docs/brief.md; a user guide in docs/guide/ grown feature by feature from M2; a minimal live debug view in M2; the M4 Blueprint wrapper stays.
- All M1 tasks ticked in docs/plan.md, with wording matching what was built. M1 is complete; the M1 quiz runs in chat next.
- Testing practice, at Enrique's suggestion: all test data lives inside each test, with ids (up to 63), action order and costs varied; the shared test header holds only generic helpers. Unity builds stay on.
- EcoPlanner moved back from `Source/Libraries/` to `Source/`. decisions.md split into current and superseded decisions. README test commands corrected (the default run is the planner tests, not everything); architecture.md and CLAUDE.md describe the planner as built.
- Skarupke read by Enrique; takeaways, checked notes and the UE equivalents (CQTest `Until`/`StartWhen` with time-outs, Functional Testing maps) in docs/references.md.
- Task numbering: implementation plans are numbered within a milestone and tasks get sub-numbers, always with the name (M1 core plan 1.1–1.4, M1 finishing plan 2.1–2.6).

**Decisions** (in docs/decisions.md)
- No plan cache in M1; revisit in M8's performance benchmark with the demo running (the benchmark domains are easy, so 1 µs mostly measures per-call overhead).
- EcoPlanner lives in `Source/`, next to the other modules.
- Unity builds stay on; test data inside tests, uniquely named helpers only.

**Open questions**
- Brief non-goals still to confirm: save/load and multiplayer.
- Genes: blend parents' values or pick one parent per trait? Decide in M5.
- M7 reproducibility: movement included or simulation state only? Settle in the M7 design note.
- M5 alertness: stored levels that decay, or derived from facts and needs each time? Settle in the M5 design note.
- M9: where would an attention selector live, given the one-agent-component rule?
- M2 graybox tests: CQTest scenario tests or Functional Testing maps? Decide in that task's design note.

**Next task**
- M1 quiz in chat, then M2 (One creature lives): reading list and the first design note. In M2's executor design note: the world subsystem owns one scratch and passes it to every plan.

**Numbers**: 46 planner tests passing (5 registry, 5 world state, 27 search, 4 scratch, 5 trace). Benchmark (Development Editor, `/fp:precise`; minimum of 5 × 1000 plans; about 10% spread between runs): 20 actions 1.39e+06 plans per second (0.720 µs), 50 actions 9.29e+05 (1.076 µs), 100 actions 7.56e+05 (1.323 µs); scaling with 10/30/60 dead ends 1.276/4.605/14.66 µs; competition (4 goal facts × 5 producers) 2.358 µs.

## 2026-11-26

**Done**
- M1 Task 4 started. Orkin (planner section), Sturtevant, Jacopin and Red Blob re-read before applying them. Jacopin states in writing that GOAP searches backwards from the goal (p117), now the source note on the regressive-A* decision; one overstatement in our Jacopin notes fixed (Tomb Raider and Deus Ex "sometimes" used forward search). Red Blob's goal test on pop and re-push on a cheaper path shaped the design.
- Design note docs/notes/m1-regressive-search.md: node = unsatisfied goal facts as a uint64 mask plus parent, action, G and depth; heap open list ordered by F with ties to the older node; best-cost map used for lookups only; goal test on pop; the three endings; walking parents from the found node already gives execution order.
- Code written by Claude at Enrique's request, reviewed by Enrique and committed (02496a5): EcoPlanSearch.h/.cpp (`EcoPlanner::Plan`), `FEcoWorldState::GetBits()`, search tests, and a shared test header (EcoPlannerTests.h) holding only the test flags, because adding a third test file made the unity build merge the files and per-file copies collided. One test file per class: the search tests use fact ids directly (the registry has its own tests), so only the registry tests define GameplayTags. Project files regenerated. Comments cut down and stripped of references to other modules, the sample and milestones (new rule in docs/coding-standards.md). An audit found that keying the best-cost map by mask alone let a cheaper but deeper path hide a plan that fit MaxDepth; fixed by keying on (mask, depth), with a regression test (DepthLimitKeepsShallowerPlan). Tests then added for multi-fact goals, exact depth and node budgets, a dead end at MaxDepth (NoPlan, not BudgetExhausted) and invalid goal ids; the two-case tests were split, one case per test. All 26 tests pass.
- AI and Games Conference 2025 programme (London, 3–4 November 2025) added from the planning chat's review: 13 reading-map entries graded from abstracts and chapter titles (Recommended: Jacopin's planning analytics M1, Muñoz Gallego's Subnautica 2 behaviour trees M2, Rodríguez Codes's living-world recipe book and Petrov's KCD2 perception M5, Weusten's Avatar NPC management M8), the Recommended ones also in the plan's Reading lists; Smrček's 2025 video added to his GDC 2026 entry; Weusten and Shaw on "Recordings to check later". Claude Code checked that all 11 video links open the named talks. Reading map: 134 graded entries. The channel has 25 of the 32 sessions and no 2025 playlist; the 7 unpublished talks were not found by channel or global search on 2026-11-26.
- Reviewed and not relevant to EcoSim (2025 programme): On-Device Generative Agents (Atelico); reinforcement learning for agents at scale; How to bully AI (Meaning Machine); Latent Landscapes (ML terrain in Prologue); Navigating Legal Frontiers; on-device ML for mobile (Arm); small language models on AWS; Press A for Assistance; From Metrics to Meaning (Sokoban pathfinding metrics); No API. No Problem; Bringing Research to Life in AAA (EA); How to Build a Friend; Variety in Autonomous Playtesting (NHL 26); When Research Meets Release Dates (Riot); the investment panel; Gemini in Unreal Engine; Simulation-Based AI with LLMs (Simon Lucas); But why is it saying that?

**Decisions**
- Task 4 implementation choices are settled in the design note (GetBits accessor, per-action masks, invalid goal ids read as satisfied until the M4 validator, ties to the lower node index, best cost keyed by state and depth). Action costs are enforced at the asset layer (ClampMin on the M4 cost UPROPERTY), not in the planner loop; noted on the M4 task. No design-level decisions.

**Open questions**
- The planning chat's 2025 summary links Rodríguez Codes's personality and mood to "the M9 alertness draft". That draft was not adopted (2026-11-25); alertness is the open M5 question below, so the talk is filed against M4 traits and M5 instead.

**Next task**
- 1.4 Regressive A* closed (the rabbit-world test task ticked); the M1 finishing plan scoped and written: audit regressions, determinism, reusable scratch, search trace, benchmark. The procedural check and enum facts moved to M2.

**Numbers**: 26 planner tests passing (5 registry, 5 world state, 16 search); benchmark not measured yet.

## 2026-11-24 (session spanning 2026-11-17 to 2026-11-24)

**Done**
- GDC 2015 GOAP talk notes checked against the full transcript and expanded; six refinements folded into the plan (M1 procedural check sees desired values, M2 reactions below a threshold and target stickiness, M3 rejected alternatives per decision, M5 distance-delayed events, M7 planner analytics).
- README rewritten for plugin users (no status, no file names, no extension or roadmap sections; licence deferred).
- Working agreement changed in CLAUDE.md: pair coding in small reviewable pieces, Enrique understands every line before it is committed; never a whole system in one go. Also: Claude regenerates project files after any file change; member order rule in docs/coding-standards.md.
- M1 Task 1: RunTests.bat and FEcoFactRegistry, 5 tests green. Visual Studio showed false errors until the solution was reloaded, because EcoPlanner/Public had been empty at the previous regeneration.
- M1 Task 2: FEcoWorldState (one uint64, Set, Get, operator==, GetTypeHash), paired piece by piece; 10 tests green. Plan task "World state" ticked.
- M1 Task 3: EcoActionDef.h and EcoPlanTypes.h committed. FEcoPlanBudget kept as a struct (budgets vary per request: tests now, per-agent importance in M8); FEcoActionIndex alias added for readability. The headers get their first compile in Task 4.
- Supplied talk PDFs copied to docs/sources/ (git-ignored); CLAUDE.md now asks for the matching "To consider in EcoSim" items at the start of each task.
- Eleven talks reviewed (KCD NPC LOD, AI visualisation, ACU crowds, Pentheny and Fray steering, quadruped locomotion, Nightingale, RimWorld, and notes on Graham's utility AI, the GDC 2024 trick session and The Sims 3 personalities); takeaways in docs/references.md, entries in docs/reading-map.md, refinements folded into docs/plan.md tasks and Reading lists for M1–M9.
- CLAUDE.md: commit locally, never push (Enrique reviews and pushes); README describes the finished plugin and changes only when the design changes.
- docs/architecture.md brought in line with CLAUDE.md and decisions.md (propositional planner, Blueprint path, Unreal-only debug tools, needs and genetics in the framework role, a "two shapes" section on FEcoAction vs FEcoActionDef).
- README rewritten in the style of urosidoki/htn_planner: plain opening sentence, rabbit example with the backwards search, Mermaid loop diagram, layout table, references; Visual Studio 2026 corrected. HTN Planner takeaways in docs/references.md and folded into the plan: development-only search trace (M1), caller-owned search buffers (M1 benchmark), plan cursor (M2), reporting unknown facts (M4), Natvis for the world state (M3). M1 plan: Task 4 must not choose nodes by TSet/TMap iteration.
- Talk links added to docs/sources/LINKS.md (Cournoyer, Karlsson, Nightingale, RimWorld). Reading map gains a Game AI Uncovered section (Volume Three, 11 chapters graded from titles; Volumes One and Two contents not found online) and a "Recordings to check later" list (Sunshine-Hill GDC 2026, AI and Games 2026 talks, Kogelnig 2025 link, Marko KCD2 video, Merrill 2014). Reading map now has 113 graded entries.
- Orkin's F.E.A.R. paper read and checked against our notes: two "F.E.A.R. facts" came from Tommy Thompson's video, not the paper, and the paper implies but does not state regressive search (source note added to decisions.md); it confirms targets chosen outside the planner and failure memory. New docs/reference-usage.md logs every applied use of a reference; CLAUDE.md now asks to re-read references when a task applies them, log the use, and flag GDC slides without a talk link.
- 2026-11-25: README restructured to follow urosidoki/htn_planner's section order (project status, overview, how it works before the example, requirements, build, debugging decisions, layout, tests, documentation, author, third-party software, license). References moved out of the README into a curated REFERENCES.md at the root (14 entries, public links only). GDC Vault page for Vehkala and Merrill's Out of Sight talk found by Enrique (1020590) and added. Kogelnig's GDC 2025 large-world navigation talk (1035587) added to the reading map as Optional, Later (120 graded entries); the 2025 determinism talk video (YouTube H3B_C0qV3ok) found by Enrique and linked.
- 2026-11-25: Two CAPCOM Open Conference RE:2026 talks (Hashimoto on Resident Evil Requiem's gaze, deaths and hit reactions; Abe, Nomura and Hirata on auto-play QA) added from the planning chat's summary, after Claude Code checked it against the Docswell speaker scripts. Hashimoto's points held; the summary had dropped that Abe's System 2, hard and soft constraints and entropy are LLM techniques. Folded into M3 (top 3 candidates and the margin), M5 (perception bands as facts), M8 (frame-cost heatmap and camera route) and a pointer in M9; two Optional reading-map entries (122 graded entries) and the demo segments on the watch list. Not adopted: least-recently-used targets in M2, decision entropy in M3, a pre-written M9 attention design note, and reference-usage rows (the ideas are not applied yet).
- Reference review (2026-11-25): Sunshine-Hill's navigation slides and the Evans 2011 paper read; the planning chat's Evans summary corrected (post-conditions do not prevent repeated failure; failure memory and rechecking preconditions do); GDC 2015 Higley and Conway decks checked against the notes (no contradictions, details added); engine features for the M2 adapter confirmed in UE 5.8 (FindPathAsync, CostLimit, HeuristicScale). 15 more free Game AI Pro chapters added to the reading map (now 102 entries) after scanning all 158. Findings folded into M2, M3, M4, M5, M6 and M7 tasks.
- Planning-chat changes applied: reading map regraded (Essential, Recommended, Optional; [core] in docs/plan.md marks Essential) with a category on every entry; Orkin, Lague and the Unreal debugger docs added to the map as Essential; four new references (Sea of Thieves testing, Evans 2011 traits paper, Horizon Zero Dawn herds, Kogelnig on determinism) with "To consider" notes; a follow-ups section. Kogelnig's determinism talk was not found by web search, then supplied by Enrique and read (next bullet).
- UE6: Epic's post (checked on unrealengine.com) confirms UE6 will ship without Blueprints or the Actor Gameplay Framework; noted under the "Watch Blueprint's future in UE6" decision, decision pending.
- CLAUDE.md: the milestone quiz runs when a milestone's last task is ticked; each status entry ends with a "Numbers" line.
- Kogelnig's determinism talk (AI and Games 2025) read from the slides Enrique supplied; takeaways in docs/references.md, local copy in docs/sources/. M7's fixed-step task now names the reproducibility rules and an end-state hash regression test. Engine check: Game targets compile with /fp:fast, Editor targets with /fp:precise (BuildSettingsVersion V7), so headless editor runs and packaged games differ in floating-point rules.

**Decisions**
- None new. The talks' suggestions are written into the plan's task wording and raised in each task's design note. The UE6 note records news, not a decision.

**Open questions**
- M4 Blueprint wrapper: keep it for UE5 users, slim it down, or drop it. Decide before M4.
- Brief non-goals still to confirm: save/load and multiplayer.
- Genes: blend parents' values or pick one parent per trait? Decide in M5.
- M7 reproducibility: movement included or simulation state only? Kogelnig's talk points at simulation state plus the reduced tier's path-following adapter, not AIController and CharacterMovement; settle in the M7 design note.
- Negative preconditions and effects, or enum facts, in FEcoActionDef: now the M2 task "Action contract, part 2".
- M5 alertness: stored levels that change and decay (the plan's Shadow of Mordor-style alertness) or derived from facts and needs each time (Hashimoto's mental states, as the planning chat suggested)? Hysteresis at perception band edges needs per-agent memory either way, and the answer decides whether simulation LOD must preserve alertness on demotion. Settle in the M5 design note.
- If gaze or attention is ever simulated (M9), where does its selector live: a view-side component, or the anim instance? Check against the "one agent component" rule in the M9 design note.
- The supplied notes on Graham, the GDC 2024 trick session and The Sims 3 had three errors against the project: "EcoSim has no planner" (it uses GOAP), an M8 idea of steering populations towards target ratios (breaks the safety-net rule), and an overstated "death by a thousand cuts" risk (EcoSim already chooses goal, then target, deterministically).

**Next task**
- Sturtevant read (2026-11-25); takeaways in docs/references.md. Reference audit: no PDFs are on GitHub (only notes and links; local copies in the git-ignored docs/sources/). Every reference is in a milestone reading list; 17 design ideas from the notes had not reached the plan's task wording and were folded in (locomotion request context, cheap candidate ranking, claim release on abort, repeat-failure discouragement, fast and slow test sets, determinism test, inline allocators, regressive chain and valid actions in the debugger, facts from one owner, NavMesh carving, Lague grid ideas, Smart Objects as attractors, herd group agents and flee or fight split, carcass idea). Choice routing stays in the reading map only, since the plan has no after-v1 section.
- Task 4: regressive A* and the rabbit-world tests, paired piece by piece.

**Numbers**: 10 planner tests passing (5 registry, 5 world state); benchmark not measured yet.

## Earlier sessions (summary)

2026-11-15 to 2026-11-16: M1 started with the design note docs/notes/m1-planner-tests.md and the plan docs/plans/2026-11-15-m1-planner-tests.md (registry, world state, types, regressive A* with the five rabbit cases plus three edge cases); sources checked first (AutomationTest.h flags in 5.8, the engine's GameplayTagQueryTests.cpp pattern, CQTest, Skarupke's chapter, the automation command line); RunTests.bat and the first five registry tests written, red as expected; Jacopin's chapter read (measure-first method, bitset states, fixed-size plans, scaling and competition tests). Decision: planner tests use the classic automation macros inside EcoPlanner, CQTest from M2 for tests that need a world. Its open questions were carried into later entries.

2026-11-14: M1 reading begun (Orkin and Red Blob read); Kogelnig's Stepping off the shortest path (AI and Games 2026) watched in person, with notes merged into docs/references.md, docs/reading-map.md and the plan's Reading lists (Fray's context steering became core M6 reading). Pitfall noted: a claude.ai chat working from an older synced copy would have deleted notes, so only its new section was appended; sync the Project before asking claude.ai for whole files. No new decisions.

2026-11-13: course lectures 20 and 32 watched (2026-11-05), takeaways in docs/references.md: release claims when an action ends or aborts, reservations against contention, facts derived from one owner, needs change only while an action relieves them, runtime resources do not carve the NavMesh; resources created by deaths or failures (carcasses, droppings) kept as an idea for after M5. CLAUDE.md gained the rules to check references before implementing and to record reading takeaways. M0 quiz done in chat and M0 closed. No new decisions.

2026-11-04: docs/brief.md written (goals, non-goals, glossary) and design notes started in docs/notes/; teach-backs replaced by milestone quizzes in chat and reading lists before tasks; genetics joined the core plan (traits M4, genes M5, drift in the M7 recorder, distributions across tiers in M8); C++ core with Blueprint actions through a thin, stateless-by-default wrapper (an M4 task); debug tools use Unreal's systems only; no fixed agent-count target. Open then: brief non-goals (save/load, multiplayer) and blending or picking genes (M5), both carried into later entries.

2026-10-28 to 2026-10-30: plugin skeleton and groundwork. Plugin metadata (Category AI, 0.1.0, CanContainContent false); the EcoPlanner (Runtime) and EcoSimEditor (Editor) modules added, every module on `FDefaultModuleImpl` with no module class; a stale engine rules assembly fixed so project files generate; GenerateProjectFiles.bat; Git with LFS pushed to the private repo Keryen/Ecosystem-Sim, Co-Authored-By lines removed from history and a no-attribution rule added. The M0 audit and the first Game AI Pro 360 reading were done. Decisions from that session (in decisions.md): dependencies unrestricted except for concrete reasons, start Public, editor code in EcoSimEditor, sample content only in EcoSample, plan.md as the source of truth for progress. Its open question on course lectures 20 and 32 was not carried into later entries.
