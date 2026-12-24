# Programmer guide

How to extend EcoSim when the editor is not enough. For now a new action needs C++; simple ones in Blueprint are still to come. Designers use what you add from the same editor lists as the built-in pieces.

## Pages

- [C++ actions](cpp-actions.md): writing a new action type, its lifecycle, its per-creature data, moving the creature, triggering effects and abilities, working on a target, what an action costs, how good a target is, writing a locomotion, working with other creatures, and what each log message means.

## Still to come

- **Blueprint actions**: writing an action's execution in Blueprint through the wrapper action.
- **Reading creature state from code**: finding a creature's needs through the EcoSim world subsystem.
- **New kinds of needs**.
