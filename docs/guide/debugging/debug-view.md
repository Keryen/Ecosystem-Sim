# The debug view

The **EcoSim** category of Unreal's Gameplay Debugger shows what a creature is thinking right now: its needs and the goals it weighed at its last decision, by name.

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
  Need.Thirst  0.42, 0.42
  Need.Hunger  0.30, 0.30
Goals  (urgency x weight x inertia x discouragement = score; next re-score in 0.31 s)
> Goal.Drink  [Need.Thirst]  0.42 x 10.00 x 1.25 x 1.00 = 5.25
  Goal.Eat  [Need.Hunger]  0.30 x 10.00 x 1.00 x 1.00 = 3.00
  Goal.Explore  [(fallback)]  1.00 x 0.20 x 1.00 x 1.00 = 0.20
```

- **Needs**: each need's value now, from 0 (satisfied) to 1 (desperate), and the urgency its curve gives that value. See [Needs](../designer/needs.md).
- **Goals**: every goal from the creature's last decision, best first, with the need that drives it in brackets (or **(fallback)** for a goal with no need) and each factor behind its score. The goal the creature is pursuing is marked with **>**. Goal names are coloured: green for the goal being pursued, orange for goals that scored but were not chosen, red for goals that scored 0. See [Goals](../designer/goals.md).
- **Next re-score**: how long until the creature weighs its goals again.

If the selected actor is not a creature, or is not playing yet, the view says so.

## Reading it

- **A creature ignores a need you expect it to deal with**: compare the urgency with the need's value. If the value is high but the urgency is low, the need's urgency curve is holding it back.
- **A creature keeps switching goals**: two goals with close scores. The current goal's inertia (the third factor) should keep it; raise Current Goal Inertia if it does not.
- **A goal is stuck at 0**: its urgency is 0 (the need is satisfied, or the creature does not have that need), its weight is 0, or its discouragement is 0 because an action of its plan just failed.
- **The creature did something a moment ago and you missed why**: this view only shows the present. A history view comes later.
