# Needs

A need is something a creature has to keep satisfied: thirst, hunger, rest. Each need grows on its own over time, and actions such as drinking or eating bring it back down. Once a need is urgent enough, the creature drops what it is doing and deals with it.

## How a need works

- A need's value goes from **0 (satisfied)** to **1 (desperate)**. Higher always means it matters more.
- The value grows at a steady rate. You set the rate as the number of seconds a need takes to go from satisfied to desperate when nothing satisfies it. While [Relieve Need](actions.md#relieve-need) lowers a need, it does not grow.
- A need that reaches 1 stays there and does the creature no harm for now: it does not weaken or die.
- The **urgency curve** turns the value into an **urgency** from 0 (can wait) to 1 (most urgent). Urgency is what the creature compares when it decides what to do next, so the curve is where you shape behaviour: a thirst that is ignored until it gets serious, a fear that spikes at once.
- Needs are not facts the planner reasons about. They only decide which goal the creature pursues (see [Goals](goals.md)); the planner then works out how to reach it.
- Time is simulation time, which for now follows game time: needs stop growing while the game is paused and grow faster or slower with time dilation.

## Adding needs to a creature

1. Open the creature's Blueprint (or select the actor in the level).
2. Add the **Eco Agent** component (under EcoSim in the Add Component list). It makes the actor a creature in the ecosystem.
3. In the component's details, under **Eco Sim > Needs**, add one entry per need and fill in its properties (below).

Needs are read once, when the creature begins play. Changing them on a creature that is already playing has no effect; edit the Blueprint or the placed actor instead.

> For now each creature holds its own needs. When species assets arrive, needs move there, so every rabbit shares one list.

## Properties

| Property | What it does | Default |
|---|---|---|
| **Tag** | The need's name, a gameplay tag under `Need` (for example `Need.Thirst`). Goals, actions and the debugger refer to the need by this tag. The picker only shows tags under `Need`. Give each need of a creature a tag of its own: with the same tag twice, they all use the first need that has it. | None |
| **Seconds To Desperate** | Seconds of simulation time for the need to go from satisfied (0) to desperate (1) when nothing satisfies it. Smaller is faster. The smallest value accepted is 1 second. | 180 (3 minutes) |
| **Starting Value** | The need's value when the creature is spawned, from 0 (satisfied) to 1 (desperate). | 0 |
| **Urgency Curve** | How urgent the need feels at each value. See below. | A straight line from (0, 0) to (1, 1) |
| **Satisfied Fact** | A fact under `Fact` that is true while the need is satisfied (for example `Fact.Hydrated`). The goal that deals with this need requires it. See [Coming back to a need](#coming-back-to-a-need). Leave empty only if no goal deals with this need: otherwise the creature satisfies it once and never again. | None |
| **Satisfied Threshold** | The need's value at which Satisfied Fact turns false, from 0 (satisfied) to 1 (desperate). The smallest value is 0.01, so the fact never turns false right after the need is satisfied. | 0.5 |

To create need tags, open **Project Settings > Gameplay Tags** and add tags under `Need`, such as `Need.Thirst` and `Need.Hunger`.

## Shaping the urgency curve

The curve's horizontal axis is the need's value (0 satisfied, 1 desperate); the vertical axis is the urgency it produces (0 can wait, 1 most urgent).

- **Straight line (the default)**: urgency equals the need. A half-thirsty rabbit is half as urgent as a desperate one.
- **Ignore until it matters**: keep the curve near 0 up to a value such as 0.4, then rise steeply. The creature leaves the need alone while it is mild, then deals with it quickly. Drag keys in the curve editor to draw this; between keys the curve follows the shape set on each key. Set the need's **Satisfied Threshold** near the value where the curve rises, as the creature first deals with a need only past it.
- **Act early**: rise quickly at first and flatten near the top, for needs a creature should never let build up.

You can draw the curve directly on the need, or create a **Curve Float** asset and pick it in the curve's external curve field, so several needs or creatures share one shape. Editing the shared asset changes every need that uses it.

Urgency outside 0 to 1 is clamped, so a curve drawn above 1 still gives 1. A curve with no keys gives an urgency of 0 everywhere, and the creature never treats that need as urgent; keep at least one key.

## Coming back to a need

The planner does not read a need's value; it reasons about facts. A need's **Satisfied Fact** is how the two meet: the fact says "this need is dealt with", and the goal for the need requires it (Drink requires `Fact.Hydrated`). Use a fact of its own for each need, never an action's **Arrival Fact**.

- When the creature starts, the fact is true if the need's Starting Value is below its **Satisfied Threshold**.
- When the need grows and reaches the threshold, the fact turns false. The goal is no longer reached, so it competes again with its normal score.
- Only an action that lists the fact in its **Effects True** makes it true again (Drink makes `Fact.Hydrated` true when it succeeds). An action that is interrupted halfway leaves the fact false, so the creature comes back to finish once the goal scores highest again.
- While the fact is true, the goal that requires it is reached and scores 0, whatever the urgency curve says. So a satisfied need waits until the threshold: set it where you want the creature to start caring, and shape the curve above it.
- After an interruption the curve also counts below the threshold, because the fact is still false. If it is near 0 there, a creature cut short halfway through a drink wanders off, and finishes only once the need has grown again.

The built-in action that lowers a need is [Relieve Need](actions.md#relieve-need). Facts are what actions use and change; see [Actions](actions.md).

## Examples

| Need | Seconds To Desperate | Starting Value | Satisfied Threshold | Curve |
|---|---|---|---|---|
| Thirst for a small animal | 120 | 0.2 | 0.3 | Near 0 until about 0.3, then rises |
| Hunger | 240 | 0 | 0.5 | Straight line |
| Fatigue | 480 | 0 | 0.6 | Near 0 until about 0.6, then rises steeply |

## See also

- **Seeing needs in play**: the [debug view](../debugging/debug-view.md) shows each creature's needs and their urgency by tag name.
