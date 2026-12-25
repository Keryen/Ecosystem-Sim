# Programmer guide

How to extend EcoSim when the editor is not enough. For now a new action needs C++; simple ones in Blueprint are still to come. Designers use what you add from the same editor lists as the built-in pieces.

## Pages

- [C++ actions](cpp-actions.md): writing a new action type, its lifecycle, its per-creature data, moving the creature, triggering effects and abilities, working on a target, what an action costs, how good a target is, writing a locomotion, working with other creatures, and what each log message means.
- [Reading a creature from code](reading-creatures.md): getting from an actor to its creature's needs, goal, action and facts, for a hunger bar over its head or a sound.

A new need takes no code: designers add it with a tag and its settings (see the designer guide's [Needs](../designer/needs.md)).

## Still to come

- **Blueprint actions**: writing what an action does in Blueprint. There are no Blueprint nodes for reading a creature yet either.
