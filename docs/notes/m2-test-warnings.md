# M2: unexpected warnings fail tests

Open question T2 and T3 (audit of 3f23a08..8a567e3), raised again by the review of locomotion 2d (B4, D2). Enrique took the lean on 2026-12-10: a test base, as its own piece after 2d. Points 2 and 3 settled by Enrique on 2026-12-11: Claude's leans.

## Design note (what and why)

- Today an unexpected warning doesn't fail a test (Core's `FAutomationTestBase::bElevateLogWarningsToErrors` defaults to false and is read from the `AutomationControllerSettings` section of the engine ini, which neither the engine's base config nor the project sets; the settings object's own default of true doesn't reach it), so every "stays quiet" claim in the notes can't fail, and a warning that fires too often goes unnoticed.
- Ensures fire once per session, so a check that relies on one passes on the second run in the same editor session (the 2d review showed a mutation surviving that way). Failing on the warning closes this too, for every ensure that comes with a warning (five didn't; see the review line).
- The setting must travel with the plugin: a project config doesn't ship on Fab, and it would also change every other plugin's tests in the project.

## Points

1. **Mechanism.** Settled: a test base class overriding `FAutomationTestBase::ElevateLogWarningsToErrors()` to return true (virtual, AutomationTest.h). The log device turns a warning into an error when it does (AutomationTest.cpp, `GetAutomationLogLevel`). Other: the project config, rejected above.
2. **Scope.** Lean: every test in the plugin, EcoSim and EcoPlanner, benchmarks included; one small base in each module's test header (`EcoSimTests.h`, `EcoPlannerTests.h`), since EcoPlanner's header is private and EcoPlanner has no Engine. Other: EcoSim only, leaving the planner's warnings unchecked.
3. **How a test uses it.** Lean: the engine's `IMPLEMENT_CUSTOM_SIMPLE_AUTOMATION_TEST(Class, Base, Name, Flags)` written out in each test, so a reader sees the engine macro. Other: an EcoSim wrapper macro, shorter but one more thing to learn.
4. **Expected messages.** They keep working: `AddEvent` checks `IsExpectedMessage` after the elevation, and an expected warning matches an elevated one (AutomationTest.cpp). Confirmed by the first run.
5. **Warnings the first run brings out.** Each is either the engine behaving normally in a test world (it becomes an expected message, with the reason) or a test's own mistake (fixed). Listed in the commit.

**Tests:** a hand mutation shows a repeat of an ensured warning now fails the test (the 2d "no request-id check" case, run so its ensure is already used up); then the whole suite stays green.

**Done (2026-12-11):** all 257 plugin tests (252 tests, 5 benchmarks) use their module's base; the first run brought out no unexpected warning, so nothing new is expected. The 2d mutation (no request-id check) now also fails IslandFailsWithNoPath, which hits the same refusal as ControllerFilterIsUsed after its ensure is used up and so passed before.

**Review (piece-reviewer, high, 2026-12-11; Enrique took the leans):** five ensures had no warning: the planner's negative budget and cost of 0 or less (`EcoPlanner::Plan`, now logging to a new `LogEcoPlanner`), `FEcoAgentState::UpdateSatisfiedFacts` and the executor's missing action slot (`EcoPlanExecution::Tick`) now warn every time, and their tests count the warning; `FEcoActionResult::Failed` keeps only its ensure, since the executor already warns each time and names the action. The bases also override `SuppressLogWarnings` and `SuppressLogErrors` to false (the second added after the planning-chat audit of the locomotion task: that setting drops the elevated warnings and real errors alike, AutomationTest.cpp `GetAutomationLogLevel`), so neither project setting can hide them from these tests; a project that suppresses all logs or a log category still can. Any warning during a test counts against it, from any system (coding standard).

**Done when:** every plugin test uses its module's base; docs/coding-standards.md says an unexpected warning fails a test and how to expect one; decisions.md records it; the open question closes.
