# Designer guide

How to build creatures in the editor, without writing code. A creature has **needs** (thirst, hunger) that grow over time; the most urgent one picks a **goal**; the planner chains **actions** to reach it.

## Pages

- [Needs](needs.md): what a need is, how to add needs to a creature, and how to tune how fast they grow and how urgent they feel.
- [Goals](goals.md): how a creature chooses what to do, how to set up its goals, and how to tune the choice.

## Still to come

- **Actions**: what a creature can do, and what each action needs and changes.
- **Species**: one data asset per kind of creature, holding its needs, goals and actions. Until it exists, needs and goals are set on each creature's Eco Agent component.
