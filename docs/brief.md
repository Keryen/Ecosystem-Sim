# EcoSim brief

## What it is

EcoSim is a C++ plugin for Unreal Engine 5.8 that simulates ecosystems. Species are data assets, every creature's decisions come from a GOAP planner you can inspect in the debugger, and the world keeps living when the player isn't looking. A Behavior Tree or StateTree is a hand-authored script of what to do. EcoSim instead gives a creature needs, goals and actions, lets it work out its own plan, and lets populations rise and fall from those choices. Offspring inherit their parents' traits with small mutations, so species adapt over generations. The first example is a Sebastian Lague-style world of plants, rabbits and foxes.

## Who it is for

- **Designers** are the main users. They build and tune species as data assets, make simple behaviour changes in Blueprint, and debug creatures in the editor without reading code.
- **Programmers** extend it in C++ when a change needs more: new actions, locomotion adapters, new kinds of needs.
- Both need documentation written for them, in-editor help (tooltips, sensible limits, validation messages that say how to fix a problem) and a debugger that explains decisions in tag and action names.

## Goals

1. **Portfolio piece.** A reviewer reading the repo sees clean module boundaries, tested core code, a decision log and explainable AI. *Achieved when* the showcase video (M9) and the repo can be shown to a studio without caveats.
2. **Species from data.** A designer builds a new species from a data asset, with no code beyond, at most, one new action. *Achieved when* the second species exists that way (M4).
3. **Explainable decisions.** For any agent, the debugger shows why it chose its goal, what plan it holds, and why that plan beat the others. *Achieved when* any behaviour can be explained from the debugger alone (M3). The visual tools can be generated quickly; what matters is the information they show.
4. **A self-sustaining ecosystem.** Populations grow and shrink from foraging, hunting, mating and dying, not from spawn scripts. *Achieved when* a 20-minute run shows the full cycle without scripting (M6), and 30 simulated days run headless with both species surviving a drought (M7).
5. **Evolution.** Traits such as speed and sense range are genes: inherited from both parents, mutated slightly, and shaped by who survives. *Achieved when* the recorder shows traits drifting under selection, for example rabbits getting faster when foxes are around (M5 and M7).
6. **Fab-ready quality.** Built as if it will ship: own modules, validation that doesn't crash the editor, budgets instead of per-actor Tick. Whether it actually ships is decided at the gate after M7.
7. **Easy to use and extend.** A designer can build, tune and debug a species from the user guide and the editor alone; a programmer can add a C++ or Blueprint action from the programmer guide. *Achieved when* Samuel builds a species from the guide in the M4 usability test, and the M9 showcase species is built the same way.
8. **Learning.** I understand every part I build: search and A*, utility scoring, plan execution, simulation LOD, and Unreal's module, reflection and subsystem machinery.

## Non-goals (version 1)

- **Flying or swimming creatures.** Ground creatures on NavMesh only, behind the `IEcoLocomotion` interface so others can come later.
- **A Blueprint-first framework.** The framework (planner, executor, ecosystem) is C++ and behaviour is built from data. Individual actions can be written in C++ or in Blueprint, as StateTree tasks can.
- **Running outside Unreal.** EcoSim is built for Unreal. EcoPlanner avoids Engine to stay lightweight, easy to debug and easy to test, not to be moved to another engine.
- **Third-party dependencies.** Debug tools use Unreal's own systems (Gameplay Debugger, Visual Logger, Slate), not ImGui or other external plugins.
- **Scripted population control.** Population limits are only a safety net; they never keep the ecosystem alive.
- **Hand-authored behaviour per creature.** No Behavior Trees or per-species state machines; behaviour emerges from needs, goals and actions.
- **Not in the plan, to confirm:** save/load (the data layout allows it later) and multiplayer.

## Glossary

- **Fact:** a discrete, true-or-false statement about the world as one agent sees it, such as "has food nearby". Facts are named by GameplayTags and stored as bits in a compact world state. The planner only ever reasons over facts.
- **Need:** a deficit per agent from 0 (satisfied) to 1 (desperate), such as hunger or thirst, that changes at a linear rate over time; one urgency curve per need turns its value into an urgency from 0 to 1. The planner never sees needs; they only decide which goal wins.
- **Goal:** a set of facts the agent wants to be true, such as "is fed". Each goal gets a utility score from need urgency times goal weight. The highest score wins, with hysteresis so the agent doesn't flicker between goals.
- **Action:** a stateless step the planner can choose, with preconditions and effects (both facts) and a cost. It is a `FEcoAction`-derived struct in the species asset; per-agent runtime data lives in its instance data. It runs through a few primitives: move, animate, use a resource.
- **Plan:** the cheapest ordered sequence of actions that turns the current facts into the goal's facts. It is found by regressive A*, searching back from the goal, and is validated on a copy of the state. Preconditions are rechecked when each action starts, and the agent replans if a step fails.
- **Species:** one data asset (`UEcoSpeciesDefinition`) holding needs, goals, actions, diet, threats and life cycle. Every agent of that species shares it.
- **Agent:** one creature: its needs, age, health and current plan, held in plain structs owned by the world subsystem. The actor is only a view onto it, which is what makes simulation LOD possible.
- **Trait (gene):** a per-agent number such as speed, sense range or gestation time, with a species default and an allowed range. At birth it is inherited from both parents plus a small mutation. Actions and needs read traits instead of hardcoded values.
- **Instance data:** an action's per-agent runtime state, such as seconds spent drinking. It keeps the action itself stateless, as in StateTree.
- **Simulation LOD:** updating distant or unseen agents less often and more coarsely, so the world keeps living off-screen within a budget (M8).

There is no fixed agent-count target. The M8 benchmark measures what the simulation sustains, and the result becomes a selling point if it is strong.
