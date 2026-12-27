# M2.18 Failed actions

Settled on 2026-12-25: Enrique took Option 1 on the three questions. Extends the rule of m2-blocked-targets.md from targets to actions, and settles what point 6 of m2-executor.md left open.

Sources re-read by Claude on 2026-12-25: Orkin, Three States and a Plan (a soldier whose door is blocked records it and re-plans for the same goal another way); Evans, Representing Personality Traits as Conditionals (Sims repeating an action that never delivers was a large source of bugs). Neither says how long to remember a failure.

## Design note (what and why)

- Today an action that fails without blaming a target is forgotten at once: only its goal is held back. When the goal is tried again, the same cheapest plan wins and fails again, although another way would work.
- After this change the agent remembers the action for a while and tries the goal's other ways first, at once, with no fallback in between.
- When the goal has no other way nothing changes: it is held back as today.
- The sample's rabbit has one way to each goal, so it behaves as before. This is for the next species, and for M2 to keep what its plan promises.

## What happens in each situation

Measured in a throwaway version, in 10 simulated minutes with a fallback goal and the memory at 60 s.

| Situation | Today | After |
|---|---|---|
| The cheap way always fails, a dearer one works | The cheap one starts 20 times, the other never | One failure, then the other way in the same update |
| The same, with the goal coming back every 45 s | Never met | Met 13 times; the broken way is tried again 7 times |
| Every way fails | The first starts 20 times | Both are tried at once, then the goal is held back; 11 and 10 starts |
| The only way fails | Held back, tried again after about 30 s | The same, unless the locomotion cannot tell (rule 3) |
| The only way to eat failed a moment ago, and now the nearest plant is blocked | Goes to the next plant | The same (rule 2) |
| The other way is a walk longer than the memory | Never tried | Finished (rule 4) |
| On the way to a target that failed, another way opens, with an action that failed (not measured) | Turns to it | The same (rule 4) |
| An action fails without blame while the locomotion cannot tell what is within reach (not measured) | Held back, tried again after about 30 s | Tried again after one re-score interval (rule 3) |

## Rules

1. An action that fails without blaming a target is remembered, with its reason and time. It is forgotten when it succeeds or when its time is over; an action that ends well but leaves its need unrelieved (`NeedNotRelieved`) has failed. A failure that blames a target is still the target's, not the action's.
2. A goal is searched in this order, until there is a plan: without the failed actions and the failed targets; without the failed targets only; with everything. With only the first and the last, a goal whose only eat had failed was held back 30 s beside a free plant.
3. After a failure that blames no target, the goal is not held back if the first of those searches finds a plan. After one that blames a target, what decides is as today. After either, while the locomotion cannot tell what is within reach, the goal is not held back but waits one re-score interval (m2-blocked-targets.md, point 5). The limit is the same: a goal that has been failing for Failure Memory Seconds is held back. That time starts again when the goal is met, when a target it was using is gone, or (since 2026-12-26, decisions.md) when another goal takes over while this one has a way left: it interrupts the running plan, or its plan is followed in the update in which this one's failed. A goal that is held back, or only waits while the locomotion cannot tell, keeps its time. Known limit: a walk that goes well counts, so a goal whose other way was a walk longer than the memory is held back if that walk then fails.
4. On the way, a plan is left for any plan found by an earlier search of rule 2, whatever they cost: nothing failed is best, then a failed action, then a failed target. Between plans of the same search, cost decides, with Cheaper Plan Margin as today. An action that had failed when the plan was made still counts as failed on the way, even once its time is over, until it succeeds (since 2026-12-26, decisions.md). Without this, the agent turned back each time the memory ended and never finished a longer walk. A change of plan on the way keeps these marks, as it keeps `TargetChanges`; a plan made for any other reason starts without them.
5. The memory belongs to the agent, not to one goal: every goal that can use the action tries it last.
6. Among tied goals (m2-near-ties.md), plans are compared by what they use, in the three levels of rule 4: nothing that failed is best, then a failed action, then a failed target. Cost decides between plans of the same level. Added on 2026-12-25 (decisions.md). Without it, a plant that just failed wins a tie for being near.

Cost: up to three searches for a goal instead of two, only while something it can use has failed.

## Proposed: nothing is forgotten on the way to a goal (2026-12-27, waits for Enrique)

