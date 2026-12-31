# Goals

A goal is something an agent tries to achieve: drink, eat, rest, explore. Needs make goals urgent; the agent pursues the highest-scoring goal it can reach (of goals that score almost the same, the cheapest to reach), and the planner works out the actions to reach it.

## How an agent chooses

- Each goal is driven by one need (Drink by thirst, Eat by hunger). Its **score** is that need's urgency times the goal's **weight**. See [Needs](needs.md) for how urgency comes from a need.
- The goal with the **highest score wins**, if the planner finds a way to reach it; otherwise the agent tries the next goal down. Of two equal scores, the goal listed first ranks first. When another goal scores almost as much as the best, the cost of reaching them decides (see [Near ties](#near-ties)). The choice is deterministic: the same situation always gives the same choice, so you can always see why an agent did what it did. Two agents differ because their needs differ.
- A goal with **no need** is a fallback goal, such as exploring. Its score is simply its weight, so it wins only when nothing else is urgent. Give every agent one, so it is never left without a goal. A fallback with no Required Facts makes the agent idle until its next re-score.
- **Goals already reached.** A goal whose Required Facts all hold is met and scores 0, so the agent turns to something else. It competes again once one of those facts turns false, for example when its need grows past the threshold (see [Coming back to a need](needs.md#coming-back-to-a-need)). A goal with no Required Facts is never met.
- **Sticking to a goal.** The goal the agent is already pursuing gets its score multiplied by **Current Goal Inertia**, so a rival must beat it clearly before the agent switches. This stops agents flicking between two goals with similar scores.
- **When it chooses.** An agent re-scores its goals every **Evaluation Seconds**, not every frame, and sooner when its plan ends or one of its needs grows past its **Satisfied Threshold**. Agents added together re-score at different moments, so a herd does not all change its mind on the same frame.
- **While a plan runs.** At each re-score the agent keeps its current plan, and its running action, unless a goal ranked above it can be reached; then it stops the running action and switches. On its way to a target it can also change to a better target (see [Changing target on the way](targets.md#changing-target-on-the-way)), or to a cheaper plan for the same goal (see [Changing to a cheaper way](actions.md#changing-to-a-cheaper-way)). Stopping this way is not a failure. A plan also stops when its goal is met, or when one of its actions can no longer be done, because its target no longer exists or a fact it needs has changed (see [When a plan can no longer be done](actions.md#when-a-plan-can-no-longer-be-done)), but not when its goal merely stops being urgent: while the plan runs, its goal's urgency can rise but not fall. So a Drink that lowers thirst little by little is not cut short by a goal that is less urgent than thirst was before it drank, and still finishes, so Hydrated turns true. A goal that has become more urgent than that can still interrupt it. A goal that failed recently (still held back, see below) never interrupts a plan this way; it waits until the agent is free.
- **Goals with no way to reach them.** When the planner finds no way to reach a goal, the agent tries the next goal down. This is not a failure: the goal keeps its score and is not held back, and it is planned again at each re-score. Once it can be reached (the rabbit sees food while it drinks, or a plant comes within its range), it can interrupt what the agent is doing.
- **Goals that fail.** A goal fails when an action of its plan fails, including an action that leaves its need too high (see [Actions](actions.md)). While the agent has something else to try for the goal, such as another plant or another action, it does so at once (see [When an action fails](actions.md#when-an-action-fails)). With nothing left, the goal is held back for a while: its score is multiplied by **Failure Discouragement**, which recovers to normal over **Discouragement Seconds**, and it is not tried again for one re-score interval (**Evaluation Seconds**) after it failed. Meanwhile the agent turns to its next goal, or idles. A goal so much heavier than the others that it still ranks first while held back is retried whenever the agent is free, at most once per re-score interval, until it works or its need drops; it does not interrupt the agent's other goals while held back, so they still finish. Nor is it the next one tried when another goal fails, so when two goals keep failing, a lower one still gets its turn. This holds while each try takes less than **Discouragement Seconds**. If one takes longer, a goal that scores clearly higher recovers during it and interrupts it.

### A worked example

A rabbit has Drink (weight 10, thirst), Eat (weight 10, hunger) and Explore (weight 0.2, no need). Its thirst urgency is 0.6 and its hunger urgency 0.52, and both needs are past their **Satisfied Threshold** (0.5 by default); below it their goals would be met and score 0.

| Goal | Score |
|---|---|
| Drink | 0.6 × 10 = 6 |
| Eat | 0.52 × 10 = 5.2 |
| Explore | 0.2 |

Eat scores less than 90% of Drink's 6, which is 5.4, so this is not a near tie (see below) and the rabbit goes to drink. While it does, Drink gets the inertia bonus (6 × 1.25 = 7.5), so hunger has to climb above 0.75 before Eat takes over. That stays true while it drinks: thirst falls, but Drink keeps scoring at least 7.5 until its plan ends.

### Near ties

A rabbit about as hungry as it is thirsty should take whichever is nearer. So when an agent is about to follow a new plan, every goal that scores at least 90% of the score of the best goal it can reach counts as tied with it. The agent plans each tied goal and follows the plan that **costs least**, with the costs of all its actions added up. If the costs are equal too, the higher score wins. **Near Tie Margin** sets how close a score must come: 0.1 means within 10% of the best.

Take the same rabbit with a hunger urgency of 0.55. The pond is 12 m away and the nearest plant 4 m, and its actions have their default costs:

| Goal | Score | Cost of its plan |
|---|---|---|
| Drink | 6 | (1 + 1.2) + 1 = 3.2 |
| Eat | 5.5, above 5.4 | (1 + 0.4) + 1 = 2.4 |

It eats first. On the way Eat gets the inertia bonus (5.5 × 1.25 = 6.88), so Drink does not take over at the next re-score.

- **What failed recently counts before cost.** A tied goal whose plan uses an action or a target that failed a short while ago loses to one whose plan uses neither, whatever they cost. If both use one, a failed action is better than a failed target (see [When an action fails](actions.md#when-an-action-fails)).
- **When one goal is clearly ahead, costs play no part.** However near the plant is, a rabbit that is much thirstier goes to the pond. Nor does a goal already met tie: it scores 0 until its need passes the **Satisfied Threshold**.
- **The inertia counts too.** When a plan is cut short, for example because the plant is gone, its goal still has the inertia bonus as the agent chooses again. At equal hunger and thirst of 0.6, Eat then scores 7.5 and Drink 6: no tie, so the rabbit goes to the next plant.
- **Goals are compared only when a new plan is chosen**: when the agent has no plan, or when a goal ranked above its current one can be reached. In the second case, only the goals ranked above the current one compete. A tie alone never ends a plan.
- **An agent on its way does not turn to something nearer for another goal.** If thirst passes its **Satisfied Threshold** first, the rabbit sets off for the pond, and it walks past a plant even if it grows as hungry on the way.
- **The costs of different goals count against each other.** With Move To Target's default Cost Per Distance, giving Eat a **Cost** of 2 instead of 1 makes a plant count as 10 m farther away in a near tie.
- **Keep fallback goals apart.** Of two fallback goals whose weights are within the margin, the agent always takes the cheaper one. A goal with no Required Facts costs nothing, so it wins any near tie: keep its weight well below the others.
- **Keep the margin narrower than the inertia can make up for**, or the agent can drop the goal it chose at the next re-score. With a Current Goal Inertia of 1.25 the margin must stay below 0.2; with another, below 1 − 1 / inertia. With an inertia of 1, only 0 works, which turns near ties off. A margin too wide is reported in the log (see [Messages in the log](#messages-in-the-log)).
- **Stay well below that limit if your agents walk far.** The other need keeps growing on the way, and a goal chosen from the edge of the margin has only a small lead. With the needs of [A first agent](first-agent.md) and thirst at 0.7, thirst turns a rabbit away from its plant after about 28 seconds with a margin of 0.1, 14 with 0.15 and 3 with 0.19. Steeper urgency curves shorten this.

## Setting up goals

Goals are set on the agent's **Eco Agent** component, under **Eco Sim > Goals** (see [Needs](needs.md) for adding the component).

1. Under **Goals**, add one entry per goal and fill in its properties.
2. Under **Goal Selection**, adjust how the agent chooses, or keep the defaults.

Goals are read once, when the agent begins play; editing an agent that is already playing has no effect on it.

> For now each agent holds its own goals. When species assets arrive, goals move there, so every rabbit shares one list.

### Goal properties

| Property | What it does | Default |
|---|---|---|
| **Tag** | The goal's name, a gameplay tag under `Goal` (for example `Goal.Drink`). The debugger shows goals by this tag. | None |
| **Required Facts** | What must be true for the goal to be reached, usually the satisfied fact of the goal's need (for example `Fact.Hydrated`; see [Coming back to a need](needs.md#coming-back-to-a-need)). The planner turns these into a plan. With none, the goal needs no action, so the agent stands idle whenever this goal wins. | Empty |
| **Need** | The need that makes this goal urgent (for example `Need.Thirst`). Leave empty for a fallback goal. | None |
| **Weight** | How much the goal matters compared with the agent's other goals. 0 or more; at 0 the agent never pursues it. | 1 |
| **Target Inertia** | How many times better a new target must be before the agent, on its way to another for this goal, changes to it. 1 changes to any better one; higher keeps the agent on its way. Each change makes the next one harder. The smallest value is 1. See [Changing target on the way](targets.md#changing-target-on-the-way). | 1.5 |
| **Cheaper Plan Margin** | How much cheaper another way to this goal must be before the agent, on its way to a target, leaves its plan for it, in the unit of the actions' **Cost**. With Move To Target's default Cost Per Distance, 0.5 is worth 5 m of walking. Higher keeps the agent on its way. Each change makes the next one harder. The smallest value is 0.1. See [Changing to a cheaper way](actions.md#changing-to-a-cheaper-way). | 0.5 |

Create goal tags in **Project Settings > Gameplay Tags**, under `Goal`.

### Goal Selection properties

| Property | What it does | Default |
|---|---|---|
| **Current Goal Inertia** | Multiplies the score of the goal the agent is pursuing. 1 means no favour; higher makes agents stick to what they are doing. The smallest value is 1. | 1.25 |
| **Near Tie Margin** | How close to the best score another goal must come to count as tied, as a share of that score, from 0 to 1. Of tied goals, the agent follows the one whose plan costs least. Higher lets cost decide more often; 0 always takes the best score. See [Near ties](#near-ties). | 0.1 |
| **Failure Discouragement** | Multiplies a goal's score right after an action of its plan failed, if the agent has nothing else to try for it. From 0 to 1: 0 blocks the goal at first; 1 does not hold it back. A goal the planner found no way to reach is not a failure and is not held back. | 0.1 |
| **Discouragement Seconds** | Seconds of simulation time for a failed goal to recover fully. Until then, unless Failure Discouragement is 1, it cannot interrupt what the agent is doing, nor be the next one tried when another goal fails. When goals fail one after another, the time of all of them counts from the last failure. 0 means failures are not held against a goal. | 30 |
| **Evaluation Seconds** | How often the agent re-scores its goals. Shorter reacts faster but costs more. The smallest value is 0.05 seconds. | 0.5 |

## Tuning tips

- **Use weight tiers.** Survival goals (drink, eat, flee) about ten times the weight of everyday ones (rest, socialise), and the fallback goal far below both. Then a desperate need always wins, and everyday goals fill the gaps.
- **Require what the goal achieves, not where the agent stands.** Drink requires `Fact.Hydrated`; no fact says that the agent is at the water. To send an agent to a place, give it something to do there: see [Sending an agent to a place](actions.md#sending-an-agent-to-a-place).
- **An agent never pursues a goal?** Check that its Need tag matches one of the agent's needs exactly; a goal driven by a need the agent does not have never scores above 0, and the log reports it (see [Messages in the log](#messages-in-the-log)).

### Which setting to change

Several settings keep an agent from changing its mind too easily, each for a different kind of change. Find what you see, check it in the [debug view](../debugging/debug-view.md), then change that setting a little at a time.

**The agent changes its mind too easily:**

| What you see | What the debug view shows | What to change |
|---|---|---|
| It turns back and forth between two goals. | **>** moves from one goal to the other, while **Last failure** and **Last stopped plan** stay as they were. | Raise **Current Goal Inertia** a little (1.4, 1.5), or make the needs' urgency curves less steep. |
| It drops a goal soon after a near tie. | **Won a near tie with** was under the plan it dropped. | Lower **Near Tie Margin** (see [Near ties](#near-ties)). |
| On its way, it turns to another target of the same kinds, such as another plant. | **Last switch** says **more than … times as good**. | Raise the goal's **Target Inertia**. |
| On its way, it turns to another way to the same goal, such as a kind of food with a walk of its own. | **Last change of plan** says **cheaper by more than …**. | Raise the goal's **Cheaper Plan Margin**. |
| It goes back to a target or an action that failed, with others left to try. | The same name returns under **Failed targets** or **Failed actions**. | Raise **Failure Memory Seconds** (see [How an agent chooses](targets.md#how-an-agent-chooses) in Targets). |
| It keeps trying a goal that cannot work whenever it is free. | **Last failure** keeps naming that goal. | Fix the cause, which that line names. If it can fail in normal play, lower **Failure Discouragement**, raise **Discouragement Seconds**, or put the goal in a lower weight tier. |
| It breaks off one goal for another that keeps failing, and never gets to its lower goals. | **Last failure** keeps naming the goal it changes to, and **Last stopped plan** stays as it was. | Fix what makes that goal fail, or raise **Discouragement Seconds** above the agent's longest try. |
| It sets off, then turns back to a need it has just dealt with. | **Last stopped plan** says that an action **needs** a fact **to be true**. | None of these settings: the need grows back too soon (see [When a plan can no longer be done](actions.md#when-a-plan-can-no-longer-be-done)). |

**The agent makes the wrong choice, or holds on to it too long:**

| What you see | What the debug view shows | What to change |
|---|---|---|
| It stays on a goal while another need is more urgent. | The other goal's score is just below that of the goal marked **>**, whose third factor is the inertia. | Lower **Current Goal Inertia** towards 1. At 1.11 or less, lower **Near Tie Margin** too (see [Near ties](#near-ties)). |
| It sets off for something far away when another need, almost as urgent, could be met nearby. | No **Won a near tie with** under the plan. | Raise **Near Tie Margin** a little (0.15), within the limits under [Near ties](#near-ties). |
| It goes for the nearer thing when another need is clearly more urgent. | **Won a near tie with** names the other goal. | Lower **Near Tie Margin**. |
| It walks past a better target of the same kinds. | **Last switch** does not change as it passes. | Lower the goal's **Target Inertia** towards 1. |
| It walks past a cheaper way to the same goal. | Under the plan, **another way costs …, not cheaper by more than …**. | Lower the goal's **Cheaper Plan Margin**. |

- **Where they are.** Target Inertia and Cheaper Plan Margin belong to one goal. The others apply to all of the agent's goals: Failure Memory Seconds is under **Eco Sim > Targets**, the rest under **Goal Selection**.
- **When Last switch or Last change of plan says that something failed recently**, the agent left what had failed, and neither the inertia nor the margin counted. Find out why it failed instead.
- **If you change your actions' Costs or Cost Per Distance a lot**, change Cheaper Plan Margin in proportion.

## Messages in the log

They appear in the output log when an agent begins play. They do not name the agent: to find it, play with one kind of agent at a time.

| Message | What it means | What to do |
|---|---|---|
| `EcoSim: goal <goal> is driven by <need>, a need the agent does not have, …` | No need of the agent has the goal's **Need** tag, so the goal always scores 0. A goal with no **Tag** is named by its place in the list, starting at 0. | Pick one of the agent's needs, or add the need. Leave **Need** empty only for a fallback goal. |
| `EcoSim: goal <goal> requires <fact>, but no action the agent can use makes it true, …` | None of the agent's actions with a **Cost** above 0 lists the fact in its **Effects True**, so the planner never finds a way to the goal. Often one of the two tags is wrong. | Add the fact to the Effects True of an action, or fix the tag. |
| `EcoSim: nothing makes the Required Facts of goal <goal> false, …` | No need and no action turns those facts false, so the agent reaches the goal once and never pursues it again, even as its need grows. | Require the **Satisfied Fact** of the goal's need, and fill it in on the need if it is empty (see [Coming back to a need](needs.md#coming-back-to-a-need)). |
| `EcoSim: Near Tie Margin is <n>, too wide for a Current Goal Inertia of <n>, …` | The agent can leave the goal it chose in a near tie at the next re-score (see [Near ties](#near-ties)). | Lower **Near Tie Margin** or raise **Current Goal Inertia**. A margin of 0 turns near ties off. |

## Seeing goals in play

The [debug view](../debugging/debug-view.md) shows each agent's goals with their scores and the factors behind them, how planning went for each, the plan it is following, and why its last plan failed or could no longer be done.
