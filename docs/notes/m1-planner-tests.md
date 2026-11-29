# M1: test scaffolding and the planner's public API

## Design note (what and why)

- Tests live in `Plugins/EcoSim/Source/EcoPlanner/Private/Tests/`, written with the classic `IMPLEMENT_SIMPLE_AUTOMATION_TEST` under `#if WITH_DEV_AUTOMATION_TESTS`, flags `EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter`, names `EcoSim.Planner.<Case>`. Same pattern as the engine's `GameplayTagQueryTests.cpp`; `AutomationTest.h` is in Core, so EcoPlanner gains no dependency. CQTest (built on the same base, needs Engine) is reserved for tests that need a world, from M2 on.
- Test facts are native tags defined in the test file with `UE_DEFINE_GAMEPLAY_TAG_STATIC` (`Test.Fact.*`), so tests need no project tag config and never leak into the sample content.
- Skarupke's rules apply: every test is a pure call (registry, actions, current state, goal → plan) with no world; it runs in under 10 ms; one case per test so a failure says what broke; tests are added only to iterate on a feature or to reproduce a bug (the four audit bugs become regression tests).
- `RunTests.bat` at the project root runs the `EcoSim.*` tests headless (`-nullrhi`, unattended) so running them is faster than opening the editor; they also appear in Session Frontend.
- Order: (1) scaffolding plus one smoke test that compiles and passes; (2) the public API shape is fixed in headers (sketch below); (3) the five rabbit cases from the plan are scaffolded against it as failing tests; (4) world state (after Jacopin), action contract and search are implemented until the tests are green.
- Why test-first: the five cases pin the planner's API from the outside before any internals exist, which is where the API gets its shape from.

## Public API sketch (proposal; names and shapes to settle before step 3)

```cpp
FEcoFactRegistry Registry;                         // GameplayTag -> compact index, built once per species
const FEcoFactId KnowsWater = Registry.Register(TAG_Test_KnowsWater);
const FEcoFactId AtWater    = Registry.Register(TAG_Test_AtWater);
const FEcoFactId Hydrated   = Registry.Register(TAG_Test_Hydrated);

FEcoWorldState Current;                            // bitset over registry indices
Current.Set(KnowsWater, true);

TArray<FEcoActionDef> Actions;                     // plain structs: preconditions, effects, cost
Actions.Add({ /*Pre*/ { AtWater }, /*Effects*/ { Hydrated }, /*Cost*/ 1.f });   // Drink
Actions.Add({ { KnowsWater },      { AtWater },  2.f });                          // GoToWater
Actions.Add({ {},                  { KnowsWater }, 5.f });                        // Explore

const FEcoGoal Goal{ { Hydrated } };               // facts that must be true at the end
const FEcoPlanRequest Request{ Current, Goal, Actions, /*Budget*/ { MaxNodes, MaxDepth } };
const FEcoPlanResult Result = EcoPlanner::Plan(Request);   // Status (Found, NoPlan, BudgetExhausted) + ordered action indices + nodes expanded
```

In the game nothing registers facts or actions by hand: `EcoSim` converts the species asset into these structs once per species (collect the tags its actions and goals mention, register them, turn each `FEcoAction` into an `FEcoActionDef`). The tests feed the structs directly because they test the library, not the asset layer.

Left open until Jacopin is read: how enum facts and the "which facts are specified" mask are stored inside `FEcoWorldState`. The API above does not depend on that choice.

Update (2026-11-27): the world state stays one `uint64` of booleans. Enum facts moved to M2 ("Action contract, part 2"), to be decided together with negative effects (decisions.md, 2026-11-26).
