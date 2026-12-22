# M1 fresh-eyes review (planner core)

Run on 2026-12-06 at ee85c54 by the fresh-eyes reviewer (`.claude/agents/fresh-eyes-reviewer.md`), its first run, given the EcoPlanner module, RunTests.bat and the .uplugin. Every finding was checked against the code by Claude before triage; none was wrong. Triage by Enrique, 2026-12-06.

## Findings and triage

| # | Finding | Label | Triage |
|---|---|---|---|
| 1 | The trace records nothing when an action is rejected for undoing a needed fact, or a child for needing a fact both true and false (`EcoPlanSearch.cpp` IsRelevant and the contradictory check), so the debugger cannot explain those rejections | Decided, but challenged (the 2026-11-27 note predates false facts) | Fixed 2026-12-06: trace events UndoesNeededFact (on the node tried) and NeedsFactBothWays (on the child), 2 tests, both mutations caught; the search itself is unchanged |
| 2 | RunTests.bat reports "All tests passed" when the editor crashes or stops before the queue empties | Still looks wrong | Fixed 2026-12-06: a run passes only when the editor exits with 0, the log ends with "TEST COMPLETE. EXIT CODE: 0" and every test found reports a success; "no tests matched" uses the engine's own message (the old "Queue Empty" line is never written by this engine version, so that check could not fire either) |
| 3 | Search effort is unmeasured in species-like domains: states keyed by depth, and a heuristic that collapses towards 0 with one cheap action or many exclusive false effects | Decided, but challenged | Context-costs task: a species-like benchmark (location group, false effects, one cheap action) reporting nodes per plan; decide dominance pruning from it. Done 2026-12-22 (M2.5.2.2): `EcoSim.Benchmark.Search.Species`, and dominance pruning is in |
| 4 | `IEcoWorldCheck::IsValid` receives the state after the action, which cannot answer "is there a path from where the creature is" | Decided, but challenged | Context-costs task, which already asks whether the world check is still needed |
| 5 | `AddExclusiveGroup` drops facts registered later; nothing reports two members of one group in EffectsTrue; every action builder must expand false effects itself | Still looks wrong | Already an open question; consider freezing the registry once a group exists |
| 6 | Masks, cost bounds and validation are rebuilt from the actions on every `Plan` call | Still looks wrong | One "compiled domain" design question in M4, with 8 |
| 7 | A negative `MaxNodes` reaches `TArray::Reserve`, a fatal error; budgets are not validated | Still looks wrong | Fixed 2026-12-06: `Plan` reads a negative budget as 0 with an ensure (test NegativeBudgetSearchesNothing, which crashed the editor before the fix) |
| 8 | Search internals (`FEcoPlanActionMasks`, `FEcoSearchNode`, `FEcoOpenEntry`, `FEcoStateKey`, the scratch buffers) are public exported API | Decided, but challenged (2026-11-27 versus the 2026-12-04 `UE::EcoSim::Private` rule) | With 6 in M4 |
| 9 | A depth cut counts actions whose child would be contradictory, so BudgetExhausted is reported where no budget would help; the oracle treats both answers as equal | Still looks wrong (low) | Fixed 2026-12-06: a depth cut counts only actions whose child needs no fact both ways (test ContradictionAtMaxDepthIsNoPlan); the world check is not asked at the cut (see 4), and the oracle still treats both answers as equal |
| 10 | Stale texts: the trace macro comment ("set before this header"), `AreAllKnown`'s comment ("fits the registry" while it checks capacity), and m1-regressive-search.md still describing the pre-2026-12-01 node | Still looks wrong (clarity) | Fixed 2026-12-06: both comments corrected; the note's node, root and expansion bullets and settled point 5 carry dated updates |

## Open questions from the review

- Equal-cost ties use exact float comparison, so fractional distance costs can break "equal cost goes to fewer actions". Decide in the context-costs task.
- Fact budget per species (already open): count a fox's facts in its first design note.
- `MaxNodes` bounds expansions, not memory; the shared scratch keeps its peak. Revisit in M8.
- Trace entries and cursors hold indices that mean something only against one actions array and registry; M3's debugger must resolve them against the same build.
- Goals only require facts true: settled on 2026-12-06 (docs/notes/m2-executor.md point 19); `FEcoPlanGoal`'s comment should say so.

## Kept as strengths

The exhaustive oracle test, regression tests named after their bugs, pinned determinism, conservative unknown-fact rules, an Engine-free module, short module-local comments and a small `Plan` signature.
