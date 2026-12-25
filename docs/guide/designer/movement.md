# Making a creature move

Actions that go somewhere (wandering, walking to water, fleeing) move the creature by giving its **locomotion** a move order: a point on the ground or an actor to follow, and how close counts as arrived. For ground creatures the locomotion is the **Eco Nav Mesh Locomotion** component, which walks the creature along the level's NavMesh.

## Setting up a creature

1. **A pawn with a movement component.** Base the creature's Blueprint on **Character**, which comes with **Character Movement**. Any pawn works if it has a movement component its AI controller can drive (Character Movement, or the navigation component of the Mover plugin).
2. **An AI controller.** In the pawn's details, set **Auto Possess AI** to **Placed in World or Spawned**, so creatures placed in the level and creatures spawned during play both get one. Leave **AI Controller Class** at AIController unless you have your own; a programmer's own controller must pass moves on unchanged (see [Writing a locomotion](../programmer/cpp-actions.md#writing-a-locomotion)).
3. **The locomotion.** Add the **Eco Nav Mesh Locomotion** component (under EcoSim in the Add Component list), next to the **Eco Agent** component. The agent finds it when the creature begins play.
4. **Speed.** Set it on the movement component (**Max Walk Speed** on Character Movement). The locomotion never changes it.
5. **Size.** With **Use Agent Radius** on (the default), arrival is measured from the edge of the creature's capsule, not its centre, so set the capsule's **Radius** to the creature's body. How far paths keep from walls is not set by the creature: it is the NavMesh's agent radius, in **Project Settings > Navigation System > Supported Agents**, shared by every creature on that NavMesh.
6. **The level.** Place a **Nav Mesh Bounds Volume** over the ground creatures walk on, and keep **Enable Navigation System** on in the World Settings. Press **P** in the viewport to see the NavMesh: green ground is walkable. The NavMesh can be static (built in the editor) or dynamic (rebuilt during play), as the level needs; the locomotion works with either.

## Properties

| Property | What it does | Default |
|---|---|---|
| **Default Acceptance Radius** | How close counts as arrived when an action doesn't say, in centimetres: the gap between the creature's body and its destination. | 50 |
| **Use Agent Radius** | Whether arrival counts the creature's size. On: the radius is measured from the edge of its body (the capsule). Off: from its centre, so the creature walks closer by its own radius. Only arrival; wall clearance comes from the NavMesh. | On |

## Arriving at an actor

A programmer's action can send the creature to an actor, such as a carrot or another rabbit, instead of a point. The creature follows the actor as it moves. The built-in actions go to points, **Move To Target** included (see [Arriving at a target](#arriving-at-a-target)).

- A Character is reached at its feet, another pawn at its pivot lowered by its **Base Eye Height**, and any other actor at its pivot: keep the pivot near the ground. A point more than about the moving creature's half-height above or below its feet is never reached, and the move ends as **Stuck**; how far is too far depends on the creature's size.
- Bumping into the actor also counts as arrived, unless the actor has moved where no path reaches it (see **NoPath** below).
- For a place rather than a thing, such as a pond, an action should move to a point on its shore, as the pond's pivot may be in the middle of the water. **Move To Target** does so when the shore has targets of its own (see [Making an actor a target](targets.md#making-an-actor-a-target)).
- If the actor is destroyed or streamed out during the move, the move fails as **TargetGone** and the creature stops.

## Arriving at a target

**Move To Target** goes to where its target is stored, a point, not to the target's actor, so bumping into the actor does not count as arrived. The creature stands at the target when a new move there would arrive without a step: the point, taken to the NavMesh, is within the **Default Acceptance Radius**, measured flat, and within about the creature's half-height above or below its feet. This is what sets the action's **Arrival Fact** and what the debug view shows as **at it**.

- **It is measured in a straight line**, not along the path. A creature on one side of a thin wall can count as at a target on the other side. Keep targets farther from walls than the creature's arrival distance (its **Default Acceptance Radius**, plus 1.1 times its capsule radius with **Use Agent Radius** on).
- **A walk can end slightly short.** When the path turns a corner, or crosses the border of a nav area, just before the target, the creature can arrive without counting as at the target at the next re-score. An action done at the target still runs as planned. A goal that requires only the Arrival Fact would order the walk again and again, one more reason not to use one.

## Telling the animation how it moves

**Wander** and **Move To Target** have a **Move Effect**: a Gameplay Effect the creature has while it walks. EcoSim applies it when the walk starts and removes it when the walk ends, whether the creature arrived, got stuck or was interrupted. A walk that a movement lock pauses has not ended, so the creature keeps the effect while it stands still (see **MovementLocked** under [Why a move fails](#why-a-move-fails)). The tags the effect grants are yours, and anything that reads the creature's tags can use them: its animation, its sounds, other abilities. Leave it empty if nothing needs to know.

1. **The component.** Add an **Ability System Component** to the creature's Blueprint. EcoSim looks for it once, when the creature begins play, so don't add or remove it later. Without one the effect is not applied, and the log warns.
2. **The effect.** Create a Blueprint with **Gameplay Effect** as its parent class. Set its **Duration Policy** to **Infinite**: EcoSim removes it, an effect with a duration can end before the walk does, and an **Instant** one grants no tags; the log warns about both. If something else applies the same effect to your creatures, give it no stack limit: once at the limit, a walk adds no stack but still removes one when it ends. Under **Components**, add **Grant Tags to Target Actor**, and put your tag, such as `Movement.Walk`, in **Add to Inherited**.
3. **The action.** Pick the effect as the action's **Move Effect**. A calm wander and a hurried walk can use different effects.
4. **The animation.** In the Animation Blueprint's **Event Blueprint Update Animation**, get the pawn's component with **Get Ability System Component**, call **Has Matching Gameplay Tag** with your tag, and keep the answer in a variable that your states read. A programmer's own animation class can fill such variables from tags by itself, with the engine's `FGameplayTagBlueprintPropertyMap`.

The effect does not set the creature's speed, which stays on its movement component.

The first Ability System Component in a level may log `No GameplayCueNotifyPaths were specified`. It comes from the engine, not EcoSim: in **Project Settings > Gameplay Abilities Settings**, add the folder that holds your gameplay cues, or `/Game`, to **Gameplay Cue Notify Paths**.

## Why a move fails

Every failed move, and every failed search for a point (as Wander makes), has one of these reasons, or one added by your programmers. In the [debug view](../debugging/debug-view.md), a failed move shows on the creature's Move line. A failed search orders no move, so it shows only as the last failure, once the action fails with it.

| Reason | What happened | What to check |
|---|---|---|
| **NoPath** | No path on the NavMesh reaches the destination, such as an island or a fenced field. The creature does not walk to the nearest point instead, except when the way is cut off during the move (a creature it follows moves out of reach, or a dynamic NavMesh cuts off the destination): then it walks as close as it can, and the move fails there. A target that leaves the NavMesh entirely fails the move at once, where the creature stands. | The NavMesh view (**P**): is the destination on green ground connected to the creature's? |
| **Stuck** | The creature stopped making progress before arriving. | Something blocking the path, or a target actor whose pivot is too high above the ground (see [Arriving at an actor](#arriving-at-an-actor)). |
| **NoReachablePoint** | A search for a point within a radius found none the creature can walk to. The area may be boxed in, or the search missed: it samples a few spots, so it often misses with a radius below about 300 cm on open ground, and almost always with a radius just above the creature's arrival distance, since only the thin ring beyond it holds points. | The radius (see [Wander](actions.md#wander)), and the NavMesh view around the creature. |
| **OffNavMesh** | A move or a search for a point found the creature standing where its NavMesh does not reach: too far above or below it, beside it, or on ground its AI controller's navigation filter forbids. | Where the creature stands in the NavMesh view (**P**). A creature spawned in the air reads this until it lands, and so does one whose NavMesh is built during play, or only around invokers, until the NavMesh reaches it. If there is a hole right under the creature, turn off **Can Ever Affect Navigation** on its own meshes. |
| **MovementLocked** | Something locked the creature's path following, so it takes no new move until it is unlocked. A walk already under way only pauses, and goes on once unlocked; but if the creature was moved off its path meanwhile, as a hit reaction can, the walk then fails as **Interrupted**, and if it changed to another target or plan meanwhile, or its target was moved, the new walk fails as MovementLocked. | The Blueprint node **Lock AIResources with Animation**: each lock needs its **Unlock AIResources with Animation**, also when the animation is interrupted. If the unlock is there, the plan went on to a walk before the animation had finished. |
| **TargetGone** | The actor the creature was moving to no longer exists. | Usually nothing. When the target of an action's **Target Kinds** is gone, such as food another creature ate, the plan ends instead, and the debug view shows it under **Last stopped plan**. |
| **Replaced** | The same creature got a newer move order. | Nothing; the new order took over. |
| **Stopped** | The action that gave the order stopped it. | Nothing. |
| **Interrupted** | Something other than the action ended the move: another system moving the creature through its AI controller, or the locomotion being removed. | When another system interrupted it, the log says so (below). Removing the locomotion logs nothing. |
| **NoLocomotion** | The action could not move the creature at all: it has no locomotion component, or the component was destroyed (as when its actor is). | Step 3. |
| **NoTarget** | An action that moves to a target has none, because it names no **Target Kinds**. The output log also says so when the creature begins play. | The action's **Target Kinds** (see [Actions that need a target](targets.md#actions-that-need-a-target)). |
| **NoController** | The creature has no AI controller, or lost it during the move. | **Auto Possess AI** (step 2). Losing it mid-move is normal when a creature dies. |
| **NoMovement** | The pawn has no movement component the AI controller can drive. | Step 1. |
| **NoNavigation** | The world has no navigation system. | **Enable Navigation System** in the World Settings. |
| **NoNavMesh** | The level has no NavMesh, or the streamed level that holds it has not loaded yet. | Step 6: place a **Nav Mesh Bounds Volume**. With several **Supported Agents** in the Navigation System project settings, a creature bigger than all of them uses one built for a smaller size, with no failure: check one fits it. |

## Messages in the log

| Message | What it means | What to do |
|---|---|---|
| `EcoSim: <creature> cannot move: …` | The move fails as NoController, NoMovement, NoNavigation or NoNavMesh; the message says which setup step is missing. It appears once per creature and reason. | Follow the message, or the table above. |
| `EcoSim: <creature> had no Ability System Component when it began play, so <effect> is not applied; …` | The running action has an effect to apply, such as its **Move Effect**, but the creature's actor had no Ability System Component when it began play; one added later is not seen. The action runs without it. It appears once per creature. | Add the component to the creature's Blueprint, or clear the effect on the action. |
| `EcoSim: <creature>'s Move Effect <effect> is not Infinite, …` | The effect can end while the creature still walks, or, if Instant, grants no tags at all. It is applied as it is. It appears once per creature. | Set the effect's **Duration Policy** to **Infinite**. |
| `EcoSim: <creature>'s move was interrupted by something else using its AI controller (…)` | Another system (a Behavior Tree, a State Tree, your own Blueprint) moved the creature through the same AI controller. With **OffPath** in the brackets, the creature was moved off its path while its movement was locked. | Let EcoSim alone move its creatures. |
| `EcoSim: <creature>'s move ended as it started, on a path update or a custom nav link of its AI controller.` | The engine ended the move inside the call that started it, so EcoSim never knew its id. The move fails as Interrupted. | Rare; if it repeats, check custom nav links or code that updates the controller's path. |
| `EcoSim: <creature> was given an acceptance radius of …` (*ensure*) | An action asked for a negative radius. The creature moves with 0. | Fix the action's radius: 0 or more. |
| `EcoSim: <creature> was asked for a random point within …` | An action such as Wander asked for a point within a radius of 0, or within a circle where the creature already counts as arrived, so it finds none. Once per creature and reason. | Give the action a radius well beyond the creature's arrival distance: its **Default Acceptance Radius**, plus 1.1 times its capsule radius with **Use Agent Radius** on. A radius just above that distance almost never finds a point, with no message. |
