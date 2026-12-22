# M2.13 Action effects

Settled by Enrique on 2026-12-22: a Gameplay Ability System (GAS) effect carries the tags an action wants on its creature, EcoSim depends on GAS, and each action decides what it triggers.

## Design note (what and why)

- `Wander` and `Move To Target` get a `Move Effect`, a Gameplay Effect picked in the editor: applied while the creature walks, removed when it stops. It replaces the gait.
- Why: the animation read the gait from EcoSim's locomotion (`GetCurrentGait`) and had to know EcoSim's `Gait` tags, which coupled two layers. With an effect, EcoSim applies and removes an asset without knowing what it grants, and the animation reads its creature's tags without knowing EcoSim.
- Nothing on `FEcoAction`: each action triggers the effects, abilities or other logic it wants and cleans up in its own `End`, which always runs while the world runs (Enrique; the same principle as `GetExtraCost`). Other: an effect on every action, applied and removed by the executor, a field most actions never use.
- EcoSim depends on the engine's GameplayAbilities plugin. Other: a bridge module that maps tags to effects, a core free of GAS but two places to keep in step.
- The planner's facts stay EcoSim's: it needs an action's effects before running it, and off-screen creatures have no actor. This replaces the gait decisions of 2026-12-09 and 2026-12-10, not the one of 2026-12-03: GAS does not run the actions.

## How (Claude's proposal)

- `EcoAbilitySystem` (`EcoAbilitySystem.h`) is what any action uses: `Find` gives the creature's Ability System Component, to trigger an ability or anything else; `ApplyEffect` applies an effect and returns its handle, which the action keeps in its instance data; `RemoveEffect` takes that one back.
- The actor is the one the creature's locomotion belongs to, since a creature's state holds no actor. With no actor nothing is applied, without a warning (M8's off-screen creatures). An actor with no Ability System Component gets a warning each time an effect is not applied.
- `RemoveEffect` removes one stack, so it never takes a stack something else applied.
- `Move To Target` applies the effect once, when its first order starts a walk: not when the creature is already there or the move is refused, and not again when the destination changes. `Wander` does the same at each order, and removes it when that move ends, so a resting creature has none.
- The engine warns once when it looks for gameplay cues with no path set, so the project sets `/Game` in `DefaultGame.ini`; the guide tells users to.
- Removed: `FEcoMoveRequest::Gait`, `GetCurrentGait` and the `Gait` tags.
- Checked in the 5.8 source: `FActiveGameplayEffectHandle` finds its component only while the effect is active, so removing one that expired, or whose actor is gone, does nothing; granted tags need an effect that is not Instant (`TargetTagsGameplayEffectComponent.cpp`); an Animation Blueprint can map tags to its variables with `FGameplayTagBlueprintPropertyMap`.

**Done when:** a walking creature has the tags its Move Effect grants and a resting, arrived or interrupted one has none; the designer and C++ guides say how to set it up; no gait is left in the code or the guides.
