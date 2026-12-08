# M1 Planner Tests and Core Implementation Plan

Paths below are as they were when this plan ran. The EcoPlanner module moved to `Plugins/EcoSim/Source/Libraries/EcoPlanner/` on 2026-11-26 and back to `Plugins/EcoSim/Source/EcoPlanner/` on 2026-11-27.

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Automation tests inside `EcoPlanner`, run from one batch file, that pin the planner's public API, and the minimal fact registry, world state and regressive A* that make the five rabbit-world cases pass.

**Architecture:** `EcoPlanner` is a pure library: plain structs in, plan out, no world. Tests are classic `IMPLEMENT_SIMPLE_AUTOMATION_TEST` cases under `Private/Tests/`, using test-only native tags. The species-asset conversion (`EcoSim`) is out of scope.

**Tech Stack:** UE 5.8.4, `AutomationTest.h` (Core), `NativeGameplayTags.h` (GameplayTags), `UnrealEditor-Cmd` headless run.

**Spec:** `docs/notes/m1-planner-tests.md`

**Roles (from CLAUDE.md):** Enrique writes the systems (registry, world state, search). Claude generates the scaffolding: test files, `RunTests.bat`, Build.cs changes. Each task says who does which step. Reading before a task is marked; it comes from `docs/plan.md` M1.

**Out of scope, later plans:** deterministic tie-breaking and the plan cache, the micro-benchmark, the four audit-bug regression tests, enum facts, the development-only search trace, caller-owned reusable search buffers (all second M1 plan); the plan cursor (M2 executor). Each extends `EcoPlanner::Plan` without breaking Task 4's tests: the trace as an optional out-parameter defaulting to null, the buffers as an overload taking a scratch object, with `Plan(Request)` kept as a wrapper.

## Global Constraints

- `EcoPlanner` depends only on `Core`, `CoreUObject`, `GameplayTags`. No `Engine`.
- Every source file starts with `// Copyright Enrique Gonzalez Rodriguez. All Rights Reserved.`
- `docs/coding-standards.md`: const by default, no stub code or empty functions in commits, includes alphabetical with the matching header first in a `.cpp`, `TODO(Enrique) - reason`.
- Tests: flags `EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter`, names `EcoSim.Planner.<Area>.<Case>`, wrapped in `#if WITH_DEV_AUTOMATION_TESTS`, each under 10 ms, no world.
- Test tags are defined only in test files with `UE_DEFINE_GAMEPLAY_TAG_STATIC` under `Test.Fact.*`.
- Commits: no attribution lines. A task is committed when its tests pass; failing tests may exist in the working tree, never in a commit.

## Review Focus

Inputs the spec implies but the five rabbit cases do not exercise. Each has a test in the task that owns the code.

1. Registering the same tag twice must return the same id, not a second slot (Task 1).
2. Registering a 65th fact must fail with `INDEX_NONE`, not overflow the bitset (Task 1).
3. A goal already satisfied by the current state must return `Found` with an empty plan and cost 0, not search (Task 4).
4. An action whose effect is already true must not be chosen again on the same path, or the search loops until the budget ends (Task 4).
5. An action with an empty effects list can never help a goal and must never appear in a plan (Task 4).

---

### Task 1: Test scaffolding, RunTests.bat and the fact registry

**Files:**
- Create: `Plugins/EcoSim/Source/EcoPlanner/Public/EcoFactRegistry.h` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/EcoFactRegistry.cpp` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/Tests/EcoFactRegistryTests.cpp` (Claude)
- Create: `RunTests.bat` at the project root (Claude)

**Reading before this task:** none beyond Orkin (done).

**Interfaces:**
- Produces:
  ```cpp
  using FEcoFactId = int32;   // index into a registry; INDEX_NONE when unknown

  struct ECOPLANNER_API FEcoFactRegistry
  {
      static constexpr int32 MaxFacts = 64;        // one bit each; revisit after Jacopin
      FEcoFactId Register(const FGameplayTag& Tag); // idempotent; INDEX_NONE when full or tag invalid
      FEcoFactId Find(const FGameplayTag& Tag) const;
      FGameplayTag GetTag(FEcoFactId Id) const;     // empty tag when Id is out of range
      int32 Num() const;
  };
  ```

- [ ] **Step 1 (Claude): Write `RunTests.bat`**

