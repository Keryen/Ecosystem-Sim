# Goals

A goal is something a creature tries to achieve: drink, eat, rest, explore. Needs make goals urgent; the creature pursues the highest-scoring goal it can reach, and the planner works out the actions to reach it.

## How a creature chooses

- Each goal is driven by one need (Drink by thirst, Eat by hunger). Its **score** is that need's urgency times the goal's **weight**. See [Needs](needs.md) for how urgency comes from a need.
- The goal with the **highest score wins**, if the planner finds a way to reach it; otherwise the creature tries the next goal down. Of two equal scores, the goal listed first ranks first. The choice is deterministic: the same situation always gives the same choice, so you can always see why a creature did what it did. Two creatures differ because their needs differ.
- A goal with **no need** is a fallback goal, such as exploring. Its score is simply its weight, so it wins only when nothing else is urgent. Give every creature one, so it is never left without a goal. A fallback with no Required Facts makes the creature idle until its next re-score.
- **Goals already reached.** A goal whose Required Facts all hold is met and scores 0, so the creature turns to something else. It competes again once one of those facts turns false, for example when its need grows past the threshold (see [Coming back to a need](needs.md#coming-back-to-a-need)). A goal with no Required Facts is never met.
- **Sticking to a goal.** The goal the creature is already pursuing gets its score multiplied by **Current Goal Inertia**, so a rival must beat it clearly before the creature switches. This stops creatures flicking between two goals with similar scores.
- **When it chooses.** A creature re-scores its goals every **Evaluation Seconds**, not every frame, and sooner when its plan ends or one of its needs grows past its **Satisfied Threshold**. Creatures added together re-score at different moments, so a herd does not all change its mind on the same frame.
- **While a plan runs.** At each re-score the creature keeps its current plan, and its running action, unless a goal ranked above it can be reached; then it stops the running action and switches. On its way to a target it can also change to a better target (see [Changing target on the way](targets.md#changing-target-on-the-way)), or to a cheaper plan for the same goal (see [Changing to a cheaper way](actions.md#changing-to-a-cheaper-way)). Stopping this way is not a failure. A plan also stops when its goal is met, or when one of its actions can no longer be done, because its target no longer exists or a fact it needs has changed (see [When a plan can no longer be done](actions.md#when-a-plan-can-no-longer-be-done)), but not when its goal merely stops being urgent: while the plan runs, its goal's urgency can rise but not fall. So a Drink that lowers thirst little by little is not cut short by a goal that is less urgent than thirst was before it drank, and still finishes, so Hydrated turns true. A goal that has become more urgent than that can still interrupt it. A goal that failed recently (still held back, see below) never interrupts a plan this way; it waits until the creature is free.
- **Goals with no way to reach them.** When the planner finds no way to reach a goal, the creature tries the next goal down. This is not a failure: the goal keeps its score and is not held back, but it is not planned again until something it can use changes: a fact that it or the actions that can help with it need, or whether one of those actions has a target. At the next re-score after that happens (the rabbit sees food while it drinks, or a plant comes within its range), the goal is planned again and, if it can now be reached, it can interrupt what the creature is doing.
- **Goals that fail.** A goal fails when an action of its plan fails, including an action that leaves its need too high (see [Actions](actions.md)). A failed goal is held back for a while: its score is multiplied by **Failure Discouragement**, which recovers to normal over **Discouragement Seconds**, and it is not tried again for one re-score interval (**Evaluation Seconds**) after it failed. Meanwhile the creature turns to its next goal, or idles. After a failure because of a target, such as a blocked plant, the goal is neither held back nor made to wait while the creature has another target or way left to try, for up to its **Failed Target Seconds**: the creature goes for that one at once (see [Targets that failed](targets.md#targets-that-failed)). A goal so much heavier than the others that it still ranks first while held back is retried whenever the creature is free, at most once per re-score interval, until it works or its need drops; it does not interrupt the creature's other goals while held back, so they still finish.

### A worked example

A rabbit has Drink (weight 10, thirst), Eat (weight 10, hunger) and Explore (weight 0.2, no need). Its thirst urgency is 0.6 and its hunger urgency 0.55, and both needs are past their **Satisfied Threshold** (0.5 by default); below it their goals would be met and score 0.

| Goal | Score |
|---|---|
| Drink | 0.6 × 10 = 6 |
| Eat | 0.55 × 10 = 5.5 |
| Explore | 0.2 |

The rabbit goes to drink. While it does, Drink gets the inertia bonus (6 × 1.25 = 7.5), so hunger has to climb above 0.75 before Eat takes over. That stays true while it drinks: thirst falls, but Drink keeps scoring at least 7.5 until its plan ends.

## Setting up goals

Goals are set on the creature's **Eco Agent** component, under **Eco Sim > Goals** (see [Needs](needs.md) for adding the component).

1. Under **Goals**, add one entry per goal and fill in its properties.
2. Under **Goal Selection**, adjust how the creature chooses, or keep the defaults.

Goals are read once, when the creature begins play; editing a creature that is already playing has no effect on it.

> For now each creature holds its own goals. When species assets arrive, goals move there, so every rabbit shares one list.

### Goal properties

| Property | What it does | Default |
|---|---|---|
| **Tag** | The goal's name, a gameplay tag under `Goal` (for example `Goal.Drink`). The debugger shows goals by this tag. | None |
| **Required Facts** | What must be true for the goal to be reached, usually the satisfied fact of the goal's need (for example `Fact.Hydrated`; see [Coming back to a need](needs.md#coming-back-to-a-need)). The planner turns these into a plan. | Empty |
| **Need** | The need that makes this goal urgent (for example `Need.Thirst`). Leave empty for a fallback goal. | None |
| **Weight** | How much the goal matters compared with the creature's other goals. 0 or more; at 0 the creature never pursues it. | 1 |
| **Target Inertia** | How many times better a new target must be before the creature, on its way to another for this goal, changes to it. 1 changes to any better one; higher keeps the creature on its way. Each change makes the next one harder. The smallest value is 1. See [Changing target on the way](targets.md#changing-target-on-the-way). | 1.5 |
| **Cheaper Plan Margin** | How much cheaper another way to this goal must be before the creature, on its way to a target, leaves its plan for it, in the unit of the actions' **Cost**. With Move To Target's default Cost Per Distance, 0.5 is worth 5 m of walking. Higher keeps the creature on its way. Each change makes the next one harder. The smallest value is 0.1. See [Changing to a cheaper way](actions.md#changing-to-a-cheaper-way). | 0.5 |

Create goal tags in **Project Settings > Gameplay Tags**, under `Goal`.

### Goal Selection properties

| Property | What it does | Default |
|---|---|---|
| **Current Goal Inertia** | Multiplies the score of the goal the creature is pursuing. 1 means no favour; higher makes creatures stick to what they are doing. The smallest value is 1. | 1.25 |
| **Failure Discouragement** | Multiplies a goal's score right after an action of its plan failed. From 0 to 1: 0 blocks the goal at first; 1 does not hold it back. A goal the planner found no way to reach is not a failure and is not held back. | 0.1 |
| **Discouragement Seconds** | Seconds of simulation time for a failed goal to recover fully. Until then, unless Failure Discouragement is 1, it cannot interrupt what the creature is doing. 0 means failures are not held against a goal. | 30 |
| **Evaluation Seconds** | How often the creature re-scores its goals. Shorter reacts faster but costs more. The smallest value is 0.05 seconds. | 0.5 |

## Tuning tips

- **Use weight tiers.** Survival goals (drink, eat, flee) about ten times the weight of everyday ones (rest, socialise), and the fallback goal far below both. Then a desperate need always wins, and everyday goals fill the gaps.
- **Creatures switch goals too often?** Raise Current Goal Inertia a little (1.4, 1.5), or make the need curves less steep.
- **Creatures stay on a goal too long?** Lower Current Goal Inertia towards 1.
- **Creatures turn to another plant too easily, or walk past a better one?** That is the goal's **Target Inertia**, not Current Goal Inertia: raise it to keep them on their way, lower it towards 1 to make them change sooner.
- **Creatures turn from one kind of food to another on the way, or walk past a cheaper one?** That is the goal's **Cheaper Plan Margin**, when each kind has a walk of its own. If you change your actions' Costs or Cost Per Distance a lot, change it in proportion.
- **Require what the goal achieves, not where the creature stands.** Drink requires `Fact.Hydrated`; no fact says that the creature is at the water. To send a creature to a place, give it an action done there, with the **Target Kinds** of the walk, that makes the fact the goal requires true.
- **A creature never pursues a goal?** Check that its Need tag matches one of the creature's needs exactly; a goal driven by a need the creature does not have never scores above 0, and the output log says `EcoSim: goal <goal> is driven by <need>, a need the creature does not have, …` when the creature begins play.
- **A creature keeps retrying a goal that cannot work whenever it is free?** A goal far heavier than the rest still ranks first while held back. Put it in a lower weight tier, or lower Failure Discouragement so that a failure holds it back harder.

## Seeing goals in play

The [debug view](../debugging/debug-view.md) shows each creature's goals with their scores and the factors behind them, how planning went for each, the plan it is following, and why its last plan failed or could no longer be done.