Enrique took the direction (Option 1 of the audit's Question 1); this is the rule to settle. Once settled, it is written into rules 3 and 4 and into point 2 of m2-blocked-targets.md, and this section goes.

**Why.** Failure Memory Seconds has two jobs: how long a failure is remembered, and how long a goal may go on failing. The time spent walking counts in both, so an agent whose tries take long forgets the first target, or is held back, before it reaches the one that works.

**The rule**
1. While the agent follows a plan for a goal, or that plan has just failed, no failure of an action the goal can use is forgotten, targets included. Every other failure is forgotten after Failure Memory Seconds, as today, and an action still when it succeeds.
2. A goal is held back only when nothing is left to try, with no limit of time. It always ends, as each failure leaves one thing less to try.
3. While the locomotion cannot tell what is within reach, there is no knowing what is left, so the limit stays there: the goal waits one re-score interval after each failure, for at most Failure Memory Seconds in a row. That time starts again when the goal is met, held back, or fails while the locomotion can tell.
4. Failure Memory Seconds at 0 still turns the memory off: every failure holds its goal back.

**What it replaces**
- The marks of a plan (rule 4, `FEcoRunningPlan::FailedActions`): the agent's own memory does their job. It also covers targets, so an agent no longer turns back to a blocked one on the way, which settles Question 2 of M2.18.2.
- Two of the things that end a goal's row of failures: a target that is gone, and another goal taking over.
- The known limits about a walk longer than the memory (rule 3) and about many blocked targets (m2-blocked-targets.md).

**Measured** in a throwaway version, with test actions for 10 simulated minutes: seven plants, the nearest ones blocked, a fallback goal and default settings. The fallback's column is its share of the time.

| One try takes | Blocked | Free plant reached: today | After | Fallback: today | After |
|---|---|---|---|---|---|
| 10 s | 4 | 41 s | 41 s | 29% | 40% |
| 20 s | 3 | 60 s | 60 s | 25% | 20% |
| 20 s | 4 | never | 81 s | 25% | 20% |
| 20 s | 6 | never | 121 s | 25% | 20% |
| 31 s | 3 | never | 93 s | 22% | 10% |
| 61 s | 2 | never | 122 s | 18% | 5% |
| 5 s | all 7 | never | never | 45% | 60% |
| 20 s | all 7 | never | never | 25% | 20% |

In these runs the free plant fails too once reached, so the share of the fallback is that of an agent that never eats. Of the 477 tests, four fail: each empties the memory by hand or expects it empty during a walk, and would be rewritten. Point 3 was not tried: the throwaway version kept what ends the row today.

**Costs**
- An agent tries everything in reach before it turns to a less urgent goal: seven blocked plants at 20 s each take it 140 s, where today it is held back after about 60 s. A goal that becomes more urgent still interrupts it at any re-score.
- A goal that is interrupted forgets what is older than Failure Memory Seconds, and can try it again when it comes back. The same as today.
- The debug view can list a failure older than Failure Memory Seconds, so its text must say that it is kept while the goal is pursued.

## Settings and debug view

`Failure Memory Seconds`, 60 by default: how long the agent remembers a target or an action that failed. It is today's Failed Target Seconds with a wider name, renamed without a redirect, as no asset holds the old property (checked 2026-12-26); 0 turns both memories off. The debug view lists the failed actions beside the failed targets, with the reason and how long ago, and says "failed recently" next to an action left out of a plan only for that; one that also has no target, or one that failed, says so instead, as its own failure is not what closes it. A badly made action must stay visible, since the agent now copes with it.

A near tie says why each goal lost: its plan costs more, it costs the same and the goal ranks lower, or it uses an action or a target that failed (rule 6). `FEcoTiedGoal` keeps that reason, and the winner no longer says "none costs less" when cost is not why it won. Added on 2026-12-25 (decisions.md).

## Questions

**Question 1. How long an action is remembered.**
- Option 1 (Claude's lean): as long as a failed target, 60 s, with one setting for both, which then needs a wider name.
- Option 2: Discouragement Seconds, 30 s. No renaming, and a failure counts for the same time everywhere. The broken way is tried more often (12 times instead of 7 above). At 0 it needs a guard, or an action that fails at once would be planned again at every update.
- Option 3: a setting of its own. More control, and one more number to explain.

**Question 2. Failures that are not the action's fault** (`Interrupted`, `MovementLocked`).
- Option 1 (Claude's lean): they count too. A simple rule, and the agent does something at once. The cost: after a push, it can take a dearer way for up to a minute.
- Option 2: they don't count. The goal is then held back as today, also when it has another way.
- Either way, what happens when there is no other way stays an open question (open-questions.md, "With the first animation that locks movement").

**Question 3. When to build it.**
- Option 1 (Claude's lean): after M2.17, which changes the same search in `UpdatePlan`. The tied goals then get this rule with little extra work (rule 6).
- Option 2: before M2.17. This one repairs a promise of the plan and that one adds a behaviour.

## Pieces

- M2.18.1 The setting's new name; remember the action, search in the new order, hold back only when nothing else is left; tied goals follow the same order, and the debug view says why each one lost (rules 1, 2, 3, 5 and 6).
- M2.18.2 On the way (rule 4).
- M2.18.3 The debug view.
- M2.18.4 Guides: Actions, Goals, Targets, the debug view and the C++ page.

M2.18.1 and M2.18.2 are committed together: without the second, a plan changes back to the failed action at the next re-score.

## Left out

- Raising the cost of a failed action (Graham's discouragement for repeating one): how much is hard to choose, and the action wins again when the other way is dear enough.
- Remembering which target or place an action failed at without blaming it: M5, with the open question about failed targets and other actions.
- A warning in the log for each failure: some are normal in play. An action that leaves its need unrelieved already logs one.