Builds `EcoSimHostEditor Win64 Development` with `Build.bat -WaitMutex`, then runs:
```
UnrealEditor-Cmd.exe "<project>.uproject" -ExecCmds="Automation RunTests EcoSim.Planner; Quit" -unattended -nopause -nullrhi -NoSplash -log -LOG=AutomationTests.log
```
Then scans `Saved/Logs/AutomationTests.log`: prints every line containing `Test Completed` and exits 1 if any contains `Result={Fail`, else prints the `Automation Test Queue Empty` line and exits 0. Engine path hardcoded like `GenerateProjectFiles.bat`.

- [ ] **Step 2 (Claude): Write the failing registry tests in `EcoFactRegistryTests.cpp`**

```cpp
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_KnowsWater, "Test.Fact.KnowsWater");
UE_DEFINE_GAMEPLAY_TAG_STATIC(TAG_Test_AtWater,    "Test.Fact.AtWater");

// EcoSim.Planner.Registry.AssignsSequentialIds
Register(KnowsWater) == 0; Register(AtWater) == 1; Num() == 2
// EcoSim.Planner.Registry.RegisterIsIdempotent
Register(KnowsWater) twice returns the same id; Num() stays 1          (Review Focus 1)
// EcoSim.Planner.Registry.FindUnknownReturnsNone
Find(AtWater) on an empty registry == INDEX_NONE
// EcoSim.Planner.Registry.GetTagRoundTrips
GetTag(Register(KnowsWater)) == TAG_Test_KnowsWater; GetTag(99) is not valid
// EcoSim.Planner.Registry.RefusesMoreThanMaxFacts                               (Review Focus 2)
for i in 0..MaxFacts: Register(UGameplayTagsManager::Get().AddNativeGameplayTag(FName("Test.Fact.Bulk.<i>"))) != INDEX_NONE
Register(AddNativeGameplayTag("Test.Fact.Bulk.Overflow")) == INDEX_NONE; Num() == MaxFacts
```
`AddNativeGameplayTag(FName)` is public on `UGameplayTagsManager` and safe after startup in 5.8, so the bulk tags are created in a loop instead of 64 macro lines.

- [ ] **Step 3 (Claude): Build; confirm the tests fail to compile with "FEcoFactRegistry undeclared"**

Run: `RunTests.bat`. Expected: build error naming `FEcoFactRegistry`.

- [ ] **Step 4 (Enrique): Implement `FEcoFactRegistry` in `EcoFactRegistry.h/.cpp`**

Storage is your choice (a `TArray<FGameplayTag>` plus a `TMap<FGameplayTag, FEcoFactId>` is the obvious one). `Register` returns the existing id for a known tag, `INDEX_NONE` for an invalid tag or when `Num() == MaxFacts`.

- [ ] **Step 5: Run `RunTests.bat`; expected: 5 tests, all `Result={Passed}`, exit code 0**

- [ ] **Step 6: Commit**

```bash
git add RunTests.bat Plugins/EcoSim/Source/EcoPlanner
git commit -m "Add planner test scaffolding and fact registry"
```

---

### Task 2: World state

**Files:**
- Create: `Plugins/EcoSim/Source/EcoPlanner/Public/EcoWorldState.h` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/EcoWorldState.cpp` (Enrique, if anything is out of line)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/Tests/EcoWorldStateTests.cpp` (Claude)

**Reading before this task:** Jacopin, Optimizing Practical Planning for Game AI (essential). It decides the internal layout; the interface below does not change with it.

**Interfaces:**
- Consumes: `FEcoFactId`, `FEcoFactRegistry::MaxFacts` (Task 1).
- Produces:
  ```cpp
  struct ECOPLANNER_API FEcoWorldState
  {
      void Set(FEcoFactId Id, bool bValue);   // ignores INDEX_NONE and ids >= MaxFacts
      bool Get(FEcoFactId Id) const;          // false for unknown ids
      bool operator==(const FEcoWorldState& Other) const;
      friend uint32 GetTypeHash(const FEcoWorldState& State);
  };
  ```
  Everything else (how the search represents partial states, masks, unsatisfied sets) is internal to Task 4 and may live in the search's private headers.

- [ ] **Step 1 (Claude): Write the failing tests in `EcoWorldStateTests.cpp`**

