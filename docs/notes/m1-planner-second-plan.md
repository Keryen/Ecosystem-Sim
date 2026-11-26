# M1 second plan: regressions, determinism, trace, buffers and benchmark

Draft by Claude for Enrique to correct. Scope agreed on 2026-11-26; sources re-read the same day (docs/references.md).

## Design note (what and why)

- **Order:** regressions and determinism first, so behaviour is pinned before the search is refactored for buffers; the trace next; buffers and the benchmark last, so the numbers measure the final shape.
- **Audit regressions** (`EcoSim.Planner.Regression.*`), one test per bug, named after it (Skarupke):
  1. DanglingParents: the node array grows past its reservation mid-search and the plan is still rebuilt correctly (parents are indices).
  2. ChildKeepsCurrentFacts: a precondition two steps deep is satisfied by the current state.
  3. UsesRequestState: two requests that differ only in `Current` get different plans.
  4. ClearedFactIsUnsatisfied: a fact set true, then false, is not satisfied.
  Bug 5 (runtime state on a shared asset) is an architecture rule, checked in M4, not a planner test.
- **Determinism:** the same request planned twice gives identical indices, cost and node count; with two equal-cost plans, the one through the earlier action wins, and `Plan`'s comment says the result depends on the order of the actions (Kogelnig: "ensure input is in same order").
- **Trace:** an optional, caller-owned out-parameter, plain data with ids only (Merrill, HTN Planner), compiled out of Shipping builds; tests can assert on it, and M3 renders it.
- **Buffers:** a caller-owned scratch object reused across calls, through an overload `Plan(Request, Scratch)`; `Plan(Request)` stays as a wrapper, so no test changes. Peak usage is reported per call.
- **Inline allocators:** the result's action indices sized for `MaxDepth`'s default of 8 (Jacopin's fixed-size plans).
- **Benchmark** (`EcoSim.Benchmark.Planner.*`, outside `RunTests.bat`'s default filter because it is slow by design): 20, 50 and 100 actions, plus a scaling case (many actions sharing one effect) and a competition case (many equal-cost plans); microseconds, repeated runs, 4 significant digits, measurement code behind a macro (Jacopin). Numbers go in status.md.

## Open questions for Enrique

1. What the trace records. Proposal: each expanded node (mask, depth, `G`, the action that produced it), each child skipped because a cheaper path to it exists, each depth cut, and the ending. Regressive search does not reject actions for unmet preconditions, so "action X failed precondition Y" does not apply.
2. When the scratch buffers fill up: grow (Claude's lean: `MaxNodes` already bounds the work, and a fixed capacity would add a fourth way to fail) or fail?
3. The inline allocator changes `FEcoPlanResult::ActionIndices`' type in a public header. Accept now, or wait for the benchmark to show it matters?
