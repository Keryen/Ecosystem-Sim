# A first agent

A rabbit that explores, drinks, eats and rests on its own, with every setting it needs. Build it once as it is here, then change one thing at a time; each part links to the page that explains it. A property not named here keeps its default.

## 1. Tags

In **Project Settings > Gameplay Tags**, add:

- `Need.Thirst`, `Need.Hunger`, `Need.Fatigue`
- `Goal.Drink`, `Goal.Eat`, `Goal.Rest`, `Goal.Explore`
- `Fact.Hydrated`, `Fact.Fed`, `Fact.Rested`, `Fact.Explored`
- `Target.Water`, `Target.Plant`

## 2. The level

1. Place a **Nav Mesh Bounds Volume** over flat ground, about 40 m across, and press **P** to check that the ground turns green (see [Making an agent move](movement.md#setting-up-an-agent)). On much larger ground the rabbit can wander away from its water and food: it only knows of targets within its **Sense Range**, 20 m.
2. Around the place where the rabbit will start, about 10 m from it, place four **Target Point** actors on the ground. Give each an **Eco Target** component, two with the **Kind** `Target.Water`, on opposite sides, and two with `Target.Plant`, on the other two. Real plants and ponds come later: their collision needs some care (see [Making an actor a target](targets.md#making-an-actor-a-target)).

## 3. The Blueprint

1. Create a Blueprint based on **Character**, and give its **Mesh** component a mesh so you can see it. If you add a **Static Mesh** component instead, such as a cube, turn off **Can Ever Affect Navigation** on it, as Unreal already does for the Character's own mesh. Otherwise it cuts a hole in the NavMesh under the rabbit, which then never moves.
2. Set **Auto Possess AI** to **Placed in World or Spawned**.
3. Add two components: **Eco Agent** and **Eco Nav Mesh Locomotion**.

## 4. The Eco Agent's settings

All of them are under **Eco Sim** in the component's details.

**Needs** (see [Needs](needs.md)):

| Tag | Seconds To Desperate | Starting Value | Satisfied Fact |
|---|---|---|---|
| `Need.Thirst` | 120 | 0.4 | `Fact.Hydrated` |
| `Need.Hunger` | 240 | 0.4 | `Fact.Fed` |
| `Need.Fatigue` | 480 | 0.4 | `Fact.Rested` |

**Goals** (see [Goals](goals.md)):

| Tag | Required Facts | Need | Weight |
|---|---|---|---|
| `Goal.Drink` | `Fact.Hydrated` | `Need.Thirst` | 10 |
| `Goal.Eat` | `Fact.Fed` | `Need.Hunger` | 10 |
| `Goal.Rest` | `Fact.Rested` | `Need.Fatigue` | 1 |
| `Goal.Explore` | `Fact.Explored` | None | 0.2 |

**Actions** (see [Actions](actions.md)):

| Label | Type | Need | Target Kinds | Effects True |
|---|---|---|---|---|
| Wander | Wander | | | `Fact.Explored` |
| Go To Water | Move To Target | | `Target.Water` | |
| Drink | Relieve Need | `Need.Thirst` | `Target.Water` | `Fact.Hydrated` |
| Go To Food | Move To Target | | `Target.Plant` | |
| Eat | Relieve Need | `Need.Hunger` | `Target.Plant` | `Fact.Fed` |
| Rest | Relieve Need | `Need.Fatigue` | | `Fact.Rested` |

A walk and the action done where it ends name the same **Target Kinds**: that is how the rabbit knows it must walk to the water before it drinks.

Most mistakes are a tag that differs between two places that must match. The log reports some of them, but not all, so check these first:

- A need's **Satisfied Fact** is the fact its goal has in **Required Facts**, and the one its Relieve Need has in **Effects True**.
- The **Kind** of the actors in the level is one of the actions' **Target Kinds**, or sits under one.

Other mistakes, such as a **Need** that the agent does not have or a walk whose **Target Kinds** are not those of any action done there, are named in the **Output Log**, in lines with `EcoSim:` (see the messages about [actions](actions.md#messages-in-the-log) and [goals](goals.md#messages-in-the-log)).

## 5. Play

Compile the Blueprint, drag one rabbit into the level between the four targets, on green ground, and press Play.

The Starting Values are high so that you see everything within a minute:

| After about | The rabbit |
|---|---|
| 0 seconds | Explores: walks to a point, waits a moment, walks on. |
| 12 seconds | Goes to the water and drinks. |
| 24 seconds | Goes to a plant and eats. |
| 48 seconds | Rests where it stands. |

The times are longer when its exploring has taken it far away. Drinking, eating and resting each take about 2.5 seconds. The rabbit only stands still meanwhile, as [Relieve Need](actions.md#relieve-need) plays no animation. Afterwards it drinks about once a minute, eats every two and rests every four. Once it works, lower the Starting Values.

If something doesn't happen, select the rabbit in the [debug view](../debugging/debug-view.md) and look for what you see under [Reading it](../debugging/debug-view.md#reading-it).
