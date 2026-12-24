# The debug view

The **EcoSim** category of Unreal's Gameplay Debugger shows what a creature is thinking right now: its needs, the goals it weighed at its last decision, the plan it is following, the targets it chose and the ones that failed it, its latest move, its last failure, its last lost target and its last change of target, by name.

## Opening it

1. Play in the editor (PIE), or use Simulate.
2. Press the **apostrophe key (')** to open the Gameplay Debugger.
3. Select a creature:
   - **In game**: look at the creature and hold the apostrophe key. The debugger picks the visible creature closest to the centre of the view. It only offers pawns with collision.
   - **In Simulate**: select the creature in the level as usual.
4. Use the number keys shown at the top of the debugger to turn the **EcoSim** category on if it is off.

## What it shows

```
Creature: BP_Rabbit_2
Needs  (value, urgency)
  Need.Thirst  0.62, 0.62
  Need.Hunger  0.54, 0.54
Goals  (urgency x weight x inertia x discouragement = score; next re-score in 0.31 s)
> Goal.Drink  [Need.Thirst]  0.62 x 10.00 x 1.25 x 1.00 = 7.75  (following its plan)
  Goal.Eat  [Need.Hunger]  0.54 x 10.00 x 1.00 x 0.47 = 2.55
  Goal.Explore  [(fallback)]  1.00 x 0.20 x 1.00 x 1.00 = 0.20
Plan for Goal.Drink  (cost 2.63 when made)
  GoToWater  1.63 (1.00 + 0.63)
> Drink  1.00
Targets  (sense range 20.0 m; chosen at the last re-score)
  Target.Water  BP_Pond_2, 0.9 m, priority 1, at it  (plan)
    Fact.Location.Water true
  Target.Plant.Clover, Target.Plant.Grass  NoneReachable, nearest BP_Clover_4: NoPath, 2 tested
    Last switch  BP_Clover_6 (priority 0.21) to BP_Clover_4 (priority 0.48), more than 1.5 times as good, 15.2 s ago
  Target.Burrow  NoneOfKind
Failed targets  (each tried last for 60 s)
  BP_Clover_4, GoToFood, Stuck, 12.4 s ago
Move 12  Arrived
Last failure  Goal.Eat, GoToFood, Stuck, 12.4 s ago
Last lost target  Goal.Eat, GoToFood, 3.1 s ago
Other actions  (cost when the plan was made)
  GoToFood  1.42 (1.00 + 0.42)  Eat  1.00  GoHome  no target  Wander  1.00
```

- **Needs**: each need's value now, from 0 (satisfied) to 1 (desperate), and the urgency its curve gives that value. See [Needs](../designer/needs.md).
- **Goals**: every goal from the creature's last decision, best first, with the need that drives it in brackets (or **(fallback)** for a goal with no need) and each factor behind its score. A goal whose Required Facts are all true shows **met: every required fact holds = 0.00** instead of the factors. **(held)** after the urgency means the need itself is less urgent now, but the running plan keeps the highest urgency its goal has had since the plan was made, so the creature finishes what it started. The goal the creature is pursuing is marked with **>**. Goal names are coloured: green for the goal being pursued, orange for goals that scored but were not chosen, red for goals that scored 0. See [Goals](../designer/goals.md).
- **Planning**, in brackets after a goal's score: how planning went for that goal at the last decision.
  - **plan found**: the creature now follows a plan for it.
  - **following its plan**: it kept the plan it already had, without searching again.
  - **no plan**: no chain of the creature's actions reaches the goal from what it believes now; an action that needs a target is left out while none of its kind is chosen. **no plan short enough** means no chain of 8 actions, the longest plan allowed, or fewer reaches it; a longer one might, so give the creature a shorter way. **search hit its node limit** means the search stopped after 256 steps, before trying every chain; fewer actions, or fewer that change the same facts, make it shorter.
  - **nothing changed, not searched again**: its last search found no plan, and since then nothing the creature believes has changed and no action has gained or lost its target, so a new search would end the same way. After **search hit its node limit**, no action's cost has changed either.
  - **failed; waits one re-score before retrying**: an action of its plan just failed.
  - **failed recently; may not interrupt the running plan**: it failed a short while ago, so it can take over a creature with nothing to do, but not interrupt what it is doing.
  - Nothing in brackets: a better goal already had a plan, or this one scored 0, so it was not tried.
- **Next re-score**: how long until the creature weighs its goals again.
- **Plan**: the goal the plan serves and its actions in order. The running action is marked with **>** in green, finished ones are grey. The heading gives what the whole plan cost when it was made, and each action its own part. That total was then the lowest among the plans that reach the goal within the longest plan allowed; the plan is not compared again while it runs, and its costs do not change. An action that added to its **Cost** when the plan was made shows both parts in brackets, its Cost and then what it added. With no plan, the line says why: no goal scores above 0, no goal above 0 has a plan, the goals are not scored yet (a creature weighs its goals for the first time up to one Evaluation Seconds after it begins play, so creatures added together don't all decide in the same frame), or the creature has no goals.
- **Targets**: one line per set of target kinds the creature's actions name (no section if they name none), with the creature's Sense Range in the heading, and when the targets were chosen: at the last re-score, or at each update while the creature's locomotion cannot tell (see **CannotTell** below). A line shows, in green, the target the creature chose for that set: its actor's name, how far it was then and its **priority**, **(no actor)** for a target without one, or **(removed)** for one that no longer exists. The priority is how good the target is for the creature's actions: the creature chooses the highest it can reach, and Move To Target sets it from the distance (**Priority By Distance**). **failed recently** means the target is under **Failed targets** below, and was chosen because the creature could reach no other. **out of reach** names the nearest target the creature ranked higher and could not reach, with the reason its locomotion gave. When a target the line names has an actor standing 1 cm or more from where the target is stored, the line says how far: creatures go to the stored location, so a target component whose actor moves must call Update Location. **at it** means the creature stood at that target when it was chosen. Below the line come the facts that say so to the planner, if any action names one as its **Arrival Fact**, each with its value now. A fact changes as soon as an action that changes it succeeds, and **at it** only when targets are chosen, so until the next choice the two can differ. Both are about the target the line shows first, the one chosen, so they can be false while the creature uses another one its plan holds. **(plan)** marks the target the running plan holds. The plan can hold another one, as a creature on its way changes only to a clearly better target; the line then names it after **plan holds**: that is the one its actions use. **plan holds (removed)** is normal while only a later action of the plan needs that target: the creature finishes its current action first. When no target was chosen, the line says why, in red:
  - **NoLocomotion**: the creature has no locomotion component, so it can go to no target.
  - **NoLocation**: the creature has no location, which only one added from C++ without an actor can read.
  - **NoneOfKind**: no target of these kinds exists.
  - **NoneInRange**: targets of these kinds exist, but none is closer than the Sense Range; the nearest follows, with its distance.
  - **NoneReachable**: targets are in range, but the creature can reach none; the nearest follows, with the reason its locomotion gave and how many targets it tested.
  - **CannotTell**: the locomotion could not test any target, for the reason shown. While any set reads CannotTell, the creature selects every set again at each update until that changes, and the heading says so. A locomotion that gave no reason (**MissingReason**) is not retried: its sets are selected again at the next re-score.
  - **not selected yet**: the creature has not weighed its goals yet.

  While no target is chosen for a set, the actions naming it are left out of planning, so their goals may read **no plan**.
- **Last switch**, under a set's line in Targets: the last time a running plan changed its target for that set: both targets with their priorities at that moment, why, and how long ago. Each set keeps its own, also after the plan ends; a set whose target never changed shows none. The reasons:
  - **more than 1.5 times as good**: the new one's priority was more than that many times the old one's. The number is the goal's **Target Inertia**, twice that for the second change during one walk, three times for the third.
  - **the old one failed recently**: the new one had not.
  - **the old one is out of reach**: the creature could no longer get to it.
  - **not on its way yet**: the action that goes to the target had not started, so the plan takes whichever target the creature chooses at each re-score. That can be a worse one, when the old one is no longer within its Sense Range.
- **Failed targets**: the targets an action failed on for a cause that lies with the target, each with that action, its reason and how long ago. The creature tries them last for its **Failed Target Seconds** (see [Targets](../designer/targets.md)), given in the heading. One past its time stays in the list until the next re-score. With none, the section is not there.
- **Move**: the latest move order the creature's locomotion took and how it stands: **Moving**, **Waiting** with what it waits for (see [When a move waits](../designer/movement.md#when-a-move-waits)), **Arrived**, or **Failed** with its reason (see [Movement](../designer/movement.md)). The number counts every order the creature has been given. With no move yet the line says **none yet**, and for a creature without a locomotion component, **no locomotion**.
- **Last failure**: the last plan that failed: its goal, the action that failed, the reason the action gave (see [Actions](../designer/actions.md)) and how long ago.
- **Last lost target**: the last plan that ended because the target its action was working on no longer existed: its goal, the action, and how long ago. This is not a failure: the goal is not held back, and the creature weighs its goals and chooses its targets again at once. An action that uses its target up before it is done, such as eating a plant too small to fill the creature, ends its plan this way too.
- **Other actions**: the creature's actions the running plan does not use, with what each cost when the plan was made, shown as the plan's own actions are. **no target** means none was chosen for the action's **Target Kinds** then, so no plan could use it. Empty entries of the Actions list are not shown, and with no plan running the section is not there.

The effects and tags of a creature's Ability System Component are not here: turn on the engine's own **Abilities** category.

If the selected actor is not a creature, or is not playing yet, the view says so.

## Reading it

- **A creature ignores a need you expect it to deal with**: compare the urgency with the need's value. If the value is high but the urgency is low, the need's urgency curve is holding it back.
- **A creature keeps switching goals**: two goals with close scores. The current goal's inertia (the third factor) should keep it; raise Current Goal Inertia if it does not.
- **A goal is stuck at 0**: if it reads **met**, its Required Facts are all true; for a need's goal, the need has not reached its **Satisfied Threshold** since it was last satisfied (see [Coming back to a need](../designer/needs.md#coming-back-to-a-need)). Otherwise its urgency is 0 (its curve gives 0 at this value, or the creature does not have that need), its weight is 0, or its discouragement is 0 because an action of its plan just failed.
- **The best goal is not the one pursued**: read its brackets. **no plan** means its Required Facts can't be reached with the creature's actions from what it believes; check that some action makes each required fact true, and that those actions' preconditions can be met.
- **A creature reaches its goal in a way you did not expect**: compare the plan's cost with the sum of the other way's costs, under **Other actions** and in the plan itself when both ways share an action. If one of them says **no target**, that way was not possible. Costs choose between plans for one goal, never between goals.
- **The creature stands idle**: the Plan line says why. With **no goal scores above 0**, give the creature a fallback goal. With **goals not scored yet**, wait for the next re-score, shown on the line above.
- **A goal keeps failing**: the Last failure line names the action and its reason.
- **A creature turns away from something it was heading for**: if the Last lost target line has just changed, the target no longer exists. During a walk, something else removed it, such as another creature that used it up; during an action like eating, the creature may have used it up itself.
- **A creature twitches or never gets anywhere**: watch the Move number. A new order replaces the running one, so a number that climbs every moment means an action is giving orders over and over, and the creature restarts its move each time.
- **A creature stands still during a plan that should move it**: the Move line says whether a move is under way, what it waits for, and why the last one failed. **Waiting, MovementLocked** that never ends means an animation locked its movement and nothing unlocked it.
- **A creature ignores food or water you can see**: read its Targets line. **NoneInRange** means it is not closer than the Sense Range; if the line gives its actor's distance from the stored location, the actor moved without Update Location. **NoneReachable** means the creature cannot reach it: the NavMesh does not connect them (**NoPath**), or the target's pivot lies off the NavMesh (**TargetOffNavMesh**). **NoneOfKind** means no target component names a kind the action asks for.
- **A creature passes a target near it for one farther away**: if the near one is under **Failed targets**, an action failed on it a moment ago, for the reason shown. If its Targets line gives it as **out of reach**, the creature cannot get to it, for the reason shown. If it is of a kind that only another action names, the creature's plan uses the other kinds: compare what each way costs, under **Other actions**. If none of these, an action may rank the far one higher, or the near one may not be better by enough to leave a walk already under way: the table under [Changing target on the way](../designer/targets.md#changing-target-on-the-way) says how near it must be with the default settings.
- **Failed targets keeps growing with the same action and reason**: the targets may be fine and the action not. Check what the reason means for that action before moving the targets.
- **A creature changes direction during a walk**: the Last switch line says why. If it turns too easily, raise the goal's **Target Inertia**.
- **A creature heads for a spot where nothing is**: if its Targets line says the target's actor stands away from its stored location, the actor moved without its target component calling Update Location.
- **The creature did something a moment ago and you missed why**: this view only shows the present, plus the last failure, the last lost target and the last switch. A history view comes later.
