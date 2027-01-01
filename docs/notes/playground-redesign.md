# Playground: map first, tabs and pixel art

Asked by Enrique on 2027-01-01, from the redesign that came with the outside audit. Playground only (`docs/playground/`), not the plugin.

## Design note (what and why)

- **What:** the map is the first thing on the page, with the populations beside it. Charts, Settings and Seed tests are tabs, and the experiments open from one button. Animals, plants and experiments are pixel art.
- **Why:** the page was one long column with the map below the fold, and the faces were hard to tell apart at 1x.
- **Populations** replaces the row of tiles and the species buttons under the map: a row shows the number, trend and status, and a click picks out the species. It stays beside the charts and the settings, so a change still shows its effect.
- **Art as text** (`art.js`): one letter per pixel, so it is edited and reviewed like code, and it also works when the page is opened from disk, where a browser won't turn an image file into the icons the lists use.
- **Movement is only drawn.** The simulation still moves animals a tile at a time; the map eases them there. With reduced motion they are at their tile at once.
- **Unchanged:** `core.js`, the settings, saved presets, links and setup codes.
- **Left out of the redesign:** the landscape banner, the replay of hunts and the time slider, and its Spanish texts.
