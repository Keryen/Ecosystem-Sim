# Ecosystem playground

A browser sandbox for balancing ecosystems. A small woodland food web (grass, shrubs and browse; rabbits, mice, deer and boars; foxes and wolves) runs on a tile map, and the populations rise and fall from what the animals do. Rules such as territories, hiding places, seasons and droughts can each be switched off, and every number can be changed, to see which ones keep the food web alive.

Open `index.html` in a browser to run it, or use the published copy at https://keryen.github.io/Ecosystem-Sim/.

![The "Remove the wolves" experiment: over about 18 simulated minutes boars grow from 10 to over 100 and deer from 20 to over 80, while ripe browse falls from 78% to 1%.](media/remove-the-wolves.png)

*"Remove the wolves": with nothing hunting them, deer and boars multiply until browse runs short.*

## How it relates to EcoSim

The playground is for questions about **balance**: which needs, rates and ecological rules let populations of predators and prey survive together. It is not a demo of EcoSim's AI.

- **Decision-making is deliberately simple.** An animal flees a predator it can see; otherwise it acts on its most urgent need (food, water or a mate). In the plugin, creatures choose goals by utility scoring and plan their actions with a goal-oriented planner.
- **Look for ratios, not final numbers.** In Unreal, navigation, perception and animation timing change how fast animals eat, drink and hunt, so values found here are a starting point for tuning in the engine.
- **Some rules are decisions in disguise.** "Predators ignore rare prey" and "Lonely animals search further" are hard-coded rules here. In EcoSim they would be choices: target selection picks which prey to hunt, and utility scoring how much finding a mate matters.

## Using it

- **Map** comes first, with the populations beside it. Hover over a creature for a quick look, click it (or use Pick a creature in the inspector, which also works from the keyboard): the map zooms in and follows it, and the inspector shows its needs and reasons. Scrolling the map stops the following, and Clear goes back to the zoom from before. Zoom with 1×, 2× and 3× (phones start at 2×), hide the plants, or show where animals died in the last ten minutes. "What just happened" logs droughts, crashes and extinctions, and the diagram shows who eats whom.
- **Marks** over the animals show what each one is doing: eating, hunting, drinking, finding a mate or running from a predator, with a dashed line from a hunter to its prey, and births, catches and other deaths as they happen. When the map is crowded only the 60 that matter most are drawn. They show at 1× and 4× speed, since faster than that they would only flicker, and a click on their key hides them.
- **Kill record**, under the map: how many of each prey the foxes and the wolves have caught, and the last 12 kills. Click one to see its last four seconds in slow motion. Run to the next kill runs the world ahead, pauses it at the next catch and plays it.
- **Populations** shows each species' number, its change over the last two minutes, a status and a short graph. Click a row to pick out that species on the map and on the large graph. On a wide screen it stays in view beside the charts and the settings.
- **Experiments**, the gold button at the top, offers six changes and says what to watch in each. Five start a new world from the defaults; the drought starts in the running world. Anything that replaces your settings (an experiment, Back to defaults, loading a preset or a pasted setup, watching a batch seed) offers "Restore my settings".
- **The banner and the large graph** are on both Map and Charts. The banner is a landscape that follows the season and turns dry in a drought, with the time and the number of animals. The graph, right under the map, shows the populations, the food and water, or the deaths per minute by cause. Show the whole run or only its last minutes, draw each species as a share of its own peak, and point at the graph (or use the arrow keys) to read the numbers. Key moments, such as the first kill, the highest number and the biggest drop, mark their time on it.
- **Charts** adds every population on its own scale, predators against prey, and causes of death by species.
- **Add animals**, under Populations: put more of a species into the running world to test a question mid-run, such as whether more foxes would stop a rabbit boom. They appear on random land, set up like the world's starting animals. The population cap still applies, a species that died out comes back, and each addition is logged in "What just happened". A run with additions no longer replays from its seed.
- **Settings**: every rule and number, with an option to show what each one means, a count of changed settings on each card, and a note when changes are waiting for a new world. Presets, and a setup code (one line holding everything that differs from the defaults) to share a setup.
- **Links**: "Copy link to these settings" (under Settings) and "Copy link" in an experiment's note make a link that opens the playground with that setup or experiment. The setup travels after the `#`, so it is never sent to a server; once opened, it is removed from the address so a reload doesn't apply it again.
- **Seed tests**: run the current settings on many random worlds in the background and see how often every species survives, compare against the defaults or a preset, or sweep one setting across a range. Each percentage comes with the range it likely has on many more seeds, since a small batch can look safer than it is. Failed runs come with a short account of how the species died out.

Settings and presets are kept in the browser's local storage. Nothing is loaded from other sites and nothing is sent anywhere.

## Files

| File | Purpose |
|---|---|
| `index.html` | The page: colours for light and dark themes, the help text, and the call that starts the playground |
| `core.js` | The simulation: world, plants, water, species, needs, the simple decision rules, and run summaries. No DOM, so it also runs in Web Workers and in Node |
| `art.js` | The pixel art (animals, plants, experiment icons, marks), written as text: one letter per pixel. Edit a letter to change a pixel |
| `ui.js` | The interface: title bar and tabs, map, kill record, charts, food web, settings, batch tests and sweeps. Needs `core.js` and `art.js` loaded first |
| `preview.png` | The image link previews show (1200×630), named in `index.html`'s `og:image` tag |
| `media/landscape-*.png` | The banner's five landscapes (four seasons and drought), 640×90. Without them the strip is plain green |
| `media/remove-the-wolves.png` | The animated PNG above, recorded from the page in headless Chrome |

A new species also needs a picture in `art.js`; without one it is drawn as a dot.

Species are data. Each entry in `SPECIES_DEFS` in `core.js` gives the species' diet (plant kinds or other species), where it shelters from predators, and whether it scavenges; predators are worked out from the diets. Its numbers (start count, hunger, thirst, breeding, speed, sight and so on) are in `DEFAULTS`.

The simulation is deterministic for a given seed and settings, so a batch result can be reproduced by loading the same seed in the live view.

Run the core in Node:

```
node -e "const K = require('./core.js')(); const r = K.runSummary(K.DEFAULTS, 1, 1800); console.log(r.survived, r.story)"
```

Batch tests use Web Workers created from the page itself. If a browser blocks them when the page is opened as a local file, the tests still run on the page, more slowly; serving the folder (for example `python -m http.server` in this folder) avoids that.

## License

Part of EcoSim. A license has not been chosen yet; until one is added, all rights are reserved.
