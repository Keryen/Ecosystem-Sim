# Targets

A **target** is something a creature goes to and uses: a clover patch, a pond, a burrow. Any actor becomes a target with an **Eco Target** component. Actions name the **kinds** of target they work on, and each creature chooses, for each of them, the best target it can reach within its **Sense Range**: the nearest, unless you or a programmer rank them another way.

## Making an actor a target

1. **Kinds.** In **Project Settings > Gameplay Tags**, add your kinds under `Target`, such as `Target.Plant.Clover`, `Target.Plant.Grass` and `Target.Water`. EcoSim declares none of its own. Group them as your actions need them: an action that names `Target.Plant` works on clover and grass alike.
2. **The component.** Add the **Eco Target** component (under EcoSim in the Add Component list) to the actor, and set its **Kind**. Without a Kind the actor is not a target, and the output log says so when it begins play.
3. **Where it stands.** Keep the actor's pivot on ground the NavMesh covers. A pivot in the middle of a pond, or high on a tree, cannot be reached (see **TargetOffNavMesh** below), and moving the component or the mesh inside the Blueprint does not help: the actor's own location counts. For a pond, place small actors along its shore, each with an Eco Target of kind `Target.Water`. The creature then goes to the best of them it can reach, normally the nearest.
4. **What it blocks.** A mesh with collision cuts a hole in the NavMesh around itself, so an actor whose pivot is inside its own mesh can be out of reach: with the default settings, a solid block 40 cm wide already is. What to do depends on its size:
   - No part of the mesh is farther from the pivot than the creature's **Default Acceptance Radius** (50 cm by default): turn off **Can Ever Affect Navigation** on the mesh (an advanced property under Navigation). The creature then arrives beside it.
   - Larger, and creatures can walk through it, such as tall grass: turn off its collision with creatures as well.
   - Larger and solid, such as a tree: place small actors around it as targets, as for a pond.
5. **Check it.** Play, and select in the [debug view](../debugging/debug-view.md) a creature that needs this kind now, such as a thirsty one for water. Its Targets section names the target it chose. **not looked for** says nothing about your target, only that the creature has no use for one yet.

| Property | What it does | Default |
|---|---|---|
| **Kind** | What kind of target this is, a tag under `Target`. Read once, when the actor begins play. | None |

A target exists from the moment its actor begins play until it ends play: destroying the actor, or streaming its level out, removes it, and creatures no longer see it.

## Moving a target

A target stays where its actor was when the component began play, which is before the actor's own **Event BeginPlay**. Creatures go to that stored location, not to the actor, so after moving the actor, call **Update Location** on its Eco Target component. This covers:

- moving the actor in its own Event BeginPlay, or any time later from a Blueprint;
- a physics body that falls or rolls when play starts: turn on **Generate Wake Events** on the body (an advanced property under Physics, off by default), then bind its **On Component Sleep** event and call Update Location there, once it has settled;
- an actor attached to something that moves: call Update Location once the parent has settled. If it rarely settles, leave at least 10 seconds between calls.

A creature already walking there with **Move To Target** turns to the new place. Until the next call, creatures go to the last stored place. Each change finds the path again and restarts the check for a blocked creature, which takes about 5 seconds: with calls closer together than that, a blocked creature never fails as **Stuck** and keeps trying.

The [debug view](../debugging/debug-view.md) shows how far a target's actor stands from its stored location, once that is 1 cm or more, for the targets it names, such as the one chosen.

## Actions that need a target

