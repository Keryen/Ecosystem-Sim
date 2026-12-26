# Designer guide

How to build creatures in the editor, without writing code. A creature has **needs** (thirst, hunger) that grow over time; the most urgent one picks a **goal**; the planner chains **actions** to reach it.

## Pages

- [A first creature](first-creature.md): a rabbit that explores, drinks, eats and rests, with every setting it needs. Start here.
- [Needs](needs.md): what a need is, how to add needs to a creature, and how to tune how fast they grow and how urgent they feel.
- [Goals](goals.md): how a creature chooses what to do, how to set up its goals, and how to tune the choice.
- [Actions](actions.md): facts, what an action needs and changes, starting facts and exclusive fact groups, the built-in actions (Wait, Wander, Move To Target, Relieve Need), what the creature tries after an action fails, when a running plan ends early, and how a creature chooses between two ways to one goal and changes to a cheaper one.
- [Making a creature move](movement.md): setting up a creature to walk on the NavMesh, arriving at actors, telling its animation when it walks, and why a move fails.
- [Targets](targets.md): making an actor something creatures go to and use, which actions need a target, how a creature chooses one, when it changes to a better one or gives up on one that failed, what happens when it disappears, and why none is chosen.

## Still to come

- **Species**: one data asset per kind of creature, holding its needs, goals and actions. Until it exists, needs, goals and actions are set on each creature's Eco Agent component.