```cpp
// EcoSim.Planner.WorldState.DefaultsToFalse        Get(0) == false on a fresh state
// EcoSim.Planner.WorldState.SetThenGet             Set(3, true); Get(3) == true; Get(2) == false
// EcoSim.Planner.WorldState.ClearFact              Set(3, true); Set(3, false); Get(3) == false
// EcoSim.Planner.WorldState.IgnoresInvalidIds      Set(INDEX_NONE, true); Set(MaxFacts, true); state == FEcoWorldState()
// EcoSim.Planner.WorldState.EqualityAndHash        two states with the same facts compare equal and hash equal; differ after one Set
```

- [ ] **Step 2: Run `RunTests.bat`; expected: compile error naming `FEcoWorldState`**

- [ ] **Step 3 (Enrique): Implement `FEcoWorldState` in `EcoWorldState.h`**

Layout per Jacopin; a `uint64` bitset satisfies the tests and `MaxFacts = 64`.

- [ ] **Step 4: Run `RunTests.bat`; expected: 10 tests passing**

- [ ] **Step 5: Commit**

```bash
git add Plugins/EcoSim/Source/EcoPlanner
git commit -m "Add planner world state"
```

---

### Task 3: Action, goal, request and result types

**Files:**
- Create: `Plugins/EcoSim/Source/EcoPlanner/Public/EcoActionDef.h` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Public/EcoPlanTypes.h` (Enrique)

**Reading before this task:** none new.

**Interfaces:**
- Consumes: `FEcoFactId`, `FEcoWorldState`.
- Produces:
  ```cpp
  // EcoActionDef.h
  struct ECOPLANNER_API FEcoActionDef
  {
      FName DebugName;                     // for test messages and the M3 debugger
      TArray<FEcoFactId> Preconditions;    // facts that must be true before
      TArray<FEcoFactId> Effects;          // facts that become true after
      float Cost = 1.f;                    // > 0
  };

  // EcoPlanTypes.h
  struct ECOPLANNER_API FEcoGoal        { TArray<FEcoFactId> RequiredTrue; };
  struct ECOPLANNER_API FEcoPlanBudget  { int32 MaxNodes = 256; int32 MaxDepth = 8; };
  struct ECOPLANNER_API FEcoPlanRequest
  {
      FEcoWorldState Current;
      FEcoGoal Goal;
      TConstArrayView<FEcoActionDef> Actions;
      FEcoPlanBudget Budget;
  };
  enum class EEcoPlanStatus : uint8 { Found, NoPlan, BudgetExhausted };
  struct ECOPLANNER_API FEcoPlanResult
  {
      EEcoPlanStatus Status = EEcoPlanStatus::NoPlan;
      TArray<FEcoActionIndex> ActionIndices; // indices into Request.Actions, execution order (FEcoActionIndex = int32, declared in EcoActionDef.h)
      float TotalCost = 0.f;
      int32 NodesExpanded = 0;
  };
  ```
  Semantics pinned here, tested in Task 4: `Found` with an empty `ActionIndices` and `TotalCost == 0` when the goal already holds. Otherwise the search ends in one of three ways: a plan is found (`Found`); `NodesExpanded` reaches `MaxNodes`, or the open list empties after at least one node was cut by `MaxDepth` (`BudgetExhausted`: a bigger budget might have found a plan); the open list empties with no depth cuts (`NoPlan`: no budget would help).

- [ ] **Step 1 (Enrique): Write the two headers exactly as above**

Header-only; no `.cpp`. These are data, so there is nothing to test alone; Task 4's tests exercise them.

- [ ] **Step 2: Build with `RunTests.bat`; expected: 10 tests still passing**

- [ ] **Step 3: Commit**

```bash
git add Plugins/EcoSim/Source/EcoPlanner/Public
git commit -m "Add planner action, goal and plan types"
```

---

### Task 4: Regressive A* and the five rabbit cases

**Files:**
- Create: `Plugins/EcoSim/Source/EcoPlanner/Public/EcoPlanSearch.h` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/EcoPlanSearch.cpp` (Enrique)
- Create: `Plugins/EcoSim/Source/EcoPlanner/Private/Tests/EcoPlanSearchTests.cpp` (Claude)

**Reading before this task:** Sturtevant, Introduction to Search for Games (done; the framing: state, valid operators, apply an operator, no allocations during search) and Red Blob's A* (done; the open and closed list mechanics). Reread Orkin's section on regressive planning.

**Interfaces:**
- Consumes: everything from Tasks 1–3.
- Produces:
  ```cpp
  namespace EcoPlanner
  {
      ECOPLANNER_API FEcoPlanResult Plan(const FEcoPlanRequest& Request);
  }
  ```