An action that works on a target names its kinds in **Target Kinds** (see [Action properties](actions.md#action-properties)):

- A target counts if its Kind is one of the action's kinds or under one of them: `Target.Plant` takes `Target.Plant.Clover`. `Target` alone takes every target.
- With several kinds, the creature picks the best target of any of them. One action naming every kind a creature eats picks one food among them all; separate actions per kind each pick the best of their own, and the planner compares their costs (see [Two ways to reach one goal](actions.md#two-ways-to-reach-one-goal)).
- **Actions that must work on the same target name the same set of kinds.** The creature chooses one target per different set, so a "walk to the food" and an "eat the food" that both name `Target.Plant` go to and eat the same clover, while one naming `Target.Plant` and another naming `Target.Plant.Clover` could pick two different plants. The order of the kinds in a set does not matter.
- Leave Target Kinds empty for an action done anywhere, such as Wander. A Wait with Target Kinds is done at its target, like any other action.

An action with Target Kinds is done at its target, so the planner puts a walk there before it. For the walk, use **Move To Target** with the same kinds (see [Walking to a target, then using it](actions.md#walking-to-a-target-then-using-it)).

## How a creature chooses

At each goal re-score the creature goes down its goals from the highest score, and looks for targets just before it plans each one. It looks only for the kinds named by the actions that can help with that goal, and stops at the goal it follows, or, before it chooses a new plan, after the goals tied with the best one it can reach (see [Near ties](goals.md#near-ties)). So a creature that is not thirsty does not look for water, and one that is busy eating does not look for the water of a less urgent Drink.

For each different set of those kinds, it chooses the target:

1. whose Kind matches the set,
2. that is closer than its **Sense Range**, measured in a straight line from where it stands, height included,
3. that has not failed recently, if it can reach one that has not (see [Targets that failed](#targets-that-failed)),
4. that has the highest **priority** (see [What makes a target better](#what-makes-a-target-better)), and of equal ones, the nearest. A full tie always goes the same way, so the same situation gives the same choice,
5. and that it can reach: its locomotion tests the targets in that order and stops at the first within reach.

Both are on the **Eco Agent** component, under **Eco Sim > Targets**:

| Property | What it does | Default |
|---|---|---|
| **Sense Range** | How far the creature senses targets, in a straight line in any direction, in centimetres. 0 senses nothing. Read once, when the creature begins play. | 2000 |
| **Failure Memory Seconds** | How long, in seconds of simulation time, the creature remembers what failed and tries it last: a target, if the action failed because of it (see [Targets that failed](#targets-that-failed)), or else the action (see [When an action fails](actions.md#when-an-action-fails)). Keep it longer than the creature takes to try several targets, walks included. Once a goal has been failing for this long, its next failure holds it back (see [Goals](goals.md#how-a-creature-chooses)), even with something left to try. That time starts again when the goal is met, when another goal takes over while this one has a way left, when a target it was using is gone, such as a plant eaten whole, or with the first failure after a hold-back. 0 turns the memory off. Read once, when the creature begins play. | 60 |

What another **Failure Memory Seconds** changes:

- **Longer**: the creature keeps away for longer from what failed, also once it would work again, and takes farther or dearer ways meanwhile.
- **Shorter**: it goes back to what failed sooner. If one failed try takes longer than this (a blocked walk pushes for about 5 seconds), the second failure already holds the goal back, with other targets or ways still untried.
- **0**: every failure holds the goal back at once. When the goal is tried again, the creature takes the same best way as before, so its other ways get no turn.

**A creature knows only the targets within its Sense Range**, and forgets one as soon as it is out of range. With no water in range, a thirsty creature turns to its next goal, normally exploring, and drinks only if it happens to come near some. So place water and food within Sense Range of wherever your creatures roam.

**While no target is chosen for a set, the actions naming it are left out of planning**, as if the creature did not have them. A goal that needs one of them reads **no plan** in the debug view, and is planned again at the re-score that chooses one: the creature looks for a goal's targets before it plans the goal.

It looks for no targets for a goal that is met, scores 0, waits to be tried again after a failure, or is held back while another plan runs.

### What makes a target better

A target's **priority** says how good it is for the creature: a number, 0 or more, that its actions give. Only the ratio between two priorities matters: at twice the priority, a target is twice as good.

Of the built-in actions, only **Move To Target** ranks targets, by distance, with its **Priority By Distance**:

| Property | What it does | Default |
|---|---|---|
| **Curve Type** | How the priority goes from one end of Output Range to the other as the distance crosses Input Range. Linear changes it evenly; Exponential Out changes it most near the start of the range. | Exponential Out |
| **Input Range** | The distances between which the priority changes, in centimetres. Outside them it stays at the nearer end's priority. | 100 to 2000 |
| **Output Range** | The priority at each end: Min goes with Input Range's Min, Max with its Max. Min can be above Max, for a priority that falls with distance. | 1 to 0.05 |

With the defaults the nearest target always wins:

| Distance | 1 m or less | 2 m | 3 m | 5 m | 7 m | 10 m | 15 m | 20 m or more |
|---|---|---|---|---|---|---|---|---|
| Priority | 1 | 0.71 | 0.51 | 0.27 | 0.16 | 0.09 | 0.06 | 0.05 |

- **Fit Input Range to the Sense Range.** Beyond its Max every target has the same priority. The creature still chooses the nearest, but on its way it never changes to another at the same priority.
- **Keep Output Range above 0.** A target at 0 comes after every other that has not failed, and Target Inertia (below) cannot hold a creature to it, as any priority above 0 beats 0 times the inertia.
- **Every action that names the set ranks it**, also those of other goals, and their priorities are multiplied. Two walks with the same Target Kinds, a slow and a fast one, count distance twice. It leaves the order as it was, but makes the creature change targets more easily. To count it once, set the Output Range of one of them to 1 and 1.

What to use for the choice you want:

| You want | Do this |
|---|---|
| The nearest target of several kinds | One walk and one action that name all the kinds. |
| One kind preferred over another, unless it is much farther | A walk and an action for each kind, with different costs (see [Two ways to reach one goal](actions.md#two-ways-to-reach-one-goal)). |
| The richest, ripest or safest target of the same kinds | A programmer's action that ranks targets by it (see [How good a target is](../programmer/cpp-actions.md#how-good-a-target-is)). Its priority is multiplied by the walk's, so distance still counts. |

### Changing target on the way

A creature walking to a target with **Move To Target** can change to another of the same Target Kinds, such as a plant that has just grown nearby. It looks at each goal re-score, and changes when:

- **another is clearly better**: its priority is more than the goal's **Target Inertia** times the priority of the one it is walking to, both measured from where the creature stands now. The default is 1.5 (see [Goal properties](goals.md#goal-properties)). Each change makes the next one harder: twice the inertia after one, three times after two. Leaving a plan for a cheaper one counts as a change too, and the count goes on in the new plan. Leaving a target it can no longer reach, or changing before it sets off, does not count; it starts again when a walk arrives or the creature makes a new plan for any other reason. So a creature does not keep turning back and forth between two targets;
- **it can no longer reach its own**, whatever the inertia;
- **its own failed recently** and the other did not, whatever the inertia. It never leaves a target it can still reach that has not failed for one that has.

With the default Priority By Distance and Target Inertia:

| Distance left to its target | It changes to one closer than | After a first change, only to one closer than |
|---|---|---|
| 20 m | 11 m | 7.2 m |
| 10 m | 7.8 m | 5.2 m |
| 5 m | 3.7 m | 1.6 m |
| 2 m | It keeps its own | It keeps its own |

For another Target Inertia, multiply. With 2 and 10 m left, a new target needs more than 2 × 0.09 = 0.18: one at 5 m (0.27) is enough, one at 7 m (0.16) is not.

- **Only the target changes.** The plan goes on with its goal, its actions and their kinds. Turning from clover to grass that another walk names is a change of plan, decided by cost: see [Changing to a cheaper way](actions.md#changing-to-a-cheaper-way).
- **Once it arrives, it keeps the target.** The actions done there use the one it walked to, even if a better one appears.
- **Before it sets off**, while an earlier action of the plan runs, there is no inertia: the plan takes the target chosen at each re-score, if the action that goes there accepts a new one, as Move To Target does. The one exception is a target that failed recently, which does not replace one that has not and is still within reach.
- **The curve matters as much as the inertia.** The inertia compares priorities, so a flatter Priority By Distance makes changes rarer, and the table above holds only for the default curve. With an Output Range of 1 and 1 the creature still sets off for the nearest target, but distance never makes it change on the way.

### Targets that failed

A creature that cannot get to a target does one of two things, depending on whether the NavMesh shows what is in the way:

| | The NavMesh does not reach the target | The NavMesh reaches it, but something blocks the way |
|---|---|---|
| **Such as** | A fenced field, an island | A crate that does not affect navigation, other creatures standing there |
| **The creature** | Never sets off, and goes for another target or goal | Sets off, pushes for about 5 seconds, then the walk fails as **Stuck** |
| **What waits** | Nothing: it can go there from the re-score after a way opens | The target is tried last for **Failure Memory Seconds** (60 by default); with nothing else left to try, the goal is held back too, for **Discouragement Seconds** (30 by default) |

The rest of this section is about the second.

When Move To Target finds no path to its target, or gets stuck on the way, the creature remembers that target for **Failure Memory Seconds** and tries it last: it goes to the best other one of those kinds it can reach, even a farther one, or takes another way to its goal, whichever of the two costs less. Only with nothing else left does it try the same one again. Among targets that all failed, the highest priority goes first. A walk can also get stuck on other creatures standing in the way; the target then counts as failed too, and is tried last until the time is up, even if the creature gets to it before.

- **The goal is held back only when nothing else is left.** While another target or another way to the goal has not failed, the creature goes for it at once. Once every one it can reach has failed, or it has gone on failing for **Failure Memory Seconds**, the goal is held back like any failed goal (see [Goals that fail](goals.md#how-a-creature-chooses)). Behind another goal's plan it then waits until that plan ends, or for **Discouragement Seconds** (30 by default) if that comes first. A Wander never ends on its own, so behind one it waits the full time.
- **Another kind of food counts as another way.** A creature with one walk for clover and another for grass, whose only clover within reach is blocked, goes to the grass, although the clover way is the cheaper. If it is already on its way back to that clover when grass comes within reach, it turns to the grass.
- **Moving a target does not clear its failure.** After you unblock one and call Update Location, creatures it failed still try it last until their time is up.

A failure with another cause, such as a push during the walk, is not held against the target but against the action (see [When an action fails](actions.md#when-an-action-fails)). The debug view lists the targets a creature remembers under **Failed targets**.

## When a target disappears

A target can go while a creature is on its way to it or using it: another creature ate it, or its level streamed out. What happens depends on which action needs it:

- **The action it is on works on that target**: the creature notices at once.
- **Only a later action of the plan needs it**: if the creature has chosen another target of those kinds and is not yet on its way there, the plan takes that one and goes on, as long as the action that goes there accepts a new one, as Move To Target does. If not, the creature notices before its next action starts or, during a walk, at the next goal re-score (see [When a plan can no longer be done](actions.md#when-a-plan-can-no-longer-be-done)).

Once it notices:

- The plan ends. An action still running is stopped and changes no facts.
- This is not a failure: the goal is not held back, the target is not remembered as failed, and it keeps its **Current Goal Inertia**. But it is scored with the need as it is now: a creature that has eaten part of its fill can turn to drinking instead of the next plant.
- The creature chooses goals and targets again, so it usually sets off for the next best target.

The debug view shows it under **Last stopped plan**.

## Why no target is chosen

The debug view's Targets section shows, for each set, the target chosen or the reason none was:

| Reason | What happened | What to check |
|---|---|---|
| **not looked for** | The creature had no use for one at its last re-score. The line names the best goal that can use it and says why: it is met, for example, or a goal ranked above it had a plan. | Nothing, unless you expected that goal to win: then see the Goals section. With **no goal can use it**, no goal needs what the actions with these kinds do: check their **Effects True** and **Effects False**, and the goals' **Required Facts**. For a walk, check that an action done at the target has exactly the same **Target Kinds**. |
| **NoneOfKind** | No target of these kinds exists. | The target components' **Kind**, and the action's **Target Kinds**: does one match the other, or sit under it? |
| **NoneInRange** | Targets of these kinds exist, but none is closer than the Sense Range. The debug view names the nearest and gives its distance, and how far its actor stands from the stored location if it moved. | **Sense Range**, and whether the target is stored where its actor stands (see [Moving a target](#moving-a-target)). |
| **NoneReachable** | Targets are in range, but the creature can reach none. The debug view names the nearest, the reason its locomotion gave (below) and how many targets were tested. | The NavMesh view (**P**) between the creature and the targets. |
| **NoLocomotion** | The creature has no locomotion component, so it can go to no target. | That its actor has one (see [Making a creature move](movement.md#setting-up-a-creature)). |
| **NoLocation** | The creature has no location. Only one added from C++ without an actor can read this. | The code that adds it (see [Other creatures](../programmer/cpp-actions.md#other-creatures)). |
| **CannotTell** | The locomotion could not test any target now, for the reason shown (below). The creature selects again, at each update until that changes, every set it had looked for. | The reason. |

The reasons a locomotion gives, as the NavMesh locomotion does:

| Reason | With | What it means |
|---|---|---|
| **NoPath** | NoneReachable | No path on the NavMesh connects the creature to the target: an island, a fenced field, or a pivot inside a large solid mesh. |
| **TargetOffNavMesh** | NoneReachable | The target's pivot lies where the NavMesh does not reach: more than about 50 cm beside it or 250 cm above or below it (the NavMesh's Default Query Extent), or on ground the creature's navigation filter forbids. Move the pivot onto walkable ground. If the ground there is walkable, the target's own mesh may have cut a hole in the NavMesh (see [Making an actor a target](#making-an-actor-a-target)). |
| **OffNavMesh** | CannotTell | The creature stands where its NavMesh does not reach, such as in the air after spawning. It clears once the creature lands. |
| **NoController**, **NoMovement**, **NoNavigation**, **NoNavMesh** | CannotTell | The creature's movement setup is incomplete; see [Why a move fails](movement.md#why-a-move-fails). |
| **MissingReason** | NoneReachable or CannotTell | The locomotion gave no reason, which is a bug in it; the output log says so. A CannotTell without a reason is tried again only at the next re-score. |

A reachable target can still end in a failed move: the reach test only checks that the creature and the target are connected, not the path itself (see [Why a move fails](movement.md#why-a-move-fails)).

## Messages in the log

| Message | What it means | What to do |
|---|---|---|
| `EcoSim: the target component on <actor> has no Kind, …` | The actor began play with an empty **Kind**, so it is not a target. | Pick a kind under `Target`. |
