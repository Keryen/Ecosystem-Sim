# The debug view

The **EcoSim** category of Unreal's Gameplay Debugger shows what a creature is thinking right now: its needs, the goals it weighed at its last decision, the plan it is following, the targets it chose, the targets and actions that failed a short while ago, its latest move, its last failure, the last plan that could no longer be done and its last changes of target and of plan, by name.

## Opening it

1. Play in the editor (PIE), or use Simulate.
2. Open the Gameplay Debugger:
   - **In game**: press the **apostrophe key (')**.
   - **In Simulate**: the key does nothing. In the viewport's **Show** menu, under **Developer**, turn on **AI Debug**.
3. Select a creature:
   - **In game**: look at the creature and hold the apostrophe key. The debugger picks the visible creature closest to the centre of the view. It only offers pawns with collision.
   - **In Simulate**: select the creature in the level as usual.
4. Use the number shown beside **EcoSim** at the top of the debugger to turn the category on if it is off. The keys are those of the numeric keypad; without one, choose others in **Project Settings > Gameplay Debugger**, under Input. The apostrophe can be changed there too.

## What it shows

```
Creature: BP_Rabbit_2
Needs  (value, urgency)
  Need.Thirst  0.62, 0.62
  Need.Hunger  0.54, 0.54
  Need.Fatigue  0.10, 0.10
Goals  (urgency x weight x inertia x discouragement = score; next re-score in 0.31 s)
> Goal.Drink  [Need.Thirst]  0.62 x 10.00 x 1.25 x 1.00 = 7.75  (following its plan)
  Goal.Eat  [Need.Hunger]  0.54 x 10.00 x 1.00 x 0.47 = 2.55
  Goal.Explore  [(fallback)]  1.00 x 0.20 x 1.00 x 1.00 = 0.20
  Goal.Rest  [Need.Fatigue]  met: every required fact holds = 0.00
Plan for Goal.Drink  (cost 2.63 when made)
  GoToWater  1.63 (1.00 + 0.63)
> Drink  1.00
  At the last re-score: other ways not compared: the running action must finish first
Targets  (sense range 20.0 m; chosen at the last re-score)
  Target.Water (at its target)  BP_Pond_2, 0.9 m, priority 1  (plan)
  Target.Plant.Clover, Target.Plant.Grass  not looked for: a goal ranked above Goal.Eat had a plan
    Last switch  (removed) (priority 0.21) to BP_Clover_4 (priority 0.48), more than 1.5 times as good, 20.6 s ago
  Target.Burrow  not looked for: Goal.Rest is met
Failed targets  (each tried last for 60 s)
  BP_Clover_4, GoToFood, Stuck, 12.4 s ago
Failed actions  (each tried last for 60 s or until it succeeds)
  Wander, NoReachablePoint, 38.2 s ago
Move 12  Arrived
Last failure  Goal.Eat, GoToFood, Stuck, 12.4 s ago
Last stopped plan  Goal.Drink at GoToWater, the target of GoToWater no longer exists, 3.1 s ago
```

Another creature, on its way to clover, with a walk of its own for each kind of food (part of the view):

```
Plan for Goal.Eat  (cost 3.50 when made)
> GoToClover  2.50 (1.00 + 1.50)
  EatClover  1.00
  At the last re-score: cost left 3.40; another way costs 3.20, not cheaper by more than 1
    other way: GoToGrass, EatGrass
Last change of plan  Goal.Eat, cheaper by more than 0.5, 1.2 s ago
  from GoToGrass, EatGrass (cost left 4.10)
  to GoToClover, EatClover (cost 3.50)
Other actions  (for the plan's goal; cost when the plan was made)
  GoToGrass  2.10 (1.00 + 1.10)  EatGrass  2.00
```

It has just left grass 11 m away for clover 15 m away, which is cheaper to eat. Now other grass has grown 2 m from it. That way costs 0.2 less, but after one change it must cost over 1 less, so the creature walks on.

A third one, about as hungry as it is thirsty, just after it chose (part of the view):

```
Goals  (urgency x weight x inertia x discouragement = score; next re-score in 0.45 s)
  Goal.Drink  [Need.Thirst]  0.60 x 10.00 x 1.00 x 1.00 = 6.00  (tied; its plan costs 3.20, which is more)
> Goal.Eat  [Need.Hunger]  0.55 x 10.00 x 1.00 x 1.00 = 5.50  (tied; its plan costs 2.40, none costs less)
  Goal.Explore  [(fallback)]  1.00 x 0.20 x 1.00 x 1.00 = 0.20
Plan for Goal.Eat  (cost 2.40 when made)
  Won a near tie with: Goal.Drink, cost 3.20, which is more
> GoToFood  1.40 (1.00 + 0.40)
  Eat  1.00
```

Drink scores a little more, but the two are close enough to count as tied, and the plant is nearer than the pond (see [Near ties](../designer/goals.md#near-ties)).

- **Needs**: each need's value now, from 0 (satisfied) to 1 (desperate), and the urgency its curve gives that value. See [Needs](../designer/needs.md).
- **Goals**: every goal from the creature's last decision, best first, with the need that drives it in brackets (or **(fallback)** for a goal with no need) and each factor behind its score. The last factor, discouragement, starts at **Failure Discouragement** when a failure holds the goal back and rises to 1; it stays 1 while the creature has something else to try. A goal whose Required Facts are all true shows **met: every required fact holds = 0.00** instead of the factors. **(held)** after the urgency means the need itself is less urgent now, but the running plan keeps the highest urgency its goal has had since the plan was made, so the creature finishes what it started. The goal the creature is pursuing is marked with **>**; it is not always the first, as a goal above it can have no plan, lose a near tie or be waiting after a failure. The inertia is that of the moment the creature chose: a goal it has just turned to shows 1.00 until the next re-score, and the one it left still shows its bonus. A goal with no **Tag** shows its place in the list instead, counted from 0. Goal names are coloured: green for the goal being pursued, orange for goals that scored but were not chosen, red for goals that scored 0. See [Goals](../designer/goals.md).
- **Planning**, in brackets after a goal's score: how planning went for that goal at the last decision.
  - **plan found**: the creature now follows a plan for it, and no other goal with a plan tied with it.
  - **tied; its plan costs …, none costs less**: it won a near tie, and the creature now follows its plan. With **another lost for something that failed recently** instead, a tied goal lost for what its plan uses, and may have cost less.
  - **tied; its plan costs …**, followed by a reason: it lost a near tie to the goal marked with **>**. The reason is **which is more**, **the same, and it ranks lower** (its score is lower, or equal and later in the list), or **but it uses an action** (or **a target**) **that failed recently**, which counts before cost. The lines about a tie last until the next re-score.
  - **following its plan**: it kept the plan it already had.
  - **changed to a cheaper plan**, **changed to a plan without the failed action** or **changed to a plan without the failed target**: it kept the goal and changed the plan, for the reason under **Last change of plan**.
  - **no plan**: no chain of the creature's actions reaches the goal from what it believes now; an action that needs a target is left out while none of its kind is chosen. **no plan short enough** means no chain of 8 actions, the longest plan allowed, or fewer reaches it; a longer one might, so give the creature a shorter way. **search hit its node limit** means the search stopped after 256 steps, before trying every chain; fewer actions, or fewer that change the same facts, make it shorter.
  - **nothing changed, not searched again**: its last search found no plan, and since then nothing the goal can use has changed: no fact that it or the actions that can help with it need, nor whether one of those actions has a target. A new search would find none either. After **search hit its node limit**, the costs of those actions have not changed either, so a new search would most likely hit the limit again.
  - **failed; waits one re-score before retrying**: an action of its plan just failed, and the creature had nothing else to try, had been failing for its Failure Memory Seconds, or could not tell what is within reach.
  - **failed recently; may not take over from a plan that runs or just failed**: it is still held back after a failure, for its **Discouragement Seconds**. It can take over a creature with nothing to do, but not interrupt what it is doing, nor be the next goal tried when another one fails.
  - Nothing in brackets: it was not tried, because it scored 0, or because a better goal already had a plan and this one did not compete with it (see [Near ties](../designer/goals.md#near-ties)).
- **Next re-score**: how long until the creature weighs its goals again.
- **Plan**: the goal the plan serves and its actions in order. The running action is marked with **>** in green, finished ones are grey. The heading gives what the whole plan cost when it was made, and each action its own part. That total was then the lowest among the plans that reach the goal within the longest plan allowed (without what failed recently, if there was a way without it), and the costs shown do not change while the plan runs. An action that added to its **Cost** when the plan was made shows both parts in brackets, its Cost and then what it added. With no plan, the line says why: no goal scores above 0, no goal above 0 has a plan, the goals are not scored yet (a creature weighs its goals for the first time up to one Evaluation Seconds after it begins play, so creatures added together don't all decide in the same frame), the creature has no goals, its goal **needs no action** because it has no Required Facts, so the creature idles until the next re-score, or its plan was stopped because it could no longer be done, and it chooses again at the next update (this rarely shows for longer than a frame).
- **Won a near tie with**, under the plan's heading: the goals that tied with this one when the plan was made, with what their own plans cost then and why each lost, in the words used under **Planning**. It stays until the plan ends or changes for another way to the same goal. With no tie, the line is not there.
- **At the last re-score**, under the plan: how the rest of the plan compared with other ways to the same goal. The creature compares them at each re-score while it is on its way, and changes to one that is clearly cheaper.
  - **cost left**: what the actions not finished yet cost at that moment. It falls as the creature gets nearer.
  - **still the cheapest way**: no other way costs less. Ways that use something that failed recently count only if the plan itself uses something as bad (see [When an action fails](../designer/actions.md#when-an-action-fails)), so one of them can be cheaper. The view does not name the second cheapest, because the search only looks for the cheapest.
  - **another way costs …, not cheaper by more than …**: the cheapest other way, with its actions on the line below, after **other way**. The last number is the goal's **Cheaper Plan Margin**, twice that after one change of target or of plan, three times after two (see [Changing to a cheaper way](../designer/actions.md#changing-to-a-cheaper-way)).
  - **no other way**: the search found no plan. **no other way short enough** and **the search for another way hit its node limit** are the limits explained under **Planning**.
  - **no other way**, or another way that costs *more* than what is left, means that the rest of the plan alone no longer reaches the goal. It happens with a goal that requires several facts, when one that was already true turns false again. The creature finishes its plan, then plans for the goal again. The same line, harmless, shows when the walk under way has a precondition that turned false after it started.
  - **not compared: the running action must finish first**: only an action that accepts a new target, such as Move To Target, can be left for another way.
  - **not compared yet**: the plan is new. The next re-score compares it.
- **Targets**: one line per set of target kinds the creature's actions name (no section if they name none), with the creature's Sense Range in the heading, and when the targets were chosen: at the last re-score, or, for the sets it had looked for, at each update while the creature's locomotion cannot tell (see **CannotTell** below). A line shows, in green, the target the creature chose for that set: its actor's name, how far it was then and its **priority**, **(no actor)** for a target without one, or **(removed)** for one that no longer exists. The priority is how good the target is for the creature's actions: the creature chooses the highest it can reach, and Move To Target sets it from the distance (**Priority By Distance**). **failed recently** means the target is under **Failed targets** below, for its Failure Memory Seconds, and was chosen because the creature could reach no other. **out of reach** names the nearest target the creature ranked higher and could not reach, with the reason its locomotion gave. When a target the line names has an actor standing 1 cm or more from where the target is stored, the line says how far: creatures go to the stored location, so a target component whose actor moves must call Update Location. **(at its target)**, in light blue beside the kinds, means that the planner counts the creature as being at its target, so an action done there needs no walk. It is about the target the line shows first, the one chosen; only from the end of a walk until targets are chosen again is it about the one the plan holds. So a creature that passes one plant on its way to another can show it while Move still says **Moving**. It is worked out when targets are chosen and when a walk ends, so a creature that has just left can keep it until the next re-score. It shows only for kinds the creature looked for at its last re-score, or has walked to since: a creature that has just drunk still stands at the water, but its **not looked for** line does not say so. It never shows for kinds that no action is done at. **(plan)** marks the target the running plan holds. The plan can hold another one, as a creature on its way changes only to a clearly better target; the line then names it after **plan holds**: that is the one its actions use. **plan holds (removed)** is normal while only a later action of the plan needs that target: the plan ends before its next action starts or, during a walk, at the next re-score. When no target was chosen, the line says why, in red:
  - **NoLocomotion**: the creature has no locomotion component, so it can go to no target.
  - **NoLocation**: the creature has no location, which only one added from C++ without an actor can read.
  - **NoneOfKind**: no target of these kinds exists.
  - **NoneInRange**: targets of these kinds exist, but none is closer than the Sense Range; the nearest follows, with its distance.
  - **NoneReachable**: targets are in range, but the creature can reach none; the nearest follows, with the reason its locomotion gave and how many targets it tested.
  - **CannotTell**: the locomotion could not test any target, for the reason shown. While any set reads CannotTell, the creature selects again, at each update until that changes, every set it had looked for, and the heading says so. A locomotion that gave no reason (**MissingReason**) is not retried: its sets are selected again at the next re-score.

  A line in grey means the creature did not look for a target, which is normal: it looks only for the goal it is about to plan (see [How a creature chooses](../designer/targets.md#how-a-creature-chooses)).
  - **not looked for**: no goal the creature got to at the last re-score could use one. The line names the best goal that can use it, with the reason: the goal **is met**, **scores 0**, **failed and waits to retry**, or **failed recently and may not take over from a plan that runs or just failed**, or **a goal ranked above** it **had a plan**. **no goal can use it** points to a mistake: no goal needs what the actions with these kinds do (what to check is under [Why no target is chosen](../designer/targets.md#why-no-target-is-chosen)).
  - **not selected yet**: the creature has not weighed its goals yet.

  While no target is chosen for a set, the actions naming it are left out of planning, so their goals may read **no plan**.
- **Last switch**, under a set's line in Targets: the last time a running plan changed its target for that set: both targets with their priorities at that moment, why, and how long ago. Each set keeps its own, also after the plan ends; a set whose target never changed shows none. The reasons:
  - **more than 1.5 times as good**: the new one's priority was more than that many times the old one's. The number is the goal's **Target Inertia**, twice that for the second change, three times for the third; changes of plan count too.
  - **the old one failed recently**: the new one had not.
  - **the old one is out of reach**: the creature could no longer get to it. Neither this reason nor the one below raises the number above.
  - **not on its way yet**: the action that goes to the target had not started, so the plan takes whichever target the creature chooses at each re-score. That can be a worse one, when the old one is no longer within its Sense Range or no longer exists.
- **Failed targets**: the targets an action failed on for a cause that lies with the target, each with that action, its reason and how long ago. The creature tries them last for its **Failure Memory Seconds** (see [Targets that failed](../designer/targets.md#targets-that-failed)), given in the heading. One past its time stays in the list until the next re-score, and one that no longer exists reads **(removed)**. With none, the section is not there.
- **Failed actions**: the actions that failed for any other cause, each with its reason and how long ago. The creature tries them last, for every goal, for the same time or until they succeed (see [When an action fails](../designer/actions.md#when-an-action-fails)). As above, one past its time stays until the next re-score, and with none the section is not there. A creature on its way does not turn back to an action that had failed when its plan was made, even once the action has left this list; a target that has left its own can draw it back.
- **Move**: the latest move order the creature's locomotion took and how it stands: **Moving** (also while a movement lock pauses it), **Arrived**, or **Failed** with its reason (see [Movement](../designer/movement.md)). The number counts every order the creature has been given. With no move yet the line says **none yet**, and for a creature without a locomotion component, **no locomotion**.
- **Last failure**: the last plan that failed: its goal, the action that failed, the reason the action gave (see [Actions](../designer/actions.md)) and how long ago.
- **Last stopped plan**: the last plan that ended because one of its actions could no longer be done (see [When a plan can no longer be done](../designer/actions.md#when-a-plan-can-no-longer-be-done)): its goal, the action the plan was on after **at**, why, and how long ago. When a plan ends between two actions, **at** gives the one about to start, which never did. The action in the reason can be a later one. This is not a failure: the goal is not held back. A plan left for a better goal, or because its goal was met, is not recorded here: see which goal has **>** in the Goals list, and whether the old one reads **met**. The reasons:
  - **the target of … no longer exists**: something removed the target of the action named. An action that uses its target up before it is done, such as eating a plant too small to fill the creature, ends its plan this way too.
  - **… needs … to be true** (or **false**): a precondition of the action named does not hold, and no action before it in the plan would have made it hold. You will normally see only **true**: the one fact that changes on its own, a need's **Satisfied Fact**, turns false.
- **Last change of plan**: the last time the creature left its plan for another way to the same goal, on its way: the goal, why, how long ago, the actions it had left with their cost then, and the new plan with its own. The reasons are **cheaper by more than** the margin, as grown by the changes before it, and **the old one used an action that failed recently** or **the old one used a target that failed recently**, where costs did not decide. This is not a failure: the goal is not held back.
- **Other actions**: the other actions that can help with the plan's goal, those that make true a fact the goal requires, or that make a fact true or false as another of them needs it, with what each cost when the plan was made, shown as the plan's own actions are. Actions that only help with other goals are not listed. **no target** means none was chosen for the action's **Target Kinds** then, so no plan could use it. **target failed recently** means there was one, but it had failed a short while before, and the creature found a plan without it. **failed recently** means the same of the action itself, which was under **Failed actions** then or, after a change of plan on the way, when the creature set off; one that also had no target, or one that had failed, shows that instead. As the costs, this is from when the plan was made: what failed may have left **Failed targets** or **Failed actions** since. With no plan running, or no other action, the section is not there.

The effects and tags of a creature's Ability System Component are not here: turn on the engine's own **Abilities** category.

If the selected actor is not a creature, or is not playing yet, the view says so.

## Reading it

- **A creature ignores a need you expect it to deal with**: compare the urgency with the need's value. If the value is high but the urgency is low, the need's urgency curve is holding it back.
- **A creature keeps switching goals**: two goals with close scores. The current goal's inertia (the third factor) should keep it; raise Current Goal Inertia if it does not. If it leaves a goal soon after that goal won a near tie, lower **Near Tie Margin**. The output log reports only a margin so wide that the goal can be lost at the very next re-score (see [Near ties](../designer/goals.md#near-ties)).
- **A goal is stuck at 0**: if it reads **met**, its Required Facts are all true; for a need's goal, the need has not reached its **Satisfied Threshold** since it was last satisfied (see [Coming back to a need](../designer/needs.md#coming-back-to-a-need)). If it reads **met** with the need above that threshold, the need's **Satisfied Fact** is empty, or is not the fact the goal requires. Otherwise its urgency is 0 (its curve gives 0 at this value, or the creature does not have that need), its weight is 0, or its discouragement is 0 because an action of its plan just failed.
- **The best goal is not the one pursued**: read its brackets. **tied** means that the goal pursued scored almost as much and its plan was better, for the reason given. **failed recently** or **failed; waits one re-score** means that it is held back after a failure, whose cause is under **Last failure** if no other plan has failed since. **no plan** means its Required Facts can't be reached with the creature's actions from what it believes. Look first at the **Targets** lines of the kinds it uses: one in red means that no target was chosen, and why. If they are fine, check that some action makes each required fact true, that those actions' preconditions can be met, and that each action done at a target has a Move To Target with exactly the same **Target Kinds**.
- **A creature reaches its goal in a way you did not expect**: compare the plan's cost with the sum of the other way's costs, under **Other actions** and in the plan itself when both ways share an action. If one of them says **no target**, that way was not possible. **target failed recently** or **failed recently** also ruled its way out. If every action of the other way shows a cost and the sum is lower, one of them could not be done: check that each fact in its **Preconditions True** and **Preconditions False** holds, or that another action brings it about. If an action is not listed, nothing it changes leads to the goal: check its **Effects True** and **Effects False** or, for a walk, that its **Target Kinds** are exactly those of the action done there. Costs choose between plans for one goal; they choose between goals only in a near tie.
- **The creature stands idle**: the Plan line says why. With **no goal scores above 0**, give the creature a fallback goal. With **no goal above 0 has a plan**, read the brackets after each goal: **no plan** means a target or a fact is missing, and **failed; waits one re-score before retrying** that an action just failed, for the reason under Last failure. With **goals not scored yet**, wait for the next re-score, shown on the line above. With **needs no action**, the goal named has no **Required Facts**: if the creature should move instead, give the goal one that a [Wander](../designer/actions.md#wander) lists in its Effects True.
- **A goal keeps failing**: the Last failure line names the action and its reason. For a walk or a Wander, look the reason up in [Why a move fails](../designer/movement.md#why-a-move-fails); for **NeedMissing** and **NeedNotRelieved**, see [Relieve Need](../designer/actions.md#relieve-need). A programmer's action can have reasons of its own.
- **An action never seems to work, but its goal is met**: the creature takes another way each time the action fails. Look for it under **Failed actions**, with the reason, or as **failed recently** under **Other actions**.
- **A creature turns away from something it was heading for**: if the Last stopped plan line has just changed, it says why: a target that no longer exists, or a fact an action needs. During a walk, something else removed the target, such as another creature that used it up; during an action like eating, the creature may have used it up itself. A fact changed because a need grew past its **Satisfied Threshold**; if that keeps happening to the same goal, see [When a plan can no longer be done](../designer/actions.md#when-a-plan-can-no-longer-be-done). If that line has not changed, look at Last failure, Last switch and Last change of plan. If none of them has, a goal with a higher score took over: it has **>** in the Goals list.
- **A creature twitches or never gets anywhere**: watch the Move number. A new order replaces the running one, so a number that climbs every moment means an action is giving orders over and over, and the creature restarts its move each time.
- **A creature stands still while it wanders**: with Wander running and the last move **Arrived** or **Failed**, it is resting, between **Min Pause** and **Max Pause** seconds, before it tries the next point.
- **A creature stands still during a plan that should move it**: the Move line says whether a move is under way, and why the last one failed. If it says **Moving**, either something the NavMesh does not show is in its way, and the walk fails as **Stuck** after about 5 seconds, or something has locked its movement (see **MovementLocked** under [Why a move fails](../designer/movement.md#why-a-move-fails)).
- **A creature stands still with a Relieve Need running**: it is drinking, eating or resting. The action plays no animation (see [Relieve Need](../designer/actions.md#relieve-need)).
- **A creature drinks or eats away from the target**: the action has no **Target Kinds**, so it is done anywhere and the plan has no walk. If it has them, the creature or the target was moved after the walk, or a thin wall stands between them (see [Arriving at a target](../designer/movement.md#arriving-at-a-target)).
- **A creature ignores food or water you can see**: read its Targets line. **not looked for** means it had no use for it at the last re-score, and says which goal would use it and why that goal did not look. **NoneInRange** means it is not closer than the Sense Range; if the line gives its actor's distance from the stored location, the actor moved without Update Location. **NoneReachable** means the creature cannot reach it: the NavMesh does not connect them (**NoPath**), or the target's pivot lies off the NavMesh (**TargetOffNavMesh**). **NoneOfKind** means no target component names a kind the action asks for.
- **A creature passes a target near it for one farther away**: if the near one is under **Failed targets**, an action failed on it within its Failure Memory Seconds, for the reason shown. If its Targets line gives it as **out of reach**, the creature cannot get to it, for the reason shown. If it serves another goal, that is normal: a creature on its way does not turn to something nearer for another goal, unless that goal comes to score higher than its own, inertia included (see [Near ties](../designer/goals.md#near-ties)). If it passed the near one by from the start, look for **Won a near tie with** under the plan: without that line, the two goals were not tied when it chose, even if their scores are close now, as the needs and the inertia have changed them since. If it is of a kind that only another action for the same goal names, the creature's plan uses the other kinds: compare what each way costs, under **Other actions**. If none of these, an action may rank the far one higher, or the near one may not be better by enough to leave a walk already under way: the table under [Changing target on the way](../designer/targets.md#changing-target-on-the-way) says how near it must be with the default settings. The view gives the near one's priority but not that of the target the plan holds. You can work out how far the creature still has to go: with one walk left, it is the **cost left** minus the Cost of each action left, divided by the walk's **Cost Per Distance**, in centimetres. If the view never names the near one, the creature may not know of it there: its actor moved without Update Location, or its Eco Target has no **Kind** or another one.
- **Failed targets keeps growing with the same action and reason**: the targets may be fine and the action not. Check what the reason means for that action before moving the targets.
- **A creature changes direction during a walk**: the Last switch line says why if it changed its target, and the Last change of plan line if it changed its plan. If it turns too easily, raise the goal's **Target Inertia** for the first and its **Cheaper Plan Margin** for the second.
- **A creature does not take a cheaper way you can see**: read the line under the plan. It gives both costs and how much cheaper the other way must be.
- **A creature heads for a spot where nothing is**: if its Targets line says the target's actor stands away from its stored location, the actor moved without its target component calling Update Location.
- **The creature did something a moment ago and you missed why**: this view only shows the present, plus what failed recently, the last failure, the last stopped plan, the last switch and the last change of plan. A history view comes later.
