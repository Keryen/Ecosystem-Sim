# Playground: add animals to the running world

Asked by Enrique on 2026-12-07; option A chosen on 2026-12-08. Playground only (`docs/playground/`), not the plugin.

## Design note (what and why)

- **What:** an "Add animals" card in the side panel: species, count (1–20), Add. The animals appear on random land tiles of the current world, which keeps running.
- **Why:** to test balance questions mid-run ("would 5 more foxes have stopped the rabbit boom?") without starting a new world from changed settings.
- **Same as starting animals.** Added animals are set up exactly like the world's first ones (random age up to twice maturity, hunger and thirst up to 0.4), through one shared function in `core.js`, so the two cannot drift apart. Newborn-like additions would test juveniles, not the species.
- **Revival is allowed.** Adding a species that died out clears its "Gone at" time, so the tile, log and extinction story match the map. Species that are switched off or start at 0 are not offered: turning them on is a settings change and needs a new world.
- **The population cap still applies.** Animals past the cap are not added, and the log says how many were refused.
- **Every addition is logged** in "What just happened". It uses the world's random numbers, so a run with additions no longer replays from its seed; the log line makes that visible. Batch tests and sweeps never add animals.
- **Done when:** a run without additions gives the same results as before the change (same summaries for the same seeds), the card works in the page, and the playground README describes it.
