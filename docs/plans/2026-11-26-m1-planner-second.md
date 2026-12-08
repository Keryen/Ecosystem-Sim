# M1 Planner, Second Plan: Regressions, Determinism, Scratch, Trace and Benchmark

As built (2026-11-27): the scratch is a plain struct in `EcoPlanTypes.h` (no `EcoPlanScratch.h`, friend struct or private namespace), a second oracle run uses fractional costs, and the final count is 46 tests; see the Outcome section of docs/notes/m1-planner-second-plan.md. The tasks below are kept as planned.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Finish M1: pin the four M0 audit bugs and the planner's determinism with tests, let callers reuse search memory, record a development-only trace of each search, and measure plans per second at 20, 50 and 100 actions.

**Architecture:** Everything stays in `EcoPlanner` (`Plugins/EcoSim/Source/EcoPlanner/`; it was under `Source/Libraries/` until 2026-11-27). `Plan(Request)` keeps its signature and becomes a wrapper around a new overload `Plan(Request, Scratch, OutTrace = nullptr)`; the search's node types move into the scratch header. The benchmark is a performance-flagged automation test outside the fast suite.

**Tech Stack:** UE 5.8.4, `AutomationTest.h`, `FRandomStream`, `FPlatformTime`, `RunTests.bat` (headless `UnrealEditor-Cmd`).

**Spec:** `docs/notes/m1-planner-second-plan.md`

**Roles (from CLAUDE.md):** Claude writes tests and scaffolding freely and the search changes in small pieces Enrique reviews; nothing is committed before Enrique has reviewed it. Reading for the plan was listed and re-read on 2026-11-26 (Jacopin, Kogelnig, Merrill, HTN Planner, Skarupke).

**Out of scope:** the procedural check and enum facts (M2, "Action contract, part 2"); a plan cache unless Task 5's numbers call for one; the plan cursor (M2).

## Global Constraints

- `EcoPlanner` depends only on `Core`, `CoreUObject`, `GameplayTags`. No `Engine`.
- Every source file starts with `// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.`
- `docs/coding-standards.md`: const by default, short comments that mention only this module (no other modules, sample content or milestones), includes alphabetical with the matching header first in a `.cpp`.
- Tests: `EcoPlannerTests::TestFlags`, names `EcoSim.Planner.<Area>.<Case>`, one case per test, under 10 ms, no world, one test file per class; search tests use fact ids directly.
- Benchmarks: names `EcoSim.Benchmark.Search.<Case>`, flags `EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::PerfFilter`. No timing code in EcoPlanner's non-test sources.
- Determinism: never choose nodes or build results by iterating a `TSet` or `TMap`; costs are summed along the path, in a fixed order.
- `Plan(Request)` keeps its signature and results: every existing test passes unchanged after every task.
- After adding a source file, regenerate project files: `Build.bat -projectfiles -project="<uproject>" -game -engine`.
- Commits: no attribution lines; Enrique reviews before each commit; never push.

## Review Focus

1. Reusing one scratch for a different request must not leak state: the result equals a fresh call's (Task 3, `ReuseMatchesFresh`).
2. A scratch that grew for a large request must stay correct, and keep its capacity, for a smaller one (Task 3, `CapacityIsKept`).
3. A trace object reused across calls must be cleared at the start of each call, or entries from an earlier search leak into the next explanation (Task 4, `IsResetPerCall`).
4. Passing a trace must not change the plan (Task 4, `DoesNotChangeResult`).
5. Benchmark domains must be seeded and solvable, so numbers compare across runs and measure planning, not failure (Task 5: fixed seed, each case asserts `Found`).

---

### Task 1: Audit-bug regression tests

**Files:**
- Modify: `Private/Tests/EcoPlanSearchTests.cpp` (four tests at the end; the search is the class under test)

**Interfaces:**
- Consumes: `EcoPlanner::Plan(const FEcoPlanRequest&)`, the file's helpers `MakeRabbitActions()`, `MakeState()`, `MakeHydratedRequest()`, `Names()`.
- Produces: nothing new.

