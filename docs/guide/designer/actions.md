# Actions

An action is something an agent can do: walk to water, drink, eat, sleep. Each action says when it can be used and what it changes, as **facts**. When a goal wins, the planner chains actions whose facts lead from what the agent believes now to what the goal requires.

## Facts

A fact is a yes-or-no statement the agent believes, named by a gameplay tag under `Fact`: `Fact.Hydrated`, `Fact.NestBuilt`. Every fact is false unless something made it true.

- **Actions** read facts (preconditions) and change them (effects).
- **Goals** require facts (see [Goals](goals.md)).
- **Needs** turn their satisfied fact false when they grow past a threshold (see [Coming back to a need](needs.md#coming-back-to-a-need)).

**Where the agent stands is not a fact you name.** EcoSim works out whether it is at a target from the **Target Kinds** of its actions (see [Walking to a target, then using it](#walking-to-a-target-then-using-it)).

An agent can use at most 64 different facts across its actions and goals. Each different set of Target Kinds that an action is done at takes one of them. A fact past that limit is reported in the log, and no plan can use an action that needs it true or reach a goal that requires it.

Create fact tags in **Project Settings > Gameplay Tags**, under `Fact`. The fact lists of actions and goals offer only tags under it.

## Adding actions to an agent

Actions are set on the agent's **Eco Agent** component, under **Eco Sim > Actions** (see [Needs](needs.md) for adding the component). Add one entry per action, pick its type, and fill in its properties. Actions are read once, when the agent begins play. An entry left without a type is ignored, and the output log shows a warning with its place in the list each time an agent with it begins play.

> For now each agent holds its own actions. When species assets arrive, actions move there, so every rabbit shares one list.

### Action properties

Every action type has these:

| Property | What it does | Default |
|---|---|---|
| **Label** | The name the debugger shows, for telling apart two actions of the same type (Go To Water, Go To Food). Empty shows the type's internal name, such as `EcoAction_MoveToTarget`, so give every action one. | None |
| **Preconditions True** | Facts that must be true when this action starts, already or because an earlier action of the plan makes them so. Once it runs, they can change. So a condition for a whole trip, such as being fed to go and mate, belongs on the action done at the end of it, not on the walk (see [When a plan can no longer be done](#when-a-plan-can-no-longer-be-done)). | Empty |
| **Preconditions False** | Facts that must be false when this action starts, in the same way. | Empty |
| **Effects True** | Facts this action makes true when it succeeds. | Empty |
| **Effects False** | Facts this action makes false when it succeeds. A fact in both lists ends up true. | Empty |
| **Cost** | How costly the planner considers this action; it prefers the cheapest plan, also between goals that score almost the same (see [Near ties](goals.md#near-ties)). Some types add to it depending on the situation, as Move To Target does with distance. The smallest value is 0.01. | 1 |
| **Target Kinds** | The kinds of target this action works on, tags under `Target`; empty for an action with no target. While the agent has chosen no target of these kinds, the planner leaves the action out. The action is done at that target, so the agent needs a Move To Target with the same kinds to get there. See [Targets](targets.md). | Empty |

Effects apply only when the action succeeds. An action that fails or is interrupted changes no facts.

An action that lists a need's satisfied fact in **Effects True**, such as a Drink that makes `Fact.Hydrated` true, must bring that need below its **Satisfied Threshold** before it succeeds. If the need is still at or above the threshold when the action finishes, the action counts as failed, with the reason **NeedNotRelieved**: the fact stays false, the agent tries the action last for a while (see [When an action fails](#when-an-action-fails)), and the output log shows a warning naming the action, the need and its value. Otherwise the fact would turn false again at once and the agent would repeat the action in a loop. Make the action last until the need is low enough: with [Relieve Need](#relieve-need), set **Done At** below the threshold.

How far below the threshold the action leaves the need decides how soon the agent does it again, since the need has to grow back to the threshold first. With the default 180 seconds to desperate, a need grows 0.1 every 18 seconds: a Drink that stops 0.01 under a threshold of 0.5 is repeated in under 2 seconds, while one that brings thirst down to 0 lasts the agent 90 seconds.

### Action types

| Type | What it does |
|---|---|
| **Wait** | Waits for **Seconds** of simulation time (2 by default), then succeeds. 0 succeeds at once. |
| **Wander** | Walks to a random point nearby, rests, and repeats. It never succeeds. See [Wander](#wander). |
| **Move To Target** | Walks to the target chosen for its **Target Kinds**, and succeeds when it arrives. See [Move To Target](#move-to-target). |
| **Relieve Need** | Lowers one of the agent's needs until it is low enough: drinking, eating, resting. See [Relieve Need](#relieve-need). |

A programmer can write more types (see [C++ actions](../programmer/cpp-actions.md)).

### Wander

Wander keeps an agent moving when nothing is urgent. The agent needs a locomotion (see [Making an agent move](movement.md)).

To use it, give the agent a fallback goal (a goal with no Need, see [Goals](goals.md)) that requires a fact such as `Fact.Explored`, and list that fact in Wander's **Effects True**. Wander never succeeds, so the fact never turns true and the agent wanders until a more urgent goal takes over. A fallback goal with no Required Facts needs no action, so the agent would stand idle instead.

| Property | What it does | Default |
|---|---|---|
| **Radius** | How far from where the agent stands each point may be, in centimetres, measured flat. A radius inside the agent's arrival distance (its **Default Acceptance Radius**, plus 1.1 times its capsule radius with **Use Agent Radius** on) finds no point, and the log says so; one just above it almost never finds one. Below about 300 cm the search often misses on open ground. | 1000 |
| **Move Effect** | A Gameplay Effect the agent has while it walks, and not while it rests; its tags tell the animation and other systems. See [Telling the animation how it moves](movement.md#telling-the-animation-how-it-moves). | None |
| **Min Pause**, **Max Pause** | The rest after each point, in simulation seconds, random between the two. Keep Min at or below Max. | 1 and 3 |

- Every point is one the agent can walk to: on its NavMesh, connected to where it stands, and allowed by its AI controller's navigation filter. A point it already stands at is never picked.
- When no point is found, or a move finds no path or gets stuck, Wander rests and tries another point. Three of these in a row, with no arrival between them, fail it with the last reason: **NoReachablePoint**, **NoPath** or **Stuck**.
- Any other reason fails it at once: the agent has no locomotion (**NoLocomotion**), stands off its NavMesh (**OffNavMesh**), has its movement locked as it sets off for a point (**MovementLocked**), or is set up wrong (**NoController** and the others in [Why a move fails](movement.md#why-a-move-fails)).
- If something else stops the walk (**Interrupted**), it does not fail: the plan stops, and the agent plans again at once (see [When a plan can no longer be done](#when-a-plan-can-no-longer-be-done)).
- When the agent switches to another goal, Wander stops the agent's move.
- Points and rests are random, so two runs of the same level differ: where an agent is and when it gets somewhere change, and with them its later choices. Each choice is still decided the same way for the same state, so the debug view can explain it.

### Move To Target

Move To Target walks the agent to the target chosen for its **Target Kinds**. The agent needs a locomotion (see [Making an agent move](movement.md)), and the actor it walks to an Eco Target component (see [Targets](targets.md)). It arrives at the locomotion's **Default Acceptance Radius**. On the way it can change to a clearly better target of the same kinds (see [Changing target on the way](targets.md#changing-target-on-the-way)), or leave its plan for a clearly cheaper one (see [Changing to a cheaper way](#changing-to-a-cheaper-way)).

| Property | What it does | Default |
|---|---|---|
| **Cost Per Distance** | What each centimetre between the agent and its target, in a straight line, adds to **Cost**, so the planner prefers plans whose targets are nearer. At 0.001, 10 m add 1, as much as one more action with the default Cost. 0 ignores distance. It affects which goal the agent pursues only in a [near tie](goals.md#near-ties), and never which target is chosen: Priority By Distance does that. | 0.001 |
| **Priority By Distance** | How good a target is by its straight-line distance: a curve type, a range of distances and the priority at each end. The agent goes to the target with the highest priority it can reach. See [What makes a target better](targets.md#what-makes-a-target-better). | The nearer, the better |
| **Move Effect** | A Gameplay Effect the agent has while it walks; its tags tell the animation and other systems. See [Telling the animation how it moves](movement.md#telling-the-animation-how-it-moves). | None |

#### Walking to a target, then using it

Give the walk and the action done at the target the same **Target Kinds**. That is the whole link: both work on the same target, and the planner knows that the action is done where the walk ends.

| | Move To Target, labelled Go To Water | Relieve Need, labelled Drink |
|---|---|---|
| **Need** | | `Need.Thirst` |
| **Target Kinds** | `Target.Water` | `Target.Water` |
| **Effects True** | | `Fact.Hydrated` |

For a goal that requires `Fact.Hydrated`, the agent plans Go To Water, then the drink. If it already stands at the water, it plans only the drink.

About being at a target:

- **It has no setting.** The agent counts as at its target when the walk there succeeds, and EcoSim checks again at each goal re-score. So it can be up to one **Evaluation Seconds** out of date.
- **The kinds must be exactly the same**, in any order. A walk to `Target.Plant` does not serve an action done at `Target.Plant.Clover`. The log says so when an action has no walk to its kinds, or a walk goes where no action is done (see [Messages in the log](#messages-in-the-log)).
- **Several walks can serve one action**, such as a slow and a fast one, and several actions can be done at one target. They all name the same kinds.
- **Going to one target counts as leaving the others**, so a plan that visits two places walks to each.
- **An action with no Target Kinds is done anywhere**, wherever the agent stands. A Drink without them needs no walk, so the agent drinks on the spot. If it was the only action done at the water, the log says that the walk there goes where no action is done.
- **A goal cannot require a place.** Require what the agent does there instead (see [Tuning tips](goals.md#tuning-tips)).

What counts as standing at a target is in [Arriving at a target](movement.md#arriving-at-a-target).

#### Sending an agent to a place

An agent goes to a place because it has something to do there. To make a rabbit rest at its burrow:

1. Give the burrow an **Eco Target** with a **Kind** of its own, such as `Target.Burrow`, within the agent's **Sense Range** of where it roams.
2. Add a Move To Target for `Target.Burrow`.
3. Give the action done there the same **Target Kinds**: here, the Rest of [A first agent](first-agent.md).

Its goal stays as it was. The rabbit now walks to the burrow whenever it is tired, because its need keeps growing back.

With no need behind it, the action can be a **Wait** that makes a fact such as `Fact.BurrowChecked` true, for a goal that requires that fact and has a **Weight** above the fallback goal's. The agent then goes only once: nothing turns such a fact false again, unless another action has it in **Effects False**.

#### Two ways to reach one goal

To let an agent choose between two kinds of food by cost, give each kind its own walk and its own action, with their own **Target Kinds**. Both eating actions make `Fact.Fed` true:

| | Cost | Target Kinds |
|---|---|---|
| Go To Clover (Move To Target) | 1, plus distance | `Target.Plant.Clover` |
| Eat Clover | 1 | `Target.Plant.Clover` |
| Go To Grass (Move To Target) | 1, plus distance | `Target.Plant.Grass` |
| Eat Grass, the second choice | 2 | `Target.Plant.Grass` |

Both eating actions are a [Relieve Need](#relieve-need) for `Need.Hunger`. Give each plant in the level the **Kind** `Target.Plant.Clover` or `Target.Plant.Grass`. If you start from [A first agent](first-agent.md), these four replace its Go To Food and Eat: that pair takes any plant, so it would nearly always be the cheapest way.

While you test, start the agent hungry, with a **Starting Value** above the need's **Satisfied Threshold**: below it Eat is already met, and the agent ignores the food.

Add up each way. The cheaper one is the plan:

| | Clover | Grass | The agent eats |
|---|---|---|---|
| Clover 15 m away, grass 3 m | (1 + 1.5) + 1 = 3.5 | (1 + 0.3) + 2 = 3.3 | Grass |
| Clover 10 m away, grass 3 m | (1 + 1) + 1 = 3 | (1 + 0.3) + 2 = 3.3 | Clover |

- **One pair of actions that names both kinds** makes no such choice: it goes to the plant with the highest priority, normally the nearest, whatever its kind.
- **Each way costs what the target chosen for it costs.** The agent first chooses the best target of each set of kinds the goal can use, then the planner compares the ways. When something other than distance ranks the targets, such as a programmer's action that prefers richer plants, a better plant farther away makes its own way cost more, and another way can win because of it.
- **Distance adds at most Sense Range times Cost Per Distance** to a walk, 2 with the defaults. Between ways with one walk each, a larger difference in Cost always decides.
- **Every distance is measured from where the agent stands when it plans**, even for the second walk of a plan that visits two places.
- **A way that uses something that failed a short while ago comes last**, however cheap it is (see [When an action fails](#when-an-action-fails)).
- **Between plans of equal cost**, the one with fewer actions wins.
- **A plan has at most 8 actions.** A goal that needs more reads **no plan short enough** in the debug view.

#### Changing to a cheaper way

An agent on its way can also change its mind between two ways: walking to clover, it turns to grass that has just grown near it. At each goal re-score it compares what is left of its plan with the cheapest other way to the same goal, and changes when the other way costs less by more than the goal's **Cheaper Plan Margin**, 0.5 by default (see [Goal properties](goals.md#goal-properties)).

With Move To Target's default costs, an agent walking to clover changes to grass closer than:

| Clover still | Eat Clover and Eat Grass both cost 1 | The same, after one change | Eat Grass costs 2, as above |
|---|---|---|---|
| 20 m away | 15 m | 10 m | 5 m |
| 15 m away | 10 m | 5 m | Never |
| 10 m away | 5 m | Never | Never |
| 5 m away | Never | Never | Never |

The other way round, with Eat Grass at 2, an agent walking to grass changes to clover up to 5 m *farther* than the grass it has left, and after one change only to clover nearer than the grass.

- **Only what is left counts.** The part already walked is not in the comparison, so the nearer the agent gets, the harder it is to turn it away. But when the food it goes to costs more to eat than the other by more than the margin, as grass does here, it can turn away right up to arrival.
- **Each change makes the next one harder**: twice the margin after one, three times after two. Changes of target count too. The count goes on through a change of plan, and starts again when a walk arrives or the agent makes a new plan for any other reason.
- **Only on its way.** An agent that is eating finishes, however cheap the other way.
- **Another plant of the same Target Kinds is not another way.** For those the agent compares priorities (see [Changing target on the way](targets.md#changing-target-on-the-way)).
- **What failed recently counts before cost.** An agent whose plan uses an action or a target that failed a short while ago leaves it for any way of a better rank, whatever that costs, and never turns to a cheaper way of a worse one (see the ranks in [When an action fails](#when-an-action-fails)).
- **It is not a failure.** The goal is not held back.

The planner knows only costs. If the nearer food is worse, say so in its **Cost**, or the agent will take it whenever it is near enough. Cost changes only the choice, not what the food does: to make one fill the agent less, raise the **Done At** of its [Relieve Need](#relieve-need).

#### When the walk fails

A walk that fails is not tried again: the action fails at once, with the move's reason (see [Why a move fails](movement.md#why-a-move-fails)). What the agent then tries last depends on that reason:

- **It found no path or got stuck** (NoPath, Stuck): the target (see [Targets that failed](targets.md#targets-that-failed)).
- **Anything else**, such as a movement lock (MovementLocked): the walk itself, whatever its target (see [When an action fails](#when-an-action-fails)).

A walk that something else stops, such as another system that uses its AI Controller, has not failed (Interrupted): the agent plans again at once, and usually sets off for the same target.

If it has nothing else to try, its goal is held back for a while.

A movement lock, as an animation can set, only pauses a walk under way. But a new walk ordered during the lock fails at once as **MovementLocked**, also when it is the same agent changing its mind: to a better target, to a cheaper way, because its target was moved, or because its plan can no longer be done.

If the target disappears during the walk, that is not a failure (see [When a target disappears](targets.md#when-a-target-disappears)).

### Relieve Need

Relieve Need brings one of the agent's needs down at a steady speed, then succeeds. Add it once for each thing the agent does about a need, and name each with its **Label**: Drink, Eat, Rest.

| Property | What it does | Default |
|---|---|---|
| **Need** | The need it lowers, one of the agent's own **Needs**. | None |
| **Seconds To Relieve** | Seconds of simulation time to bring the need from 1 (desperate) to 0 (satisfied). The smallest value is 0.1. | 5 |
| **Done At** | The need's value at which the action succeeds, from 0 (satisfied) to 1 (desperate). | 0 |

The action lasts **Seconds To Relieve** times what it takes off the need: the need's value as it starts, minus **Done At**. With the defaults, an agent that begins to drink at 0.6 takes 3 seconds; with Done At at 0.2, 2 seconds. The need goes on growing during the walk there.

To make an agent drink, eat or rest:

1. List the need's **Satisfied Fact**, such as `Fact.Hydrated`, in **Effects True**, and keep **Done At** clearly below the need's **Satisfied Threshold**. Above it the action counts as failed; at it or just below, the agent repeats the action almost at once (see [Action properties](#action-properties)).
2. For something done at a place, give it the **Target Kinds** of the walk that goes there (see [Walking to a target, then using it](#walking-to-a-target-then-using-it)). Without them the agent skips the walk and drinks from wherever it stands. For something done anywhere, such as resting, leave them empty.

[A first agent](first-agent.md) shows a drink, a meal and a rest with every setting.

About Relieve Need:

- **The need does not grow while the action runs.** It grows again at its own speed when the action ends.
- **What was relieved stays.** An agent interrupted halfway through a drink keeps what it drank, but its satisfied fact stays false, so it comes back to finish once that goal scores highest again (see [Coming back to a need](needs.md#coming-back-to-a-need)).
- **Nothing shows it.** The action plays no animation and gives the agent no effect or tag, so an agent that drinks just stands still; the debug view names the action. For more, a programmer writes an action (see [C++ actions](../programmer/cpp-actions.md)).
- **The target is not used up.** Any number of agents can drink from one pond for ever.
- **It only fails when it is set up wrong**: as **NeedMissing** when Need is empty or is not one of the agent's needs, which the log also reports, and as **NeedNotRelieved** when Done At is above the need's Satisfied Threshold. If its target disappears, the plan ends without a failure (see [When a target disappears](targets.md#when-a-target-disappears)).

## Starting Facts

**Starting Facts** (on the component, under Actions) lists the facts that are true when the agent begins play, such as `Fact.NestBuilt` for a rabbit that already has its nest. Every other fact starts false, except a need's satisfied fact, which starts true on its own when the need starts below its threshold.

A starting fact that none of the agent's actions or goals mention is ignored, and so is a need's satisfied fact that no action or goal uses.

## Exclusive Fact Groups

Some facts replace each other, like an enum. Think of the group's parent tag as a question and the facts under it as its answers: `Fact.Posture` asks how the agent holds itself, and `Fact.Posture.Standing`, `Fact.Posture.Sitting` and `Fact.Posture.Lying` are the answers. List the group's parent tag under **Exclusive Fact Groups** (on the component, under Actions), for example `Fact.Posture`. Then, for all the facts under it:

- An action that makes `Fact.Posture.Sitting` true also makes every other `Fact.Posture` fact false, without you listing them in its Effects False.
- A new posture fact joins the group on its own, because it sits under the same parent.
- Two facts of one group that start true are reported in the log, since they exclude each other. A need's Satisfied Fact can be one of them, as it starts true on its own.
- All the facts of a group can be false, unlike an enum, which always has a value: an agent starts in no `Fact.Posture` unless one is in its **Starting Facts**.
- Places need no group: going to one target already counts as leaving the others.

The parent tag itself is not a fact; actions and goals use the tags under it. One that uses the parent is reported in the log, because the parent does not become true when a fact under it does.

## Running actions

An agent carries out its plan one action at a time, in order. When an action succeeds, its effects apply and the next one starts at once. When the last one succeeds, the agent chooses a goal again.

- **An action fails** (its way is blocked, say): the plan stops, the action's effects do not apply (those of the actions already finished stay), and the agent chooses again at once. If there is another way to the goal, it takes that one, unless another goal now scores higher (see below).
- **A better goal can be reached**, or the plan's goal is met some other way: the running action is stopped. This is not a failure, and no effects apply.
- **A clearly cheaper way to the same goal appears** while the agent walks to a target: the walk is stopped and the new plan starts (see [Changing to a cheaper way](#changing-to-a-cheaper-way)). This is not a failure either.
- **The plan can no longer be done**: the plan ends, and the agent chooses again without holding the goal back (see [When a plan can no longer be done](#when-a-plan-can-no-longer-be-done)).

The [debug view](../debugging/debug-view.md) shows the plan an agent is following, the step it is on, and why its last plan failed or could no longer be done.

### When an action fails

The agent remembers what failed for its **Failure Memory Seconds** (60 by default; see [How an agent chooses](targets.md#how-an-agent-chooses) in Targets), and tries it last. What it remembers depends on the cause:

- **The target was to blame**, as when a walk gets stuck: that target, for the whole time, even if the agent gets to it meanwhile. Other targets of the same kinds are as good as before (see [Targets that failed](targets.md#targets-that-failed)).
- **Anything else**: the action itself, whatever its target and whichever goal uses it. It is forgotten sooner if it succeeds.

The ways to a goal have three ranks, and the agent takes one of the best rank there is:

1. a way that uses nothing that failed;
2. a way that uses an action that failed;
3. a way that uses a target that failed.

Cost decides only between ways of the same rank. Say a tired rabbit can dig a burrow and sleep there, or walk to a bush and sleep under it, which costs more. The programmer's Dig fails, as the ground is too hard. The rabbit sets off for the bush at once, and for the next minute it does not try to dig while it can reach a bush. After that, digging is the cheapest way again, and it tries once more.

- **The goal is held back only when nothing is left to try** (see [Goals that fail](goals.md#how-an-agent-chooses)). After a failure that was not a target's, that means no way of rank 1; after one that was, none of rank 1 or 2. Until then the agent tries each way once, however long that takes. A goal that becomes more urgent still interrupts it, but a less urgent one waits.
- **What failed can be tried again before its time is over.** Failure Memory Seconds only decides the order. When the goal is tried again, by default after 30 seconds behind another plan such as a Wander, and nothing of rank 1 is left, the agent takes the best of what failed. If every way failed, that is the same one each time, until another is forgotten and gets its turn.
- **Nothing is forgotten on the way.** While the agent follows a plan for a goal, it remembers every action and target that failed and that the goal can use, even past Failure Memory Seconds. So a long walk is not cut short to try again what failed before it. The same if its plan can no longer be done, as when another agent eats its plant, and it makes another for the same goal. Once the agent turns to a goal that cannot use them, or its plan ends well, those past their time are forgotten.
- **An action that always fails is easy to miss**, as the agent gets by without it. Look under **Failed actions** in the [debug view](../debugging/debug-view.md), which gives the reason.

### When a plan can no longer be done

Things change while an agent carries out its plan. The plan stops when:

- **a target no longer exists**: the one the current action works on, or one that an action still to come needs, if the plan has not taken another (see [When a target disappears](targets.md#when-a-target-disappears));
- **a fact that an action still to come needs has changed**, and no action before it sets it right. Say a rabbit must be fed to mate, and grows hungry again on its way to its mate. The only fact that changes on its own is a need's **Satisfied Fact**: it turns false when the need grows past its threshold;
- **something outside stops a walk**, such as another system that uses the agent's AI Controller. The agent usually sets off again at once. If something stops it over and over, it keeps trying, with a message in the output log each time (see [Messages in the log](movement.md#messages-in-the-log)).

If the target of the *current* action disappears, the food it is eating or walking to, the agent notices at once. If only an *action still to come* is affected, it depends on what the agent is doing:

| The agent is | It notices |
|---|---|
| About to start its next action | Before that action starts, so it never starts one that leads nowhere. |
| Walking to a target with Move To Target | At the next goal re-score, within **Evaluation Seconds**. It does not walk on for nothing. |
| Doing anything else, such as eating or waiting | When that action ends. |

The plan then ends. This is not a failure: the goal is not held back, a walk under way stops without changing any facts, and the agent chooses again at once or, after a walk, at its next update.

This is normal now and then. If the same fact stops the same goal again and again, the need grows back before the plan can finish: the rabbit eats, sets off, grows hungry on the way and turns back to eat, without ever mating. Nothing fails, so the log says nothing; the debug view's **Last stopped plan** line shows it. Give the agent more time: bring the need further down when it eats, raise its **Satisfied Threshold**, make it grow more slowly, or put what it walks to nearer.

Some changes do not end a plan:

- **The preconditions of the action already running.** They matter only when it starts. An agent pushed away from the water while it drinks finishes its drink.
- **Where the agent stands.** Once the plan counts the agent as being at a target, it does so until the plan ends, even if the target is moved.
- **A fact of the goal itself.** If a goal requires both Fed and Hydrated, and the agent grows hungry again on its way to the water, it still drinks. Then it plans for the goal again.

## Messages in the log

All but the last two appear when an agent begins play; those two appear each time the action runs. They name the action, fact or need, but not the agent: to find it, play with one kind of agent at a time. Messages marked *ensure* also log `Ensure condition failed` with a list of code calls, once per session; the message beside it is what matters.

| Message | What it means | What to do |
|---|---|---|
| `EcoSim: action <n> in the list is empty, …` | An entry of **Actions** has no type. The number is the one the list shows, starting at 0. | Pick a type, or remove the entry. |
| `EcoSim: fact <fact> kept as an unknown fact; …` (*ensure*) | The agent's actions and goals use more than 64 different facts, and this one did not fit. | Use fewer facts. |
| `EcoSim: fact <fact> and another fact start true in one exclusive group; …` (*ensure*) | Two facts that exclude each other are both true at the start. | Leave one out of **Starting Facts**. If one is a need's **Satisfied Fact**, move it out of the group. |
| `EcoSim: an action or goal uses <fact> as a fact, …` | The tag is listed under **Exclusive Fact Groups**, so it names a group. Used as a fact, it does not turn true or false with the facts under it. | Use one of the facts under it. If it is not meant to be a group, remove it from **Exclusive Fact Groups**. |
| `EcoSim: action <action> needs <fact> to be both true and false, …` | The same fact is in **Preconditions True** and **Preconditions False**. It can never be both, so the planner never uses the action. | Leave the fact in only one of the two lists. |
| `EcoSim: action <action> makes <fact> both true and false; …` | A fact in **Effects False** is also in **Effects True**. It ends up true, so listing it in Effects False does nothing. | Remove it from **Effects False**. If the action should make it false, remove it from **Effects True** instead. |
| `EcoSim: action <action> needs a target but has no Target Kinds, …` | The action works on a target, but names no kinds, so it never gets one and fails each time: Move To Target as **NoTarget**, a programmer's action with a reason of its own. | Fill in the action's **Target Kinds**. |
| `EcoSim: action <action> is done at its target, but no action goes to <kinds>, …` | No Move To Target names exactly these **Target Kinds**, so the agent can use the action only when it already stands at such a target. | Add a Move To Target with the same Target Kinds, or make the two sets the same. |
| `EcoSim: action <action> goes to <kinds>, but no action is done there, …` | A walk leads to a target where the agent has nothing to do, so it never uses the walk. A walk with effects of its own gets no message, as a goal may need them. | Give the action to do there the same **Target Kinds**, or remove the walk. |
| `EcoSim: no room for the fact of being at <kinds>, …` (*ensure*) | Being at each different set of Target Kinds takes one of the 64 facts, and this one did not fit. The agent never uses the action the message names. | Use fewer facts. |
| `EcoSim: <action> succeeded but left <need> at …` | The action finished with the need still at or above its **Satisfied Threshold**, so it failed as **NeedNotRelieved** (see [Action properties](#action-properties)). | With Relieve Need, set **Done At** below the threshold. A programmer's action must last longer or relieve more. |
| `EcoSim: action <action> lowers <need>, a need the agent does not have, …` | A Relieve Need has an empty **Need**, or one that is not among the agent's **Needs**, so it fails as **NeedMissing**. | Pick one of the agent's needs, or add the need. |

## What comes next

- **Resources**: water and plants that run out and grow back. For now a target is never used up.
