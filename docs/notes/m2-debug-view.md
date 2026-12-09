# M2: debug view, plans and failures (executor piece 5)

Settled by Enrique on 2026-12-09 (his leans on all four choices). Sources re-read the same day: Conway's Tomb Raider slides (GDC 2015, slides 37-39), Orkin's F.E.A.R. paper (p15), and Epic's HTN Gameplay Debugger category in the 5.8 engine source (an empty stub; its helper lists a plan's task names with `* ` on the current step).

## Design note (what and why)

- The view already shows needs and goals. It gains what the creature is doing and why it isn't doing something else (the first two of Conway's three questions; the third, what it did before, is M3's history): the plan, the running action, the last failure, and for each goal how planning for it went at the last decision, including goals that were not searched.
- No plan at all gets its own line, the creature's "I've got nowhere to go!" (Orkin: dialogue that explains a lack of action, here for the designer), so an idle creature is never a mystery.
- As now, `EcoDebug::DescribeAgent` builds plain data (tag and action names, never ids), tested without a world, and the category only draws it.
- Debug code; the changes to runtime types are only what the view needs to read.

## Settled (2026-12-09, Enrique)

1. **Reading the plan.** `FEcoPlanCursor` keeps its actions private. Chosen: a const `GetActions()` on the cursor (planner module, one line). Other: copy the plan into `FEcoRunningPlan`, which duplicates it.
2. **Goals that were not searched.** A goal skipped for unchanged facts now gets the same `PlanStatus` as one just searched, and goals skipped while waiting to retry, or held back from interrupting after a failure, get none. Chosen: `FEcoGoalScore` gains why a goal was not searched (an enum: facts unchanged since its last search found no plan, waiting to retry, held back while busy), set in `UpdatePlan` where each skip happens. Other: a single "reused" flag, which leaves the other two skips unexplained.
3. **The plan's lines.** Chosen: `Plan for Goal.Drink` then one line per step, with `>` on the running step as for goals; a step's line is its action name. Other: one joined line (`GoToWater > Drink`), shorter but harder to scan once plans grow.
4. **The last failure.** Chosen: always shown when there is one, with its age: `Last failure  Goal.Drink, Drink, NeedNotRelieved, 3.2 s ago`. Other: hide it after a while, which hides it just when a designer comes back to look.

## After the planning-chat audit of e3896fa..9036eef (2026-12-09)

- B1 fixed, a creature not scored yet, or with no goals, now says so instead of "no goal scores above 0"; the line formats above match what is printed.
- T2: the debug structs serialize in EcoAgentDebug (`operator<<`), so a world-free test round-trips them; the category's FRepData only adds the actor name and the creature flag.
