# Playground: map first, tabs and pixel art

Asked by Enrique on 2027-01-01, from the redesign that came with the outside audit. Playground only (`docs/playground/`), not the plugin.

## Design note (what and why)

- **What:** the map is the first thing on the page, with the populations beside it. Charts, Settings and Seed tests are tabs, and the experiments open from one button. Animals, plants and experiments are pixel art.
- **Why:** the page was one long column with the map below the fold, and the faces were hard to tell apart at 1x.
- **Populations** replaces the row of tiles and the species buttons under the map: a row shows the number, trend and status, and a click picks out the species. It stays beside the charts and the settings, so a change still shows its effect.
- **Art as text** (`art.js`): one letter per pixel, so it is edited and reviewed like code, and it also works when the page is opened from disk, where a browser won't turn an image file into the icons the lists use.
- **Movement is only drawn.** The simulation still moves animals a tile at a time; the map eases them there. With reduced motion they are at their tile at once.
- **Unchanged:** the settings, saved presets, links and setup codes, and every result of the simulation.

Added the same day (Enrique):

- **Main graph** on Map and Charts: a banner with a landscape for the season, one large graph (population, food and water, deaths) and the key moments. The banner sits above the map and the graph right under it, so that the map and its effect on the numbers are on one page; at first both were only in Charts. The banner is slim, and slimmer on phones and low windows, to leave the map its room, and it replaces the clock beside the buttons. The small graphs stay in Charts, because foxes and wolves are almost flat on a scale shared with mice.
- **Kill record** with totals and replays. `core.js` notes each kill and, for the graph, deaths by cause and pond water over time; nothing in the simulation reads them. The page keeps everyone's place for the last four seconds, since in a crowd most catches start next to the prey, and a replay of the hunt alone would show nothing.
- **Camera** that zooms in on a picked animal and follows it.
- **Marks over the animals**, so that someone who knows nothing about the project can see what is happening without an explanation. Tried with a mark on every busy animal: clear with a few hundred animals, unreadable at 1,500, when most marks were prey running from a predator. So at most 60 are drawn, hunts, births and deaths first, and none covers another.
- **Two experiments**: fast-growing grass and slow-filling ponds.
- **Left out of the redesign:** the time slider, the comparison of an experiment with one other world (Seed tests compare many), and its Spanish texts.