- [ ] **Step 1 (Claude): Write the four tests.** They pass at once: the design already avoids each bug; the tests keep it that way. Facts are ids; `Dead_i` and `F0..F3` are local constants.

```cpp
// EcoSim.Planner.Regression.DanglingParents      (audit bug 1: parent pointers into a growing array)
// Dead_i = 3 + i for i in 1..20; actions: Dead_i {Dead_i} -> {Hydrated} cost 10 + i (i = 1..20),
// then GoToWater {KnowsWater} -> {AtWater} 1, then Drink {AtWater} -> {Hydrated} 1.
// Current {KnowsWater}, Budget.MaxNodes = 2 (the root's 21 children outgrow the reservation)
Names == "GoToWater, Drink"

// EcoSim.Planner.Regression.ChildKeepsCurrentFacts   (audit bug 2: children started from an empty state)
// Step1 {F0} -> {F1} 1, Step2 {F1} -> {F2} 1, Step3 {F2} -> {F3} 1, Shortcut {} -> {F1} 10; Current {F0}; Goal {F3}
Names == "Step1, Step2, Step3"; TotalCost == 3

// EcoSim.Planner.Regression.UsesRequestState     (audit bug 3: the agent's own state was ignored)
// rabbit actions; one request with Current {}, one with Current {AtWater}
Names(First) == "Explore, GoToWater, Drink"; Names(Second) == "Drink"

// EcoSim.Planner.Regression.ClearedFactIsUnsatisfied   (audit bug 4: a zeroed state still counted)
// rabbit actions; Current: Set(KnowsWater, true) then Set(KnowsWater, false)
Names == "Explore, GoToWater, Drink"
```

- [ ] **Step 2: Run `RunTests.bat`; expected: 30 tests passing**

- [ ] **Step 3: Commit after Enrique's review**

```bash
git add Plugins/EcoSim/Source/EcoPlanner/Private/Tests/EcoPlanSearchTests.cpp
git commit -m "Add regression tests for the four M0 audit bugs"
```

### Task 2: Determinism

