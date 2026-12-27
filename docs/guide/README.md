# EcoSim user guide

EcoSim simulates an ecosystem: creatures with needs choose goals, plan how to reach them, and keep the world alive without scripting. This guide is for the people who use it. The rest of `docs/` is the developers' record and is not needed to use the plugin.

The editor, the debug view and the log say **agent** where this guide says creature: an agent is a creature that EcoSim runs.

EcoSim needs Unreal Engine 5.9. Enable it in **Edit > Plugins**; to build it from this repository first, see the [README](../../README.md#build).

| Guide | For | What it covers |
|---|---|---|
| [Designer guide](designer/README.md) | Designers building creatures in the editor, without code | A first creature, needs, goals, actions, movement and targets |
| [Programmer guide](programmer/README.md) | Programmers extending EcoSim in C++ | New actions, and reading a creature from your own code |
| [Debugging guide](debugging/README.md) | Anyone working out why a creature did something | The in-game debug view and what each part means |

EcoSim is in development. Each guide lists the pages that exist today and the ones still to come, so you can tell what is ready to use. For now creatures do not die or breed, and nothing they eat or drink runs out.
