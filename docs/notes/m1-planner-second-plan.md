# M1 second plan: regressions, determinism, trace, buffers and benchmark

Drafted by Claude; scope and the three choices below agreed with Enrique on 2026-11-26. Sources re-read the same day (docs/references.md). Implementation plan: docs/plans/2026-11-26-m1-planner-second.md.

## Design note (what and why)

- **Order:** regressions and determinism first, so behaviour is pinned before the search is refactored; then buffers, then the trace (so the public API changes once: the trace becomes an optional last parameter of the buffer overload); the benchmark last, so the numbers measure the final code.
- **Audit regressions** (`EcoSim.Planner.Regression.*`), one test per bug, named after it (Skarupke):
  1. DanglingParents: the node array grows past its reservation mid-search and the plan is still rebuilt correctly (parents are indices).
  2. ChildKeepsCurrentFacts: a precondition two steps deep is satisfied by the current state.
  3. UsesRequestState: two requests that differ only in `Current` get different plans.
  4. ClearedFactIsUnsatisfied: a fact set true, then false, is not satisfied.
  Bug 5 (runtime state on a shared asset) is an architecture rule, checked in M4, not a planner test.
- **Determinism:** the same request planned twice gives identical indices, cost and node count; equal-cost ties go to the node created first (since 2026-11-27: to the plan with fewer actions first) (actions are tried in array order), which is pinned by a test, and `Plan`'s comment says the result depends on the order of the actions (Kogelnig: "ensure input is in same order").
- **Trace:** an optional, caller-owned out-parameter, plain data with ids only (Merrill, HTN Planner), compiled out of Shipping builds; tests can assert on it, and M3 renders it.
- **Buffers:** a caller-owned scratch object reused across calls, through an overload `Plan(Request, Scratch)`; `Plan(Request)` stays as a wrapper, so no test changes. Peak usage is reported per call.
- **Inline allocators:** the result's action indices sized for `MaxDepth`'s default of 8 (Jacopin's fixed-size plans).
- **Benchmark** (`EcoSim.Benchmark.Search.*`, which `RunTests.bat`'s default `EcoSim.Planner` filter never matches; slow by design, flagged as a performance test): 20, 50 and 100 actions, plus a scaling case (many actions sharing one effect) and a competition case (many equal-cost plans); microseconds, repeated runs, 4 significant digits (Jacopin); built as performance-flagged automation tests, with no timing code in EcoPlanner's sources. Numbers go in status.md.

## Settled (2026-11-26, Claude's leans accepted by Enrique)

1. The trace records each expanded node (mask, depth, `G`, the action that produced it), each child skipped because a cheaper path to it exists, and each depth cut; the ending is the result's status, not repeated in the trace. Regressive search does not reject actions for unmet preconditions, so "action X failed precondition Y" does not apply.
2. Full scratch buffers grow: `MaxNodes` already bounds the work, and a fixed capacity would add a fourth way to fail. Capacity is kept for the next call.
3. `FEcoPlanResult::ActionIndices` gets an inline allocator now (a public type change; existing callers compile unchanged).

## Outcome (2026-11-27)

Built as planned, plus 2.6 Oracle test (200 random domains against an exhaustive forward search). Changes during the work: the scratch became a plain struct in EcoPlanTypes.h (no friend struct or private namespace); test data lives inside each test; the final review strengthened the two scratch reuse tests. No plan cache (decisions.md). 42 tests, benchmark numbers in status.md. Final count after the retrospective fixes (2026-11-27): 46 tests (5 registry, 5 world state, 27 search, 4 scratch, 5 trace).