**Files:**
- Modify: `Private/Tests/EcoPlanSearchTests.cpp`
- Modify: `Public/EcoPlanSearch.h` (one line on `Plan(Request)`'s comment)

**Interfaces:**
- Consumes: as Task 1.
- Produces: the documented tie rule, relied on by Task 3's and Task 4's tests.

- [ ] **Step 1 (Claude): Write the two tests**

```cpp
// EcoSim.Planner.Search.SameRequestTwiceIsIdentical
// rabbit actions + DrinkFromPuddle {KnowsWater} -> {Hydrated} 3; Current {}; plan twice
TestTrue(First.ActionIndices == Second.ActionIndices); TestTrue(First.TotalCost == Second.TotalCost)  // exact, not tolerant
TestEqual(First.NodesExpanded, Second.NodesExpanded)

// EcoSim.Planner.Search.EqualCostTieGoesToFirstNode
// rabbit actions + DrinkFromPuddle {KnowsWater} -> {Hydrated} 3; Current {KnowsWater}; both plans cost 3
Names == "DrinkFromPuddle"   // its node is created while expanding the root, before GoToWater's
```

- [ ] **Step 2: Add to `Plan(Request)`'s comment in `EcoPlanSearch.h`:** equal-cost ties go to the node created first, so the result depends on the order of `Request.Actions`. One line.

- [ ] **Step 3: Run `RunTests.bat`; expected: 32 tests passing**

- [ ] **Step 4: Commit after Enrique's review** (`git commit -m "Pin the planner's determinism and tie rule"`)

### Task 3: Caller-owned scratch and an inline plan array

**Files:**
- Create: `Public/EcoPlanScratch.h`
- Create: `Private/Tests/EcoPlanScratchTests.cpp`
- Modify: `Public/EcoPlanSearch.h`, `Private/EcoPlanSearch.cpp`, `Public/EcoPlanTypes.h`

**Interfaces:**
- Consumes: Tasks 1–2's tests as the safety net.
- Produces (Task 4 extends the overload; Task 5 uses it):

```cpp
// EcoPlanTypes.h: FEcoPlanResult::ActionIndices becomes this type; 8 matches FEcoPlanBudget's default MaxDepth.
using FEcoPlanActionIndices = TArray<FEcoActionIndex, TInlineAllocator<8>>;

// EcoPlanScratch.h: FSearchNode, FOpenEntry and FStateKey move here from EcoPlanSearch.cpp's anonymous
// namespace, into namespace EcoPlanner::Private, so the scratch can hold them by value.
namespace EcoPlanner::Private { struct FSearch; }  // defined in EcoPlanSearch.cpp; runs the search on a scratch

struct ECOPLANNER_API FEcoPlanScratch
{
	int32 GetNodesUsed() const;     // search nodes created by the last call
	int32 GetNodeCapacity() const;  // node slots allocated; kept between calls
private:
	friend struct EcoPlanner::Private::FSearch;
	// Nodes, Open and BestCostByState, as the search uses them today
};

// EcoPlanSearch.h
ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch);
```

- [ ] **Step 1 (Claude): Write the failing tests in `EcoPlanScratchTests.cpp`**

```cpp
// EcoSim.Planner.Scratch.ReuseMatchesFresh
// one scratch: plan ExploreThenDrink (Current {}), then DrinkWhenWaterKnown (Current {KnowsWater}) with it
// the second result's ActionIndices, TotalCost and NodesExpanded == Plan(Request) on a fresh call

// EcoSim.Planner.Scratch.ReportsNodesUsed
// ExploreThenDrink through a scratch → GetNodesUsed() == 4 (root, {AtWater}, {KnowsWater}, empty); GetNodeCapacity() >= 4

// EcoSim.Planner.Scratch.CapacityIsKept
// plan the DanglingParents request (23 nodes), then DrinkWhenWaterKnown, with one scratch
// capacity after the second call >= capacity after the first; the second plan == "GoToWater, Drink"
```

- [ ] **Step 2: Regenerate project files; run `RunTests.bat`; expected: compile error naming `FEcoPlanScratch`**

- [ ] **Step 3 (Claude, in reviewed pieces): Implement**
  - `FEcoPlanScratch` and the moved types in `EcoPlanScratch.h`.
  - `Plan(Request, Scratch)`: resets the three containers without freeing (`Reset()`), reserves up to `MaxNodes` only if capacity is smaller, then runs the same search through `Private::FSearch`. Full buffers grow (settled in the spec).
  - `Plan(Request)`: a local scratch, then the overload.
  - `FEcoPlanResult::ActionIndices` as `FEcoPlanActionIndices`; `BuildPlan` returns that type.
  - The search's other node storage needs no inline allocator: the reused scratch already avoids per-call allocation.

- [ ] **Step 4: Run `RunTests.bat`; expected: 35 tests passing**

- [ ] **Step 5: Commit after Enrique's review** (`git commit -m "Add a reusable search scratch and an inline plan array"`)

### Task 4: Development-only search trace

**Files:**
- Create: `Public/EcoPlanTrace.h`
- Create: `Private/Tests/EcoPlanTraceTests.cpp`
- Modify: `Public/EcoPlanSearch.h`, `Private/EcoPlanSearch.cpp`

**Interfaces:**
- Consumes: Task 3's overload.
- Produces:

```cpp
// EcoPlanTrace.h
#ifndef ECOPLANNER_WITH_TRACE
#define ECOPLANNER_WITH_TRACE !UE_BUILD_SHIPPING
#endif

enum class EEcoTraceEvent : uint8 { Expanded, SkippedNotCheaper, DepthCut };

struct ECOPLANNER_API FEcoTraceEntry
{
	EEcoTraceEvent Event = EEcoTraceEvent::Expanded;
	FEcoActionIndex Action = INDEX_NONE;  // the action that produced the node, or the skipped action
	uint64 Unsatisfied = 0;               // the node's (or skipped child's) unsatisfied facts
	int32 Depth = 0;
	float G = 0.f;
};

struct ECOPLANNER_API FEcoPlanTrace { TArray<FEcoTraceEntry> Entries; };

// EcoPlanSearch.h: Task 3's overload gains a defaulted last parameter; callers compile unchanged.
ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request, FEcoPlanScratch& Scratch, FEcoPlanTrace* OutTrace = nullptr);
```

Events: `Expanded` for each node expanded (the root has `Action == INDEX_NONE`); `SkippedNotCheaper` for each child not pushed because its key already has a cost at most as low; `DepthCut` for each node at `MaxDepth` whose cut counts (some action could apply); such a node was counted as expanded, so it records `Expanded` first, keeping the `Expanded` entries equal to `NodesExpanded`. The ending is `Result.Status`, not an entry. `Entries` is reset at the start of every call. Without `ECOPLANNER_WITH_TRACE` nothing is recorded; the types stay, so callers need no `#if`.

- [ ] **Step 1 (Claude): Write the failing tests in `EcoPlanTraceTests.cpp`** (a local `Bit(FEcoFactId)` returns `uint64(1) << Id`)

```cpp
// EcoSim.Planner.Trace.RecordsExpandedNodes
// rabbit actions, Current {KnowsWater} → Entries.Num() == 2
// [0] Expanded, Action INDEX_NONE, Unsatisfied Bit(Hydrated), Depth 0
// [1] Expanded, Action 2 (Drink), Unsatisfied Bit(AtWater), Depth 1, G 1

// EcoSim.Planner.Trace.RecordsSkippedPath
// Puddle {} -> {Hydrated} 2, River {} -> {Hydrated} 5; Current {}
// Entries contains { SkippedNotCheaper, Action 1, Unsatisfied 0, Depth 1, G 5 }

// EcoSim.Planner.Trace.RecordsDepthCut
// rabbit actions, Current {}, MaxDepth 2 → Entries contains { DepthCut, Unsatisfied Bit(KnowsWater), Depth 2 }

// EcoSim.Planner.Trace.IsResetPerCall
// one trace: plan ExploreThenDrink, then a request whose goal already holds → Entries.IsEmpty()

// EcoSim.Planner.Trace.DoesNotChangeResult
// ExploreThenDrink with and without a trace → identical ActionIndices, TotalCost, NodesExpanded
```

- [ ] **Step 2: Regenerate project files; run `RunTests.bat`; expected: compile error naming `FEcoPlanTrace`**

- [ ] **Step 3 (Claude, in reviewed pieces): Implement the trace types and the recording** at the three points in the search loop, each behind `#if ECOPLANNER_WITH_TRACE` and a null check.

- [ ] **Step 4: Run `RunTests.bat`; expected: 40 tests passing**

- [ ] **Step 5: Commit after Enrique's review** (`git commit -m "Add a development-only search trace"`)

### Task 5: Benchmark

**Files:**
- Create: `Private/Tests/EcoPlanBenchmarkTests.cpp`
- Modify: `docs/status.md` (the Numbers line)

**Interfaces:**
- Consumes: `Plan(Request, Scratch)`, `FEcoPlanScratch::GetNodesUsed()`.
- Produces: the numbers M1's "Done when" asks for.

Cases, each one test that asserts `Status == Found` before measuring:
- `Actions20`, `Actions50`, `Actions100`: a random domain from `FRandomStream(1234)`: 16 facts (ids 0–15); each random action has one effect in [0, 15] and 0–2 preconditions in [1, 15] other than its effect, cost `RandRange(1, 4)`; then a guaranteed chain `{15} -> {7}`, `{7} -> {3}`, `{3} -> {0}`, cost 1 each, counted in the total. Current {15}, goal {0}.
- `Scaling` (Jacopin: more objects of one kind, same solution): rabbit actions plus N dead ends `{Dead_i} -> {Hydrated}` cost 1, each `Dead_i` a distinct fact no action produces; N = 10, 30 and 60 in one test; Current {KnowsWater}; the plan is "GoToWater, Drink" at every N.
- `Competition` (Jacopin: many equal-length solutions): goal {G0, G1, G2, G3}; five actions per fact, each `{} -> {Gi}` cost 1; Current {}; cost 4.

Measurement: one warm-up call, then 5 repetitions of 1000 calls on one reused scratch, timed with `FPlatformTime::Seconds()`. Report per case with `AddInfo`, one line starting `EcoBenchmark`: actions, minimum and maximum microseconds per plan over the repetitions, plans per second from the minimum, and nodes used, with `%.4g` (4 significant digits). Numbers come from a Development Editor build (`/fp:precise`, editor process), so they compare runs of this project, not absolute game cost.

- [ ] **Step 1 (Claude): Write `EcoPlanBenchmarkTests.cpp`; regenerate project files**

- [ ] **Step 2: Run `RunTests.bat EcoSim.Benchmark`; expected: 5 tests passing; `findstr EcoBenchmark Saved\Logs\AutomationTests.log` shows 7 lines (Scaling reports each N)**

- [ ] **Step 3: Run `RunTests.bat`; expected: still 40 tests (the default filter skips benchmarks)**

- [ ] **Step 4: Record plans per second at 20, 50 and 100 actions in status.md's Numbers line**

- [ ] **Step 5: Commit after Enrique's review** (`git commit -m "Add planner benchmarks"`)

### Task 6: Oracle test (added 2026-11-27 at Enrique's request)

**Files:**
- Modify: `Private/Tests/EcoPlanSearchTests.cpp` (one test at the end, plus a file-local exhaustive search)

**Interfaces:**
- Consumes: `EcoPlanner::Plan(const FEcoPlanRequest&)`.
- Produces: nothing new.

The oracle is an independent reference: a forward depth-first search over every action sequence of at most `MaxDepth` steps, with no heuristic, returning the cheapest cost that makes the goal true (or none). With positive effects only, a forward plan exists exactly when the backward search finds one, at the same cost.

```cpp
// EcoSim.Planner.Search.MatchesExhaustiveSearch
// 200 random domains from FRandomStream(seed), seeds 1..200: 6 facts, 7 actions, MaxDepth 4, MaxNodes 100000.
// Each action: 1-2 distinct effects, 0-2 other preconditions, cost RandRange(effects, 4) so the heuristic stays admissible.
// Current: each fact true with probability 0.3. Goal: 1-2 facts.
// For each domain:
//   oracle finds a cost → Status == Found and TotalCost == oracle cost; the plan, replayed forward from Current,
//   meets every precondition, sums to TotalCost and ends with the goal true
//   oracle finds none → Status != Found
// The first mismatch fails with its seed, both costs and both statuses.
```

- [ ] **Step 1 (Claude): Write the test and the oracle**
- [ ] **Step 2: Run `RunTests.bat`; expected: 42 tests passing, the new test under 10 ms**
- [ ] **Step 3: Check the test can fail: an overestimating heuristic (doubled) must make it fail with a seed; revert**
- [ ] **Step 4: Commit after Enrique's review** (`git commit -m "Add an oracle test against exhaustive search"`)

### After the last task

- [ ] With Enrique, decide from the numbers whether a plan cache is needed; note the answer on the tie-breaking task.
- [ ] Tick in `docs/plan.md` with the date: Regressive A*, Deterministic tie-breaking, Micro-benchmark, Regression tests. Log applied references in `docs/reference-usage.md`; update `docs/status.md`.
- [ ] M1's last task is then ticked: run the M1 quiz in chat (CLAUDE.md), never in a file.