- [ ] **Step 1 (Claude): Write the failing tests in `EcoPlanSearchTests.cpp`**

Shared fixture in an anonymous namespace: a registry with `KnowsWater`, `AtWater`, `Hydrated`; a `MakeRabbitActions()` helper returning `Explore {} -> {KnowsWater} 5`, `GoToWater {KnowsWater} -> {AtWater} 2`, `Drink {AtWater} -> {Hydrated} 1`; a `Names(Result, Actions)` helper that maps `ActionIndices` to `DebugName`s for messages.

```cpp
// EcoSim.Planner.Search.DrinkWhenWaterKnown
Current{KnowsWater}, Goal{Hydrated} → Found; names == [GoToWater, Drink]; TotalCost == 3
// EcoSim.Planner.Search.ExploreThenDrinkWhenUnknown
Current{}, Goal{Hydrated} → Found; names == [Explore, GoToWater, Drink]; TotalCost == 8
// EcoSim.Planner.Search.CheaperPlanWins
rabbit actions + DrinkFromPuddle {KnowsWater} -> {Hydrated} cost 4, Current{KnowsWater} → [GoToWater, Drink] (3 < 4)
same with DrinkFromPuddle cost 2 → [DrinkFromPuddle] (2 < 3)
// EcoSim.Planner.Search.UnreachableGoal
actions = [Explore] only, Goal{Hydrated} → NoPlan; ActionIndices empty
// EcoSim.Planner.Search.BudgetExhausted
ExploreThenDrink setup with Budget{MaxNodes = 256, MaxDepth = 2} → BudgetExhausted; ActionIndices empty
same with Budget{MaxNodes = 1, MaxDepth = 8} → BudgetExhausted
// EcoSim.Planner.Search.GoalAlreadySatisfied                                   (Review Focus 3)
Current{Hydrated}, Goal{Hydrated} → Found; ActionIndices empty; TotalCost == 0; NodesExpanded == 0
// EcoSim.Planner.Search.DoesNotRepeatSatisfiedEffect                            (Review Focus 4)
rabbit actions + Current{AtWater} (KnowsWater false), Goal{Hydrated} → Found; names == [Drink]; NodesExpanded < 10
// EcoSim.Planner.Search.IgnoresActionsWithoutEffects                            (Review Focus 5)
rabbit actions + Idle {} -> {} cost 0.1, Current{KnowsWater} → names == [GoToWater, Drink]
```

- [ ] **Step 2: Run `RunTests.bat`; expected: compile error naming `EcoPlanner::Plan`**

- [ ] **Step 3 (Enrique): Implement `EcoPlanner::Plan` in `EcoPlanSearch.h/.cpp`**

Regressive A*: the search node is the set of required facts not yet satisfied by `Request.Current`; start from `Goal.RequiredTrue`; expanding a node means, for each action with at least one effect in the node's unsatisfied set, removing those effects and adding the action's preconditions; cost `g` sums action costs, heuristic `h` counts unsatisfied facts. `h` is admissible only while every action's cost is at least its number of effects (an action with three effects and cost 1 would be underestimated); the rabbit actions satisfy that, so put the condition in a comment on `h` and leave weighting for a later task. Stop at an empty unsatisfied set. Count `NodesExpanded` on pop and apply the three endings pinned in Task 3. Reconstruct `ActionIndices` in execution order (the regressive chain reversed). Open and closed lists, priority queue choice and node storage are yours; Red Blob's A* guide covers the mechanics, and Sturtevant's advice applies: store the chain of actions rather than copies of states, and avoid allocating during the search where you can. One constraint now, so the second plan's determinism work is not a rewrite: never choose the next node or build the result by iterating a `TSet` or `TMap`. Use them only for membership ("visited?"), and keep the open list in a structure with a defined order (a heap or sorted array), so the same request always gives the same plan.

- [ ] **Step 4: Run `RunTests.bat`; expected: 18 tests passing; the run's test phase (from the first `Test Started` to `Automation Test Queue Empty` in the log timestamps) takes well under a second**

- [ ] **Step 5: Commit**

```bash
git add Plugins/EcoSim/Source/EcoPlanner
git commit -m "Add regressive A* planner with rabbit-world tests"
```

- [ ] **Step 6 (Claude): Tick M1 tasks "World state", "Action contract" and the test task in `docs/plan.md` with the date; update `docs/status.md`**

The A* task stays unticked until tie-breaking and the budget are covered by the next plan.
