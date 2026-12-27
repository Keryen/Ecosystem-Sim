# Designer guide

How to build agents in the editor, without writing code. An agent is a character that EcoSim runs, such as a rabbit. It has **needs** (thirst, hunger) that grow over time; the most urgent one picks a **goal**; the planner chains **actions** to reach it.

## Pages

- [A first agent](first-agent.md): a rabbit that explores, drinks, eats and rests, with every setting it needs. Start here.
- [Needs](needs.md): what a need is, how to add needs to an agent, and how to tune how fast they grow and how urgent they feel.
- [Goals](goals.md): how an agent chooses what to do, how to set up its goals, and how to tune the choice.
- [Actions](actions.md): facts, what an action needs and changes, starting facts and exclusive fact groups, the built-in actions (Wait, Wander, Move To Target, Relieve Need), what the agent tries after an action fails, when a running plan ends early, and how an agent chooses between two ways to one goal and changes to a cheaper one.
- [Making an agent move](movement.md): setting up an agent to walk on the NavMesh, arriving at actors, telling its animation when it walks, and why a move fails.
- [Targets](targets.md): making an actor something agents go to and use, which actions need a target, how an agent chooses one, when it changes to a better one or gives up on one that failed, what happens when it disappears, and why none is chosen.

## Still to come

- **Species**: one data asset per kind of agent, holding its needs, goals and actions. Until it exists, needs, goals and actions are set on each agent's Eco Agent component.
