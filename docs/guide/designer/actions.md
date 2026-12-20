# Actions

An action is something a creature can do: walk to water, drink, eat, sleep. Each action says when it can be used and what it changes, as **facts**. When a goal wins, the planner chains actions whose facts lead from what the creature believes now to what the goal requires.

## Facts

A fact is a yes-or-no statement the creature believes, named by a gameplay tag under `Fact`: `Fact.Hydrated`, `Fact.Location.Water`. Every fact is false unless something made it true.

- **Actions** read facts (preconditions) and change them (effects).
- **Goals** require facts (see [Goals](goals.md)).
- **Needs** turn their satisfied fact false when they grow past a threshold (see [Coming back to a need](needs.md#coming-back-to-a-need)).

A creature can use at most 64 different facts across its actions and goals. A fact past that limit is reported in the log, and the action or goal using it can never be planned.

Create fact tags in **Project Settings > Gameplay Tags**, under `Fact`.

## Adding actions to a creature

Actions are set on the creature's **Eco Agent** component, under **Actions** (see [Needs](needs.md) for adding the component). Add one entry per action, pick its type, and fill in its properties. Actions are read once, when the creature begins play. An entry left without a type is ignored, and the output log shows a warning with its place in the list each time a creature with it begins play.

> For now each creature holds its own actions. When species assets arrive, actions move there, so every rabbit shares one list.

### Action properties

Every action type has these:

| Property | What it does | Default |
|---|---|---|
| **Label** | The name the debugger shows, for telling apart two actions of the same type (Go To Water, Go To Food). Empty shows the type's name. | None |
| **Preconditions True** | Facts that must be true before the planner can choose this action. | Empty |
| **Preconditions False** | Facts that must be false before the planner can choose this action. | Empty |
| **Effects True** | Facts this action makes true when it succeeds. | Empty |
| **Effects False** | Facts this action makes false when it succeeds. A fact in both lists ends up true. | Empty |
| **Cost** | How costly the planner considers this action; it prefers the cheapest plan. The smallest value is 0.01. | 1 |

Effects apply only when the action succeeds. An action that fails or is interrupted changes no facts.

An action that lists a need's satisfied fact in **Effects True**, such as a Drink that makes `Fact.Hydrated` true, must bring that need below its **Satisfied Threshold** before it succeeds. If the need is still at or above the threshold when the action finishes, the action counts as failed: the fact stays false, the creature holds back from that goal for a while, and the output log shows a warning naming the action, the need and its value. Otherwise the fact would turn false again at once and the creature would repeat the action in a loop. Make the action last until the need is low enough, or give it more relief.

How far below the threshold the action leaves the need decides how soon the creature does it again, since the need has to grow back to the threshold first. With the default 180 seconds to desperate, a need grows 0.1 every 18 seconds: a Drink that stops 0.01 under a threshold of 0.5 is repeated in under 2 seconds, while one that brings thirst down to 0 lasts the creature 90 seconds.

### Action types

| Type | What it does |
|---|---|
| **Wait** | Waits for **Seconds** of simulation time, then succeeds. 0 succeeds at once. |
| **Wander** | Walks to a random point nearby, rests, and repeats. It never succeeds. See [Wander](#wander). |

More types (going to a resource, using it) come with targets.

### Wander

Wander keeps a creature moving when nothing is urgent. The creature needs a locomotion (see [Making a creature move](movement.md)).

To use it, give the creature a fallback goal (a goal with no Need, see [Goals](goals.md)) that requires a fact such as `Fact.Explored`, and list that fact in Wander's **Effects True**. Wander never succeeds, so the fact never turns true and the creature wanders until a more urgent goal takes over. A fallback goal with no Required Facts needs no action, so the creature would stand idle instead.

| Property | What it does | Default |
|---|---|---|
| **Radius** | How far from where the creature stands each point may be, in centimetres, measured flat. A radius inside the creature's arrival distance (its **Default Acceptance Radius**, plus 1.1 times its capsule radius with **Use Agent Radius** on) finds no point, and the log says so; one just above it almost never finds one. Below about 300 cm the search often misses on open ground. | 1000 |
| **Gait** | How the creature moves between points. Its animation reads it. | `Gait.Walk` |
| **Min Pause**, **Max Pause** | The rest after each point, in simulation seconds, random between the two. Keep Min at or below Max. | 1 and 3 |

- Every point is one the creature can walk to: on its NavMesh, connected to where it stands, and allowed by its AI controller's navigation filter. A point it already stands at is never picked.
- When no point is found, or a move finds no path or gets stuck, Wander rests and tries another point. Three of these in a row, with no arrival between them, fail it with the last reason: **NoReachablePoint**, **NoPath** or **Stuck**.
- Any other reason fails it at once: the creature has no locomotion (**NoLocomotion**), stands off its NavMesh (**OffNavMesh**), is set up wrong (**NoController** and the others in [Why a move fails](movement.md#why-a-move-fails)), or something else moved it (**Interrupted**).
- When the creature switches to another goal, Wander stops the creature's move.
- Points and rests are random, so two runs of the same level differ: where a creature is and when it gets somewhere change, and with them its later choices. Each choice is still decided the same way for the same state, so the debug view can explain it.

## Starting Facts

**Starting Facts** (on the component, under Actions) lists the facts that are true when the creature begins play, such as `Fact.Location.Burrow` for a rabbit that starts at home. Every other fact starts false, except a need's satisfied fact, which starts true on its own when the need starts below its threshold.

A starting fact that none of the creature's actions or goals mention is ignored, and so is a need's satisfied fact that no action or goal uses.

## Exclusive Fact Groups

An exclusive fact group is a set of facts of which at most one is true at a time, like an enum. Think of the group's parent tag as a question and the facts under it as its answers: `Fact.Posture` asks how the creature holds itself, and `Fact.Posture.Standing`, `Fact.Posture.Sitting` and `Fact.Posture.Lying` are the answers. No answer may be true, but never two.

List the parent tag under **Exclusive Fact Groups** (on the component, under Actions). Then:

- An action that makes `Fact.Posture.Lying` true also makes every other `Fact.Posture` fact false, without you listing them in its Effects False.
- A new fact under the parent joins the group on its own.
- Two starting facts in one group are reported in the log, since only one can be true.

The parent tag itself is not a fact; actions and goals use the tags under it.

Group only facts that can never be true together. Places can overlap: if food grows in the water, a creature eating it is at the food and at the water at once. With both in one group, reaching the food would make `Fact.Location.Water` false, and a thirsty creature would plan a walk to water it is already standing in. Keep such facts out of a group, and list in each action's Effects False only the facts it really ends.

## Running actions

A creature carries out its plan one action at a time, in order. When an action succeeds, its effects apply and the next one starts at once. When the last one succeeds, the creature chooses a goal again.

- **An action fails** (its target is gone, say): the plan stops, no effects apply, and the goal is held back for a while (see [Goals that fail](goals.md#how-a-creature-chooses)). The creature chooses a goal again at once.
- **A better goal can be reached**, or the plan's goal is met some other way: the running action is stopped. This is not a failure, and no effects apply.

The [debug view](../debugging/debug-view.md) shows the plan a creature is following, the step it is on, and why its last plan failed.

## What comes next

- **Lowering needs**: built-in actions such as Drink lowering a need's value as they run. Until then, a programmer can write one (see [C++ actions](../programmer/cpp-actions.md)).
