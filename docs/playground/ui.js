/* EcoSim ecosystem playground: page and charts.
   Part of EcoSim by Enrique Gonzalez Rodriguez, https://github.com/Keryen/Ecosystem-Sim
   License: not chosen yet; until one is added, all rights are reserved.

   Needs core.js and art.js loaded first. Call EcoPlayground.mount(element, {autoplay: true}) to build the playground inside an
   element. Colours come from CSS custom properties (--bg, --ink, --muted, --surface, --sunk, --line, --water,
   --warn, --accent, --accent-ink, --band, --band-ink) that the host page defines for light and dark themes. */
(function(){
"use strict";
var CORE = ecoCore();
var createSim = CORE.createSim;
var step = CORE.step;
var addAnimals = CORE.addAnimals;
var counts = CORE.counts;
var summarize = CORE.summarize;
var runSummary = CORE.runSummary;
var clone = CORE.clone;
var DEFAULTS = CORE.DEFAULTS;
var SPECIES = CORE.SPECIES;
var SPECIES_DEFS = CORE.SPECIES_DEFS;
var DEF = CORE.DEF;
var CAUSES = CORE.CAUSES;
var DT = CORE.DT;
var waterShare = CORE.waterShare;
var droughtEnd = CORE.droughtEnd;
var inDrought = CORE.inDrought;
var extinctionStory = CORE.extinctionStory;

var LS_PRESETS = "eco-playground-presets-v1", LS_PARAMS = "eco-playground-params-v3", CODE_PREFIX = "eco1:";

// [key, label, min, max, step, applies on reset only, tooltip]
var WORLD_FIELDS = [
  ["w", "Width (tiles)", 40, 120, 4, true, "Map width in tiles. Wider maps hold more creatures and run slower."],
  ["h", "Height (tiles)", 24, 80, 4, true, "Map height in tiles."],
  ["ponds", "Ponds", 0, 20, 1, true, "Number of ponds. Every tile next to water is a place to drink."],
  ["burrows", "Burrows", 0, 120, 1, true, "Refuges for small prey. A rabbit or mouse that sees a fox runs to a burrow in sight, and foxes can't see it inside one."],
  ["fertile", "Grass share", 0.02, 0.6, 0.01, true, "Share of land tiles where grass grows, the rabbits' food."],
  ["shrubs", "Shrub share", 0, 0.4, 0.01, true, "Share of land tiles with seed-bearing shrubs, the mice's food."],
  ["plantRegrow", "Grass regrowth (s)", 10, 300, 5, false, "Seconds for eaten grass to be ripe again, before seasons, droughts and spreading."],
  ["shrubRegrow", "Shrub regrowth (s)", 10, 300, 5, false, "Seconds for a stripped shrub to bear seeds again, before seasons, droughts and spreading."],
  ["browse", "Browse share", 0, 0.4, 0.01, true, "Share of land tiles with young trees and bushes: food for deer and boars, and cover where deer and boars hide from wolves."],
  ["browseRegrow", "Browse regrowth (s)", 10, 300, 5, false, "Seconds for browsed thickets to leaf out again, before seasons, droughts and spreading."],
  ["cap", "Population cap", 200, 3000, 100, false, "Safety net only: births stop while this many creatures are alive. The counter shows when it bites."]
];
var ENV_FIELDS = [
  ["seasonSwing", "Season swing", 0, 1, 0.05, false, "How far plant growth and pond refill rise and fall over a year. 0 means no seasons; 1 means growth stops at the depth of winter."],
  ["yearLength", "Year length (s)", 300, 3600, 60, false, "Seconds for one full cycle of seasons."],
  ["droughtAt", "Scheduled drought at (s)", 0, 7200, 60, false, "When the first scheduled drought starts, in every run, batch runs and sweeps included. Used only when droughts are on."],
  ["droughtEvery", "Drought repeats every (s)", 0, 7200, 60, false, "Seconds from the start of one scheduled drought to the next. 0 means only one."],
  ["droughtLength", "Drought length (s)", 30, 1800, 30, false, "How long a drought lasts, scheduled or started with the Drought button."],
  ["droughtSeverity", "Drought severity", 0.1, 1, 0.05, false, "How much a drought cuts plant growth and pond refill. 1 stops both."],
  ["pondWater", "Water per pond tile", 1, 20, 1, false, "Drinks a full pond holds for each of its water tiles. Used only when ponds can run dry."],
  ["pondRefill", "Pond refill (s)", 10, 600, 10, false, "Seconds for an empty pond to fill up, before seasons and droughts. Used only when ponds can run dry."],
  ["spreadFloor", "Regrowth with no plants around", 0, 1, 0.05, false, "How fast a bare tile with no ripe neighbours regrows, as a share of normal. Used only when plants spread from neighbours."],
  ["switchShare", "Prey ignored below share", 0.05, 0.5, 0.05, false, "With prey switching, a predator ignores a prey species that makes up less than this share of the prey it has seen lately."],
  ["lonelyTime", "Lonely search doubles after (s)", 10, 300, 10, false, "With lonely search, seconds without a partner for the mate search range to double (it grows up to three times)."],
  ["fatMax", "Largest fat reserve", 0.1, 1, 0.05, false, "With fat reserves, the most fat an animal can carry, in full meals' worth of hunger."],
  ["disperseTime", "Dispersal walk (s)", 5, 120, 5, false, "With dispersal, how long a new adult walks away from home."],
  ["carcassTime", "Carcass lasts (s)", 10, 300, 10, false, "Seconds before a carcass is gone. Used only when carcasses are on."]
];
var ALL_WORLD = WORLD_FIELDS.concat(ENV_FIELDS);
var SPECIES_FIELDS = [
  ["start", "Starting count", 0, 300, 1, true, "How many start in the world."],
  ["hunger", "Starves after (s)", 10, 300, 5, false, "Seconds from fed to dead of hunger. Hunger rises at a constant rate."],
  ["thirst", "Dies of thirst after (s)", 10, 300, 5, false, "Seconds from drinking to dead of thirst."],
  ["meal", "Plant meal relieves", 0.05, 1, 0.05, false, "Plant eaters: how much hunger one meal removes. 1 is a full meal."],
  ["bite", "Share of a plant per meal", 0.05, 1, 0.05, false, "Plant eaters: how much of the plant one meal eats. 1 strips it; less leaves it to regrow sooner."],
  ["meat", "Food value as prey", 0.05, 1, 0.01, false, "How much hunger this animal removes for a predator that eats it, hunted or as a carcass."],
  ["actAt", "Acts on a need at", 0.05, 0.9, 0.05, false, "Below this level no need is urgent and the creature wanders."],
  ["urge", "Ready to mate after (s)", 10, 300, 5, false, "Seconds for an adult's mating urge to fill. It grows more slowly when the creature is hungry."],
  ["gestation", "Gestation (s)", 5, 120, 5, false, "Seconds from mating to birth."],
  ["litterMin", "Litter, smallest", 1, 6, 1, false, "Fewest young per birth."],
  ["litterMax", "Litter, largest", 1, 8, 1, false, "Most young per birth."],
  ["mature", "Adult at (s)", 5, 300, 5, false, "Age in seconds at which a creature can mate."],
  ["lifespan", "Lifespan (s)", 50, 1500, 10, false, "Average age of death from old age (each creature varies by up to 15%)."],
  ["speed", "Speed (tiles/s)", 0.5, 3, 0.1, false, "Tiles moved per second."],
  ["vision", "Sight (tiles)", 1, 12, 1, false, "How far it sees food, water and predators."],
  ["mateRange", "Mate search (tiles)", 1, 30, 1, false, "How far it notices a willing partner, by sight, smell or calls."],
  ["giveUp", "Gives up a chase after (s)", 1, 30, 1, false, "Predators: seconds of chasing before giving up on the prey."],
  ["territory", "Territory (tiles)", 1, 30, 1, false, "Predators: an adult's mating urge stops growing while a rival of the same sex is this close. Used only when territories are on."]
];
var RULES = [
  ["refuge", "Prey can hide", "Rabbits and mice hide in burrows, deer and boars in browse thickets; a predator can't see an animal in its shelter. Off: no hiding."],
  ["hungryBreedSlower", "Hunger slows breeding", "The mating urge grows more slowly the hungrier the creature is. Off: it grows at the same rate whatever the hunger."],
  ["chaseGiveUp", "Predators give up long chases", "A fox or wolf drops a chase after the time set on its card. Off: it keeps chasing until the prey leaves its sight or hides."],
  ["pondsDry", "Ponds can run dry", "Each drink takes water from the pond, which refills over time, faster in summer and slower in a drought. Off: ponds never run out."],
  ["waterMemory", "Animals remember water", "A thirsty animal with no water in sight walks back to the last water it went to. Off: it only knows the water it can see, and wanders until some comes into sight."],
  ["plantsSpread", "Plants spread from neighbours", "A grazed tile regrows faster when ripe plants grow around it, so bare patches recover from their edges. Off: every tile regrows at the same rate."],
  ["territories", "Predators keep territories", "The mating urge of a fox or wolf stops growing while a same-sex rival is inside its territory, so crowded predators breed more slowly. Off: rivals make no difference."],
  ["seasons", "Seasons", "Plant growth and pond refill rise in summer and fall in winter, by the season swing under Environment. Off: growth is the same all year."],
  ["droughts", "Scheduled droughts", "Droughts start at the time set under Environment and repeat. Off: none, though the Start drought button still works."],
  ["preySwitching", "Predators ignore rare prey", "A fox hunts only prey species that make up a fair share of what it has been seeing lately, so a crashing prey is left alone to recover. A fixed rule here, not a choice the animal makes. Off: it hunts whatever is nearest."],
  ["lonelySearch", "Lonely animals search further", "An adult ready to mate that hasn't found a partner searches further and further, up to three times its normal range. A fixed rule here, not a choice the animal makes. Off: the range never grows."],
  ["fatReserves", "Fat reserves", "Food eaten beyond full is stored as fat, burned before hunger rises again; plant eaters also nibble early when food is right beside them. Off: no reserves."],
  ["dispersal", "Young animals disperse", "On becoming adult, an animal walks away from where it was born for a while before settling. Off: young stay where they were born."],
  ["carcasses", "Dead animals leave carcasses", "An animal that dies of hunger, thirst or age leaves a carcass. Predators that eat that species, and boars, eat it if it is the nearest food. Off: no carrion."]
];
// One-click experiments. Each starts a new world from the default settings with one change (drought acts on the current world).
var EXPERIMENTS = [
  {id: "drought", label: "Start a drought", short: "This world: slow plants, shrinking ponds.", watch: "Plant growth falls to 40% and the ponds start to pale. Watch which animal falls first, and how fat reserves carry the rest through. The drought ends by itself."},
  {id: "territories", label: "Switch off territories", short: "New world: foxes and wolves breed side by side.", change: function(p){ p.rules.territories = 0; },
   watch: "Foxes and wolves now breed wherever they are. Watch their numbers climb until they have eaten too much of their prey, then fall."},
  {id: "nowolves", label: "Remove the wolves", short: "New world: nothing hunts deer or boars.", change: function(p){ p.wolf.on = 0; },
   watch: "Nothing hunts deer or boars any more. Watch them multiply until browse runs short."},
  {id: "nohiding", label: "No hiding places", short: "New world: prey can't shelter from predators.", change: function(p){ p.rules.refuge = 0; },
   watch: "Rabbits, mice, deer and boars can no longer shelter from predators. Watch how fast the prey goes, and what happens to the predators after."},
  {id: "fastgrass", label: "Fast-growing grass", short: "New world: eaten grass is back in 20 s, not 55.", change: function(p){ p.world.plantRegrow = 20; },
   watch: "Grass comes back almost three times as fast, so more rabbits live through each crash. Watch the ponds too: more animals drink from them, and more die of thirst. Deaths, on the large graph, shows it."},
  {id: "slowponds", label: "Slow-filling ponds", short: "New world: ponds take 10 min to fill, not 2.", change: function(p){ p.world.pondRefill = 600; },
   watch: "The ponds lose water faster than it comes back. Watch them turn brown in the first ten minutes, and which animals can’t cope: boars, foxes and wolves usually dwindle first."}
];
var TABS = [["map", "Map"], ["charts", "Charts"], ["settings", "Settings"], ["tests", "Seed tests"]];
var GRAPHS = [["population", "Population"], ["food", "Food and water"], ["deaths", "Deaths"]];
var DURATIONS = [[900, "15 min"], [1800, "30 min"], [3600, "1 hour"], [7200, "2 hours"]];
var SPEEDS = [1, 4, 16, 64];
var ACT_LABEL = {disperse: "Leaving home", carrion: "Going to a carcass", explore: "Wandering", food: "Going for food", water: "Going for water", mate: "Going to a mate",
  flee: "Fleeing", burrow: "Running to shelter", hide: "Hiding in shelter"};

// The marks over the animals, and what each means.
var MARK_TEXT = [["plants", "Eating plants"], ["meat", "Hunting"], ["water", "Drinking"], ["mate", "Finding a mate"], ["alert", "Running from a predator"], ["born", "Born"], ["caught", "Caught"], ["died", "Died"]];

/* ---- Pixel art ----
   The pictures come from art.js as text. Each becomes a small canvas once, and is stamped onto the map from there. */
var ART = window.EcoArt;
// How wide each species is drawn, in tiles; its picture is 26 pixels wide. Young animals are drawn smaller.
// How wide a mark's bubble is, in tiles.
var MARK_SIZE = 1.3;
var WIDTH = {rabbit: 2.2, mouse: 1.9, deer: 2.9, boar: 2.6, fox: 2.7, wolf: 3.1}, YOUNG = 0.72;
// Turns a picture's text rows into canvases, one for each of the pictures that stand side by side.
function picture(def){
  return def.rows[0].split(" ").map(function(first, k){
    var c = document.createElement("canvas"), g = c.getContext("2d");
    c.width = first.length; c.height = def.rows.length;
    def.rows.forEach(function(row, y){
      row.split(" ")[k].split("").forEach(function(ch, x){ if(ch !== "."){ g.fillStyle = def.colors[ch]; g.fillRect(x, y, 1, 1); } });
    });
    return c;
  });
}
function mirrored(c){
  var m = document.createElement("canvas"), g = m.getContext("2d");
  m.width = c.width; m.height = c.height; g.translate(c.width, 0); g.scale(-1, 1); g.drawImage(c, 0, 0);
  return m;
}
// The marks, each in its bubble: 13 by 16 pixels, with the tail at the bottom.
var MARK_ART = {}, MARK_URL = {};
Object.keys(ART.marks).forEach(function(k){
  var c = document.createElement("canvas"), g = c.getContext("2d"), fill = ART.marks[k].bubble || "#fffdf2";
  c.width = 13; c.height = 16;
  var box = function(col, x, y, w, h){ g.fillStyle = col; g.fillRect(x, y, w, h); };
  box("#25202e", 1, 0, 11, 13); box("#25202e", 0, 1, 13, 11); box("#25202e", 5, 13, 3, 1); box("#25202e", 6, 14, 1, 1);
  box(fill, 1, 1, 11, 11); box(fill, 6, 12, 1, 2);
  g.drawImage(picture(ART.marks[k])[0], 2, 2);
  MARK_ART[k] = c; MARK_URL[k] = c.toDataURL();
});
var TILE_ART = {}, TILE_URL = {}, ICON_URL = {}, SPRITES = {}, FACE_URL = {};
Object.keys(ART.tiles).forEach(function(k){ TILE_ART[k] = picture(ART.tiles[k]); TILE_URL[k] = TILE_ART[k][0].toDataURL(); });
Object.keys(ART.icons).forEach(function(k){ ICON_URL[k] = picture(ART.icons[k])[0].toDataURL(); });
SPECIES.forEach(function(sp){
  if(!ART.animals[sp]) return; // a species without a picture is drawn as a dot in its chart colour
  var right = picture(ART.animals[sp]);
  SPRITES[sp] = {right: right, left: right.map(mirrored)};
  FACE_URL[sp] = right[0].toDataURL();
});
function pixelImg(url, w, h){ return '<img class="pg-px" src="' + url + '" width="' + w + '" height="' + h + '" alt="">'; }
var ICONS = {play: "M4 2.5v11l9-5.5z", pause: "M4 2.5h3v11H4zM9 2.5h3v11H9z", step: "M3 2.5v11l7-5.5zM11 2.5h2v11h-2z",
  flask: "M6 1.5h4v1.4h-.7v3.3l3.9 6.3c.5.9 0 2-1.1 2H3.9c-1.1 0-1.6-1.1-1.1-2l3.9-6.3V2.9H6zM7 9.4l-1.3 2.1h4.6L9 9.4z"};
function icon(k){ return '<svg class="pg-ico" viewBox="0 0 16 16" width="16" height="16" aria-hidden="true"><path fill="currentColor" fill-rule="evenodd" d="' + ICONS[k] + '"/></svg>'; }
var LOGO = '<svg viewBox="0 0 16 16" width="32" height="32" shape-rendering="crispEdges" aria-hidden="true"><path fill="#f3b95b" d="M7 6h2v9H7z"/>' +
  '<path fill="#82c572" d="M6 1h4v2h2v2h2v4h-2v2H4V9H2V5h2V3h2z"/><path fill="#418758" d="M10 3h2v2h2v4h-2v2H4V9h5V7h2V5h-1z"/><path fill="#daed8b" d="M6 2h3v2H6v2H4V4h2z"/></svg>';
function dotHtml(sp){ return FACE_URL[sp] ? pixelImg(FACE_URL[sp], 26, 22) : '<span class="pg-dot" style="background:var(--pg-' + sp + ')"></span>'; }

function lsGet(k){ try { return JSON.parse(localStorage.getItem(k) || "null"); } catch(e){ return null; } }
function lsSet(k, v){ try { localStorage.setItem(k, JSON.stringify(v)); } catch(e){} }
function escH(s){ return String(s == null ? "" : s).replace(/[&<>"']/g, function(c){ return {"&":"&amp;","<":"&lt;",">":"&gt;","\"":"&quot;","'":"&#39;"}[c]; }); }
function fmtT(t){
  t = Math.floor(t);
  var h = Math.floor(t/3600), m = Math.floor(t/60) % 60, s = t % 60;
  return (h ? h + ":" + (m < 10 ? "0" : "") : "") + m + ":" + (s < 10 ? "0" : "") + s;
}
// Chart lines need 3:1 contrast against the page (WCAG 1.4.11). Colours that fall short are darkened on a light
// page, or lightened on a dark one, a step at a time until they reach it.
function hexRgb(h){ var m = /^#?([0-9a-f]{6})$/i.exec(h || ""); if(!m) return null; var v = parseInt(m[1], 16); return [v >> 16, (v >> 8) & 255, v & 255]; }
function relLum(c){ var w = [0.2126, 0.7152, 0.0722]; return c.reduce(function(s, v, i){ v /= 255; return s + w[i] * (v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)); }, 0); }
function contrastOf(a, b){ var x = relLum(a), y = relLum(b); return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05); }
function lineColor(col, bg){
  var c = hexRgb(col), b = hexRgb(bg); if(!c || !b) return col;
  var darkBg = relLum(b) < 0.2;
  for(var k = 0; k < 20 && contrastOf(c, b) < 3; k++) c = c.map(function(v){ return Math.round(darkBg ? v + (255 - v) * 0.12 : v * 0.88); });
  return "rgb(" + c.join(",") + ")";
}
var CAUSE_NAME = {hunger: "Hunger", thirst: "Thirst", eaten: "Eaten", age: "Old age"}, CAUSE_DASH = {eaten: [], hunger: [6, 3], thirst: [2, 3], age: [9, 3, 2, 3]};
var PLANT_DASH = {plant: [], shrub: [6, 3], browse: [2, 3]};
function fmtV(v, step){ return step < 1 ? Number(v).toFixed(step < 0.1 ? 2 : 1) : String(Math.round(v)); }
// The smallest, largest and step value of a setting: its slider's, or 0 or 1 for a rule or a species' switch.
function limitsOf(g, k){
  if(g === "rules" || k === "on") return [0, 1, 1];
  if(k === "seed") return [1, 99999, 1];
  var f = (g === "world" ? ALL_WORLD : SPECIES_FIELDS).filter(function(x){ return x[0] === k; })[0];
  return [f[2], f[3], f[4]];
}
// Settings from outside (storage, a preset, a link, pasted text) on top of the defaults. Unknown settings are dropped
// and values are kept within their slider's range, since one such as a map width of 0 would stop the page from starting.
function mergeParams(src){
  var p = clone(DEFAULTS);
  if(src && typeof src === "object") Object.keys(DEFAULTS).forEach(function(g){
    if(src[g] && typeof src[g] === "object") Object.keys(p[g]).forEach(function(k){
      var raw = src[g][k], v = raw === null || raw === "" ? NaN : Number(raw), lim = limitsOf(g, k);
      if(!isFinite(v)) return;
      if(lim[2] >= 1) v = Math.round(v);
      p[g][k] = Math.max(lim[0], Math.min(lim[1], v));
    });
  });
  SPECIES.forEach(function(sp){ p[sp].litterMax = Math.max(p[sp].litterMin, p[sp].litterMax); });
  return p;
}

// The banner's landscapes are image files, next to the page.
var ART_DIR = "media/";

var CSS = [
".pg{--pg-plant:#008a17;--pg-shrub:#ec4647;--pg-browse:#86701c;--pg-rabbit:#ee7fac;--pg-mouse:#6a4ce2;--pg-deer:#f2a600;--pg-boar:#9a3b33;--pg-fox:#f47230;--pg-wolf:#257de0;--pg-eaten:#a3202e;--pg-hunger:#b8860b;--pg-thirst:#1f6fc0;--pg-age:#2f9a7a;--pg-night:0}",
"@media (prefers-color-scheme: dark){:root:not([data-theme=light]) .pg{--pg-plant:#0aac23;--pg-shrub:#eb6263;--pg-browse:#c2a64e;--pg-rabbit:#e0709f;--pg-mouse:#9887ef;--pg-deer:#d28e05;--pg-boar:#a8505a;--pg-fox:#ea6a28;--pg-wolf:#338ced;--pg-eaten:#e0574f;--pg-hunger:#bb9800;--pg-thirst:#3b82d9;--pg-age:#2fa39a;--pg-night:.42}}",
":root[data-theme=dark] .pg{--pg-plant:#0aac23;--pg-shrub:#eb6263;--pg-browse:#c2a64e;--pg-rabbit:#e0709f;--pg-mouse:#9887ef;--pg-deer:#d28e05;--pg-boar:#a8505a;--pg-fox:#ea6a28;--pg-wolf:#338ced;--pg-eaten:#e0574f;--pg-hunger:#bb9800;--pg-thirst:#3b82d9;--pg-age:#2fa39a;--pg-night:.42}",
".pg-wrap{max-width:1320px;margin:0 auto;padding:0 max(3vw,12px)}",
// The bar at the top: title, tabs, experiments.
".pg-top{background:var(--band);color:var(--band-ink);position:relative;z-index:5}.pg-top .pg-wrap{display:flex;align-items:center;gap:8px 20px;min-height:64px;flex-wrap:wrap}",
".pg-top h1{font-size:1.45rem;margin:0;display:flex;align-items:center;gap:10px;white-space:nowrap}",
".pg-tabs{display:flex;gap:4px}.pg-tabs button{appearance:none;font:inherit;font-weight:500;min-height:40px;padding:0 14px;border:0;border-radius:6px;background:none;color:inherit;cursor:pointer;white-space:nowrap}",
".pg-tabs button:hover{background:rgba(255,255,255,.08)}.pg-tabs button[aria-selected=true]{background:rgba(255,255,255,.17);font-weight:600}",
".pg-top button:focus-visible,.pg-top a:focus-visible{outline:2px solid #FFCF66;outline-offset:2px}",
".pg-links{margin-left:auto;display:flex;gap:16px;font-size:.9rem}.pg-links a{text-underline-offset:3px;white-space:nowrap}",
".pg .btn.gold{background:#FFCF66;border-color:#FFCF66;color:#2A2410;font-weight:600;display:inline-flex;align-items:center;gap:8px}.pg .btn.gold:hover{background:#FFDB8A}",
".pg-exps{position:absolute;top:100%;left:0;right:0;background:var(--surface);color:var(--ink);border-bottom:1px solid var(--line);box-shadow:0 12px 24px rgba(0,0,0,.18)}",
".pg-exps .pg-wrap{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(100%,330px),1fr));align-items:stretch;gap:10px;padding-top:14px;padding-bottom:14px}",
".pg-exp{appearance:none;font:inherit;text-align:left;display:grid;grid-template-columns:44px minmax(0,1fr);gap:0 12px;align-items:center;padding:10px 12px;border:1px solid var(--line);border-radius:8px;background:var(--bg);color:var(--ink);cursor:pointer}",
".pg-exp:hover{border-color:var(--accent)}.pg-exp img{grid-row:1/3}.pg-exp b{font-weight:600;align-self:end}.pg-exp small{color:var(--muted);font-size:.84rem;line-height:1.35;align-self:start}",
".pg-expnote{border:1px solid color-mix(in srgb,#E0A52E 55%,var(--line));border-radius:8px;background:color-mix(in srgb,#FFCF66 18%,var(--surface));padding:10px 14px;margin:0 0 12px;font-size:.95rem}.pg-expnote b{display:block;margin-bottom:2px}",
".pg p{max-width:62ch;text-wrap:pretty}.pg .pg-card p{max-width:none}",
".pg input::placeholder{color:var(--muted);opacity:1}",
".pg-vh{position:absolute;width:1px;height:1px;overflow:hidden;clip:rect(0 0 0 0);white-space:nowrap}",
".pg-bar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;padding:12px 0}.pg-run,.pg-ahead{display:flex;gap:8px;align-items:center}",
".pg .btn{appearance:none;font:inherit;font-weight:500;min-height:40px;padding:0 14px;border-radius:6px;border:1px solid var(--line);background:var(--surface);color:var(--ink);cursor:pointer}",
".pg .btn:hover{border-color:var(--muted)}.pg .btn.primary{background:var(--accent);border-color:var(--accent);color:var(--accent-ink)}.pg .btn:focus-visible,.pg select:focus-visible,.pg input:focus-visible,.pg summary:focus-visible{outline:2px solid var(--ink);outline-offset:2px}",
"#pg-play{display:inline-flex;align-items:center;gap:8px;min-width:96px}#pg-step{display:inline-flex;align-items:center;gap:8px}.pg-ico{flex:none}",
".pg select,.pg input[type=number],.pg input[type=text]{font:inherit;font-size:16px;min-height:40px;padding:0 8px;border-radius:6px;border:1px solid var(--line);background:var(--surface);color:var(--ink)}",
".pg-seg{display:inline-flex;border:1px solid var(--line);border-radius:6px;overflow:hidden}.pg-seg button{appearance:none;font:inherit;font-size:.9rem;min-height:38px;min-width:44px;border:0;border-right:1px solid var(--line);background:var(--surface);color:var(--muted);cursor:pointer}.pg-seg button:last-child{border-right:0}.pg-seg button[aria-pressed=true]{background:var(--sunk);color:var(--ink);font-weight:600}",
".pg-clock{font-variant-numeric:tabular-nums;margin-left:auto;white-space:nowrap}.pg-clock b{font-size:1.15rem;margin-left:4px}",
".pg-main{display:grid;grid-template-columns:minmax(0,1fr) 300px;gap:16px;align-items:start}.pg-left{display:grid;grid-template-columns:minmax(0,1fr);gap:12px}",
"[hidden]{display:none!important}",
".pg-card.pg-pops{padding:0;overflow:hidden}.pg-pops header{display:flex;align-items:center;justify-content:space-between;min-height:48px;padding:0 14px}.pg-pops header h2{font-size:1.2rem;margin:0}",
".pg-pop{appearance:none;font:inherit;color:inherit;text-align:left;width:100%;display:grid;grid-template-columns:42px minmax(0,1fr) 62px 52px;gap:0 8px;align-items:center;min-height:50px;padding:4px 14px 4px 10px;border:0;border-top:1px solid var(--line);background:none;cursor:pointer}",
".pg-pop:hover{background:color-mix(in srgb,var(--accent) 7%,transparent)}.pg-pop[aria-pressed=true]{background:color-mix(in srgb,#FFCF66 26%,var(--surface));box-shadow:inset 4px 0 0 #E0A52E}.pg-pop:focus-visible{outline:2px solid var(--ink);outline-offset:-3px}",
".pg-pop .name{display:grid;justify-items:start;gap:1px;font-weight:500;line-height:1.3}.pg-pop .num{text-align:right;line-height:1.2;font-variant-numeric:tabular-nums}.pg-pop .num b{display:block;font-size:1.2rem}",
".pg-pop svg{width:100%;height:24px;display:block}.pg-pops section{border-top:1px solid var(--line);padding:10px 14px}.pg-pops section h3{font-size:.95rem;margin:0 0 6px}",
".pg-pops details{border-top:1px solid var(--line);padding:4px 14px}.pg-pops details[open]{padding-bottom:12px}.pg-pops summary{min-height:36px;display:flex;align-items:center;justify-content:space-between}.pg-pops summary::after{content:'+';color:var(--muted);font-size:1.2rem}.pg-pops details[open] summary::after{content:'–'}",
".pg-tr{font-size:.78rem;color:var(--muted);white-space:nowrap}",
".pg-chip{justify-self:start;font-size:.72rem;font-weight:600;border-radius:999px;padding:0 7px;background:var(--sunk);color:var(--ink)}",
".pg-chip.bad{background:var(--warn);color:#fff}.pg-chip.up{background:var(--accent);color:var(--accent-ink)}",
":root[data-theme=dark] .pg-chip.bad{color:#0F1513}@media (prefers-color-scheme: dark){:root:not([data-theme=light]) .pg-chip.bad{color:#0F1513}}",
".pg-plantbar{display:grid;grid-template-columns:5.5em 1fr 2.6em;gap:6px;align-items:center;font-size:.82rem;margin:2px 0}.pg-plantbar .m{height:8px;background:var(--sunk);border-radius:4px;overflow:hidden}.pg-plantbar .m span{display:block;height:100%;border-radius:4px}.pg-plantbar b{text-align:right;font-weight:500;font-variant-numeric:tabular-nums}",
".pg-legend{display:flex;flex-wrap:wrap;gap:4px 14px;align-items:center;font-size:.82rem;color:var(--muted)}.pg-legend span{display:inline-flex;align-items:center;gap:5px;white-space:nowrap}",
".pg-web svg{width:100%;display:block}",
".pg-env{font-size:.85rem;color:var(--muted);margin:6px 0 0}",
".pg-log{list-style:none;margin:0;padding:0;display:grid;gap:4px;font-size:.86rem}.pg-log li{display:grid;grid-template-columns:3.6em 1fr;gap:6px}.pg-log time{color:var(--muted);font-variant-numeric:tabular-nums}.pg-log .bad{color:var(--warn)}",
"details.pg-card>summary{list-style:none;display:flex;flex-wrap:wrap;align-items:center;gap:2px 8px;cursor:pointer;min-height:32px}details.pg-card>summary::-webkit-details-marker{display:none}",
"details.pg-card>summary h3{margin:0;flex:1 0 auto;white-space:nowrap}details.pg-card>summary::after{content:'+';color:var(--muted);font-size:1.2rem}details.pg-card[open]>summary::after{content:'–'}",
"details.pg-card>summary small{color:var(--muted);font-size:.8rem}",

".pg-card.pg-mapcard{padding:0;overflow:hidden}.pg-map{position:relative;overflow:auto;max-height:78vh;background:#93bb5b;cursor:crosshair;touch-action:manipulation}.pg-map canvas{display:block;max-width:none}",
".pg-maptools{display:flex;flex-wrap:wrap;align-items:center;gap:8px 14px;padding:10px 12px}.pg-maptools .pg-small{margin:0}.pg-maptools label{display:inline-flex;align-items:center;gap:6px}",
".pg-more{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:12px;align-items:start}.pg-more .pg-web svg{max-width:420px;margin:0 auto}",
".pg-kills{grid-column:1/-1}.pg-kills header{display:flex;flex-wrap:wrap;align-items:center;justify-content:space-between;gap:8px;margin:0 0 6px}.pg-kills header h2{font-size:1.05rem;margin:0}",
".pg-killtotals{display:flex;flex-wrap:wrap;gap:4px 24px;font-size:.9rem}.pg-killtotals div{display:flex;flex-wrap:wrap;align-items:center;gap:2px 8px}.pg-killtotals b{font-variant-numeric:tabular-nums}.pg-killtotals span{display:inline-flex;align-items:center;gap:3px;font-variant-numeric:tabular-nums}",
".pg-killbody{margin-top:8px}.pg-killlist{list-style:none;margin:0;padding:0;display:grid;grid-template-columns:repeat(auto-fill,minmax(250px,1fr));gap:4px 12px}",
".pg-killlist button{appearance:none;font:inherit;font-size:.88rem;text-align:left;color:inherit;width:100%;display:flex;align-items:center;gap:8px;min-height:36px;padding:2px 8px;border:1px solid transparent;border-radius:6px;background:none;cursor:pointer}",
".pg-killlist button:hover{border-color:var(--line);background:var(--bg)}.pg-killlist button[aria-pressed=true]{background:color-mix(in srgb,#FFCF66 26%,var(--surface))}.pg-killlist button:focus-visible{outline:2px solid var(--ink);outline-offset:-2px}",
".pg-killlist time{margin-left:auto;color:var(--muted);font-variant-numeric:tabular-nums}.pg-killlist .pg-ico{color:var(--muted);width:12px;height:12px}",
".pg-stage{margin-bottom:8px}.pg-stage canvas{display:block;width:100%;border-radius:6px;background:#93bb5b}.pg-stage .pg-inspbar{margin:8px 0 0}.pg-stage .pg-inspbar span{flex:1 1 12em;font-size:.9rem}",
"@media (min-width:700px){.pg-killbody.on{display:grid;grid-template-columns:minmax(0,1.35fr) minmax(0,1fr);gap:16px;align-items:start}.pg-killbody.on .pg-killlist{grid-template-columns:minmax(0,1fr)}}",
".pg-legend button{appearance:none;font:inherit;font-size:.82rem;display:inline-flex;align-items:center;gap:6px;min-height:32px;padding:0 10px;border:1px solid var(--line);border-radius:999px;background:var(--surface);color:var(--ink);cursor:pointer}",
".pg-legend button[aria-pressed=true]{border-color:var(--ink)}.pg-legend button.off{opacity:.45}#pg-marks{flex-wrap:wrap;gap:2px 12px;padding:3px 12px;border-radius:16px;text-align:left}",
".pg-pond{width:18px;height:14px;display:inline-block;background:linear-gradient(90deg,#5fbabb 50%,#b39a6b 50%)}",
".pg-px{display:inline-block;vertical-align:middle;flex:none;image-rendering:pixelated}",
".pg-side{display:grid;gap:12px}.pg-main.wide{grid-template-columns:minmax(0,1fr)}",
".pg-card{background:var(--surface);border:1px solid var(--line);border-radius:8px;padding:12px 14px}",
".pg-card h3,.pg-card>h2{font-size:1.05rem;margin:0 0 8px}",
".pg-dot{width:10px;height:10px;border-radius:50%;display:inline-block}",
".pg-small{font-size:.85rem;color:var(--muted);margin:6px 0 0}.pg-warn{color:var(--warn)}",
".pg-need{display:grid;grid-template-columns:4.5em 1fr 2.6em;gap:8px;align-items:center;font-size:.88rem;margin:3px 0}.pg-need .m{height:8px;background:var(--sunk);border-radius:4px;overflow:hidden}.pg-need .m span{display:block;height:100%;background:var(--muted);border-radius:4px}.pg-need .m span.hot{background:var(--warn)}.pg-need b{font-weight:500;text-align:right;font-variant-numeric:tabular-nums}",
".pg-why{font-size:.9rem;margin:6px 0 0}",
".pg-progress{display:flex;gap:10px;align-items:center;font-size:.9rem}.pg-progress .m{width:160px;height:6px;background:var(--sunk);border-radius:3px;overflow:hidden}.pg-progress .m span{display:block;height:100%;background:var(--accent)}",
".pg .pg-sec{font-size:1.35rem;margin:4px 0}.pg .pg-sec:not(:first-child){margin-top:20px}",
".pg-card.pg-hero{padding:0;overflow:hidden}.pg-land{min-height:96px;border-radius:8px;overflow:hidden;display:flex;justify-content:space-between;align-items:flex-end;background:#7fb069 center bottom/cover no-repeat;image-rendering:pixelated}",
// The season's picture; without the files the strip stays plain green.
["spring", "summer", "autumn", "winter", "drought"].map(function(k){ return ".pg-land[data-scene=" + k + "]{background-image:url(" + ART_DIR + "landscape-" + k + ".png)}"; }).join(""),
".pg-landtext{align-self:stretch;white-space:nowrap;display:grid;align-content:center;gap:0;padding:6px 90px 6px 18px;color:#F4F4E9;background:linear-gradient(90deg,rgba(11,42,34,.9),rgba(11,42,34,.78) 60%,rgba(11,42,34,0))}.pg-landtext b{font-size:1.5rem;line-height:1.2;font-variant-numeric:tabular-nums}.pg-landtext small{font-size:.85rem;font-variant-numeric:tabular-nums}.pg-landtext span{font-weight:500;font-variant-numeric:tabular-nums}",
".pg-herd{display:flex;align-items:flex-end;gap:6px;padding:0 20px 10px 0}.pg-herd img{image-rendering:pixelated}",
".pg-graphbar{display:flex;flex-wrap:wrap;align-items:center;gap:8px 18px;padding:12px 14px 4px}.pg-graphbar .pg-small{margin:0}.pg-graphbar label{display:inline-flex;align-items:center;gap:6px;min-height:40px}.pg-graphbar input{width:18px;height:18px;margin:0;accent-color:var(--accent)}.pg-graphbar .pg-seg button{padding:0 12px}",
".pg-hero .pg-fig{padding:0 14px}.pg-hero canvas{cursor:crosshair;touch-action:pan-y}.pg-hero canvas:focus-visible{outline:2px solid var(--ink);outline-offset:-2px}",
".pg-moments{display:flex;flex-wrap:wrap;gap:8px;padding:8px 14px 14px}.pg-moments button{appearance:none;font:inherit;font-size:.88rem;color:inherit;text-align:left;display:flex;align-items:center;gap:8px;min-height:44px;padding:4px 12px 4px 8px;border:1px solid var(--line);border-radius:6px;background:var(--bg);cursor:pointer}.pg-moments button:hover{border-color:var(--muted)}.pg-moments button[aria-pressed=true]{background:color-mix(in srgb,#FFCF66 26%,var(--surface));border-color:#E0A52E}.pg-moments button:focus-visible{outline:2px solid var(--ink);outline-offset:2px}",
".pg-moments b{font-weight:600;display:block;line-height:1.25}.pg-moments small{color:var(--muted);font-variant-numeric:tabular-nums}",
// On a phone or a low window the banner is slimmer, so that the map keeps its room.
"@media (max-width:700px),(max-height:760px){.pg-land{min-height:60px;background-position:center 70%}.pg-landtext{padding:4px 60px 4px 14px}.pg-landtext span{font-size:.9rem}.pg-landtext b{font-size:1.2rem}.pg-landtext small{display:none}.pg-herd{padding:0 12px 6px 0}}",
"@media (max-width:520px){.pg-land{position:relative}.pg-landtext{flex:1;padding-right:14px;background:linear-gradient(90deg,rgba(11,42,34,.9),rgba(11,42,34,.78) 70%,rgba(11,42,34,.35))}.pg-herd{position:absolute;right:0;bottom:0;gap:3px}.pg-herd img{zoom:.45}}",
".pg-charts{display:grid;grid-template-columns:minmax(0,1.6fr) minmax(0,1fr);gap:16px;align-items:start}",
"@media (max-width:820px){.pg-charts{grid-template-columns:minmax(0,1fr)}}",
".pg-fig{position:relative}.pg-fig canvas{display:block;width:100%}",
".pg-tip{position:absolute;pointer-events:none;background:var(--surface);border:1px solid var(--line);border-radius:6px;padding:6px 10px;font-size:.85rem;box-shadow:0 4px 14px rgba(0,0,0,.12);white-space:nowrap;font-variant-numeric:tabular-nums;z-index:2}",
".pg-tip i{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:6px}",
".pg-deaths{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:16px}",
".pg-drow{display:grid;grid-template-columns:5em 1fr 3.5em;gap:8px;align-items:center;font-size:.9rem;margin:4px 0}.pg-drow .m{height:10px;background:var(--sunk);border-radius:3px;overflow:hidden}.pg-drow .m span{display:block;height:100%;border-radius:0 4px 4px 0}.pg-drow b{text-align:right;font-weight:500;font-variant-numeric:tabular-nums}",
".pg-params{display:grid;grid-template-columns:repeat(auto-fit,minmax(270px,1fr));gap:16px;align-items:start}",
".pg-field{display:grid;grid-template-columns:minmax(0,1fr) 3.6em;gap:0 8px;align-items:center;margin:6px 0}",
".pg-field label{font-size:.88rem}.pg-field label small{color:var(--muted)}.pg-field output{text-align:right;font-variant-numeric:tabular-nums;font-size:.9rem}",
".pg-field input[type=range]{grid-column:1/-1;width:100%;accent-color:var(--accent);height:24px;margin:0}",
".pg-field.changed label{font-weight:600}",
".pg-presets{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:4px 0 12px}",
".pg textarea{width:100%;min-height:120px;font:13px/1.45 ui-monospace,Menlo,Consolas,monospace;border:1px solid var(--line);border-radius:6px;background:var(--surface);color:var(--ink);padding:8px}",
".pg details summary{cursor:pointer;font-weight:500;min-height:32px}",
".pg-rule{display:grid;grid-template-columns:22px minmax(0,1fr);gap:2px 10px;margin:10px 0;align-items:start;align-content:start}",
".pg-rule input{width:20px;height:20px;margin:2px 0 0;accent-color:var(--accent)}.pg-rule label{font-size:.92rem;font-weight:500}.pg-rule small{grid-column:2;color:var(--muted);font-size:.84rem;line-height:1.4}",
".pg-rule.changed label{font-weight:700}",
".pg-tests{display:grid;grid-template-columns:minmax(0,1fr);gap:16px}",".pg-tests .pg-card{min-width:0}",
".pg-tests .pg-card{padding:16px}",
".pg-ctl{display:flex;flex-wrap:wrap;gap:10px 12px;align-items:end;margin:4px 0 12px}",
".pg-ctl label{display:grid;gap:3px;font-size:.84rem;color:var(--muted)}",
".pg-ctl input[type=number]{width:7.5em}",
".pg-head{font-size:1.15rem;font-weight:600;margin:6px 0 2px;font-variant-numeric:tabular-nums}",
".pg-head .big{font-size:1.6rem}",
".pg-stale{font-size:.85rem;color:var(--warn);margin:4px 0}",
".pg-scroll{overflow-x:auto}",
".pg-table{border-collapse:collapse;width:100%;font-size:.9rem;font-variant-numeric:tabular-nums;margin-top:8px}",
".pg-table th{font-weight:500;color:var(--muted);text-align:left;border-bottom:1px solid var(--line);padding:6px 8px;white-space:nowrap}",
".pg-table td{border-bottom:1px solid var(--line);padding:5px 8px;white-space:nowrap}",
".pg-table .n{text-align:right}.pg-table tr.bad td:nth-child(2){color:var(--warn)}",
".pg-table .btn{min-height:32px;padding:0 10px;font-size:.85rem}",
".pg-table tr.pg-story td{white-space:normal;font-size:.84rem;color:var(--muted);padding-top:0;max-width:60ch}",
".pg-table tr.bad:has(+ tr.pg-story) td{border-bottom:0}",
".pg-swfig{position:relative;margin-top:8px}.pg-swfig canvas{display:block;width:100%}",
// While reading charts or changing settings, the populations stay in view beside them.
"@media (min-width:861px) and (min-height:640px){.pg-main:not(.onmap) .pg-side{position:sticky;top:12px}}",
// On narrow screens everything is one column, in this order: banner, map, inspector, populations, large graph, the rest.
"@media (max-width:860px){.pg-main{display:flex;flex-direction:column;align-items:stretch}.pg-main.onmap .pg-left,.pg-main.onmap .pg-side{display:contents}.pg-insp{order:1}.pg-pops{order:2}.pg-main.onmap .pg-hero,.pg-more{order:3}}",
"@media (max-width:1100px){.pg-links{display:none}#pg-expopen{margin-left:auto}}",
"@media (max-width:880px){.pg-top .pg-wrap{padding-top:8px;padding-bottom:6px;justify-content:space-between}.pg-top h1{font-size:1.15rem;flex:1 1 0;white-space:normal;line-height:1.05}.pg-top h1 svg{width:26px;height:26px;flex:none}.pg-tabs{order:3;width:100%}.pg-tabs button{flex:1;padding:0 4px;font-size:.92rem}}",
"@media (max-width:760px){.pg-more{grid-template-columns:minmax(0,1fr)}}",
"@media (max-width:520px){.pg-bar{padding:8px 0}.pg-clock{margin-left:0;font-size:.9rem}.pg-clock b{font-size:1rem}#pg-step span{display:none}#pg-play{min-width:0}.pg-run{width:100%}.pg-run .pg-seg{flex:1}.pg-run .pg-seg button{flex:1;min-width:38px}}",
".pg-desc{display:none;grid-column:1/-1;font-size:.8rem;color:var(--muted);line-height:1.4;margin:2px 0 0}.pg-params.explain .pg-desc{display:block}",
".pg-explain{display:inline-flex;align-items:center;gap:8px;font-size:.9rem;min-height:32px;cursor:pointer}.pg-explain input{width:18px;height:18px;margin:0;accent-color:var(--accent)}",
".pg-params details.pg-rules{grid-column:1/-1}.pg-rulelist{display:grid;grid-template-columns:repeat(auto-fill,minmax(260px,1fr));gap:0 28px}",
"details.pg-card>summary small.pg-chg{color:var(--warn);font-weight:600}",
".pg-pending{font-size:.85rem;font-weight:600;color:var(--warn)}",
".pg-deaths h3 .pg-small{font-family:system-ui,-apple-system,\"Segoe UI\",Roboto,sans-serif;font-weight:400;font-variant-numeric:tabular-nums}",
".pg .btn.sm{min-height:32px;padding:0 10px;font-size:.85rem}",
".pg-inspbar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:0 0 10px}",
".pg-add input[type=number]{width:5em}",
".pg-notebtns{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-top:8px}.pg-notebtns .pg-small{margin:0}",
".pg-seg button:focus-visible{outline:2px solid var(--ink);outline-offset:-3px}.pg-legend button:focus-visible{outline:2px solid var(--ink);outline-offset:2px}"
].join("\n");

// Builds the whole playground inside root, its title bar included. opts.autoplay starts it running; opts.links are
// [text, address] pairs shown in the bar.
function mount(root, opts){
  opts = opts || {};
  if(root.__pg) return root.__pg;
  if(!document.getElementById("pg-css")){
    var st = document.createElement("style"); st.id = "pg-css"; st.textContent = CSS; document.head.appendChild(st);
  }
  var params = mergeParams(lsGet(LS_PARAMS));
  var presets = lsGet(LS_PRESETS); if(!presets || typeof presets !== "object") presets = {};
  var sim = createSim(params);
  var playing = !!opts.autoplay, speed = 4, acc = 0, lastFrame = 0, ff = null, selected = null, hoverIdx = -1, dirtyCharts = true;

  root.innerHTML =
    '<div class="pg">' +
      '<header class="pg-top"><div class="pg-wrap"><h1>' + LOGO + 'Ecosystem playground</h1>' +
        '<div class="pg-tabs" role="tablist" aria-label="Views">' + TABS.map(function(t, k){ return '<button role="tab" id="pg-tab-' + t[0] + '" data-tab="' + t[0] + '" aria-controls="pg-view-' + t[0] + '" aria-selected="' + !k + '" tabindex="' + (k ? -1 : 0) + '">' + t[1] + '</button>'; }).join("") + '</div>' +
        '<nav class="pg-links">' + (opts.links || []).map(function(l){ return '<a href="' + escH(l[1]) + '">' + escH(l[0]) + '</a>'; }).join("") + '</nav>' +
        '<button class="btn gold" id="pg-expopen" aria-expanded="false" aria-controls="pg-exps">' + icon("flask") + 'Experiments</button></div>' +
        '<div class="pg-exps" id="pg-exps" hidden><div class="pg-wrap">' + EXPERIMENTS.map(function(x){ return '<button class="pg-exp" data-exp="' + x.id + '">' + pixelImg(ICON_URL[x.id], 44, 44) + '<b>' + escH(x.label) + '</b><small>' + escH(x.short) + '</small></button>'; }).join("") + '</div></div>' +
      '</header>' +
      '<div class="pg-wrap">' +
      '<div class="pg-bar">' +
        '<div class="pg-run"><button class="btn primary" id="pg-play"></button>' +
        '<button class="btn" id="pg-step" title="Advance one second" aria-label="Step">' + icon("step") + '<span>Step</span></button>' +
        '<span class="pg-seg" role="group" aria-label="Speed">' + SPEEDS.map(function(s){ return '<button data-speed="' + s + '" aria-pressed="' + (s === speed) + '">' + s + '×</button>'; }).join("") + '</span></div>' +
        '<div class="pg-ahead"><button class="btn" id="pg-ff" title="Run ahead without drawing every step">Fast-forward</button>' +
        '<select id="pg-ffsel" aria-label="Fast-forward length"><option value="600">10 min</option><option value="1800" selected>30 min</option><option value="3600">1 hour</option><option value="7200">2 hours</option></select>' +
        '<button class="btn" id="pg-reset" title="Start a new world with the current settings">New world</button></div>' +
        '<span class="pg-pending" id="pg-pending" hidden></span>' +
        '<span class="pg-clock" id="pg-clock" title="Simulated time" hidden></span>' +
      '</div>' +
      '<div class="pg-expnote" id="pg-expnote" hidden></div>' +
      '<div class="pg-vh" id="pg-announce" role="status" aria-live="polite"></div>' +
      '<div class="pg-main onmap" id="pg-main"><div class="pg-left">' +
      // The banner and the large graph belong to both Map and Charts: each tab hides what it doesn't use.
      '<div class="pg-land" id="pg-land"><div class="pg-landtext"><span id="pg-landwhen"></span><b id="pg-landcount"></b><small id="pg-landmore"></small></div><div class="pg-herd" id="pg-herd"></div></div>' +
      '<div role="tabpanel" id="pg-view-map" aria-labelledby="pg-tab-map" class="pg-card pg-mapcard">' +
        '<div class="pg-map" id="pg-mapwrap"><canvas id="pg-map" role="img" aria-label="Map of the simulated world. Click a creature to inspect it, or use Pick a creature in the Inspector."></canvas><div class="pg-tip" id="pg-maptip" hidden></div></div>' +
        '<div class="pg-maptools"><span class="pg-seg" role="group" aria-label="Map zoom">' +
          [1, 2, 3].map(function(z){ return '<button data-zoom="' + z + '" aria-pressed="' + (z === 1) + '" aria-label="Zoom ' + z + '×">' + z + '×</button>'; }).join("") + '</span>' +
          '<label class="pg-small">Deaths, last 10 min <select id="pg-overlay"><option value="">Hidden</option><option value="all">All</option>' +
          '<option value="eaten">By predators</option><option value="starve">By hunger or thirst</option></select></label>' +
          '<div class="pg-legend" id="pg-legend"></div><div class="pg-legend"><button id="pg-marks" aria-pressed="true" title="Show or hide the marks over the animals. They show at 1× and 4× speed; faster than that they would only flicker.">' + MARK_TEXT.map(function(m){ return '<span>' + pixelImg(MARK_URL[m[0]], 20, 24) + m[1] + '</span>'; }).join("") + '</button></div></div>' +
      '</div>' +
      '<div class="pg-card pg-hero" id="pg-hero">' +
        '<div class="pg-graphbar"><span class="pg-seg" role="group" aria-label="What the graph shows">' + GRAPHS.map(function(g, k){ return '<button data-graph="' + g[0] + '" aria-pressed="' + !k + '">' + g[1] + '</button>'; }).join("") + '</span>' +
          '<label class="pg-small">Time <select id="pg-range"><option value="0">Whole run</option><option value="900">Last 15 min</option><option value="300">Last 5 min</option><option value="120">Last 2 min</option></select></label>' +
          '<label class="pg-small" id="pg-sharelab" title="Draws every species from 0 to its own highest number, so that foxes and wolves can be compared with rabbits and mice"><input type="checkbox" id="pg-share"> As % of each species’ own peak</label></div>' +
        '<div class="pg-fig"><canvas id="pg-big" tabindex="0" role="img"></canvas><div class="pg-tip" id="pg-bigtip" hidden></div></div>' +
        '<div class="pg-moments" id="pg-moments" role="group" aria-label="Key moments"></div>' +
      '</div>' +
      '<div class="pg-more" id="pg-more">' +
        '<div class="pg-card"><h2>What just happened</h2><ul class="pg-log" id="pg-log"><li><time></time><span class="pg-small">Nothing yet.</span></li></ul></div>' +
        '<div class="pg-card pg-web"><h2>Who eats whom</h2><div id="pg-web"></div><p class="pg-env" id="pg-env"></p></div>' +
        '<div class="pg-card pg-kills" id="pg-kills"><header><h2>Kill record</h2><button class="btn sm" id="pg-nextkill" title="Run this world ahead until a predator catches something, then pause and show it">Run to the next kill</button></header>' +
          '<div class="pg-killtotals" id="pg-killtotals"></div><p class="pg-small" id="pg-killmsg"></p>' +
          '<div class="pg-killbody"><div class="pg-stage" id="pg-stage" hidden><canvas id="pg-replay" role="img" aria-label="Slow-motion replay of the chosen kill"></canvas>' +
            '<div class="pg-inspbar"><span id="pg-replaytext"></span><button class="btn sm" id="pg-again">Play again</button><button class="btn sm" id="pg-stageclose">Close</button></div></div>' +
          '<ul class="pg-killlist" id="pg-killlist"></ul></div></div>' +
      '</div>' +
      '<div role="tabpanel" id="pg-view-charts" aria-labelledby="pg-tab-charts" hidden>' +
      '<h2 class="pg-sec">Each species on its own scale</h2>' +
      '<p class="pg-small">The plant panel shows each plant kind as the share of its tiles that are ripe; each animal panel has its own scale; shaded spans are droughts. The phase plot traces predators against their prey: a loop is a cycle, a spiral inwards is settling, and touching an axis is an extinction.</p>' +
      '<div class="pg-charts">' +
        '<div class="pg-fig" id="pg-tsfig"><canvas id="pg-ts" role="img" aria-label="Populations over time: ripe plants, then one panel per species, each with its own scale"></canvas><div class="pg-tip" id="pg-tip" hidden></div></div>' +
        '<div class="pg-fig" id="pg-phfig"><canvas id="pg-ph" role="img" aria-label="Phase plot of all predators against all prey"></canvas></div>' +
      '</div>' +
      '<h2 class="pg-sec">Causes of death</h2>' +
      '<div class="pg-deaths" id="pg-deaths"></div>' +
      '</div><div role="tabpanel" id="pg-view-settings" aria-labelledby="pg-tab-settings" hidden>' +
      '<h2 class="pg-sec">Settings</h2>' +
      '<p class="pg-small">Most settings apply at once. Those marked <em>new world</em> apply when you press New world. Settings and presets are kept in this browser only.</p>' +
      '<p class="pg-presets" style="margin-bottom:4px"><label class="pg-explain"><input type="checkbox" id="pg-explain"> Show what each setting means</label><span class="pg-pending" id="pg-pending2" hidden></span></p>' +
      '<div class="pg-presets">' +
        '<select id="pg-presel" aria-label="Saved presets"></select>' +
        '<button class="btn" id="pg-load">Load</button>' +
        '<button class="btn" id="pg-del">Delete</button>' +
        '<input type="text" id="pg-name" placeholder="Preset name" aria-label="Preset name" maxlength="40">' +
        '<button class="btn" id="pg-save">Save as preset</button>' +
        '<button class="btn" id="pg-defaults">Back to defaults</button>' +
        '<button class="btn" id="pg-link" title="Copy a link that opens the playground with these settings">Copy link to these settings</button>' +
      '</div>' +
      '<div class="pg-params" id="pg-params"></div>' +
      '<details style="margin-top:14px"><summary>Settings as JSON or a setup code (copy into a note, send to someone, or paste either to load)</summary>' +
        '<textarea id="pg-json" spellcheck="false" aria-label="Settings as JSON"></textarea>' +
        '<div class="pg-presets"><button class="btn" id="pg-copy">Copy JSON</button><button class="btn" id="pg-code">Copy setup code</button><button class="btn" id="pg-apply">Load pasted JSON or code</button><span class="pg-small" id="pg-jsonmsg" role="status"></span></div>' +
        '<p class="pg-small">A setup code is the settings that differ from the defaults, packed into one line. Paste it here to load it. Copy link to these settings, above, puts the same code in a link.</p>' +
      '</details>' +
      '</div><div role="tabpanel" id="pg-view-tests" aria-labelledby="pg-tab-tests" hidden>' +
      '<h2 class="pg-sec">Test across seeds</h2>' +
      '<p class="pg-small">One run says little: the same settings can cycle on one seed and collapse on another. These run the current settings on many seeds in the background, without drawing, and stop a run early once a species dies out.</p>' +
      '<div class="pg-tests">' +
        '<div class="pg-card"><h3>Batch run</h3>' +
          '<div class="pg-ctl">' +
            '<label>Seeds<select id="pg-bseeds"><option>8</option><option selected>12</option><option>20</option><option>40</option></select></label>' +
            '<label>Each run lasts<select id="pg-bdur">' + DURATIONS.map(function(d){ return '<option value="' + d[0] + '"' + (d[0] === 1800 ? ' selected' : '') + '>' + d[1] + '</option>'; }).join("") + '</select></label>' +
            '<label>Compare with<select id="pg-bcmp"></select></label>' +
            '<button class="btn primary" id="pg-brun">Run batch</button>' +
          '</div>' +
          '<div id="pg-bprog"></div><div id="pg-bout"><p class="pg-small">Runs the current settings on seeds 1 to N and reports how often every species is still alive at the end. Cycle lengths need runs of an hour or more.</p></div>' +
        '</div>' +
        '<div class="pg-card"><h3>Sweep one setting</h3>' +
          '<div class="pg-ctl">' +
            '<label>Setting<select id="pg-swparam"></select></label>' +
            '<label>From<input type="number" id="pg-swfrom" step="any"></label>' +
            '<label>To<input type="number" id="pg-swto" step="any"></label>' +
            '<label>Values<select id="pg-swn"><option>5</option><option selected>7</option><option>9</option></select></label>' +
            '<label>Seeds per value<select id="pg-swseeds"><option>4</option><option selected>6</option><option>10</option></select></label>' +
            '<label>Each run lasts<select id="pg-swdur">' + DURATIONS.map(function(d){ return '<option value="' + d[0] + '"' + (d[0] === 1800 ? ' selected' : '') + '>' + d[1] + '</option>'; }).join("") + '</select></label>' +
            '<button class="btn primary" id="pg-swrun">Run sweep</button>' +
          '</div>' +
          '<div id="pg-swprog"></div><div id="pg-swout"><p class="pg-small">Changes one setting across a range, keeps everything else as it is, and runs every value on the same seeds so the values are compared fairly.</p></div>' +
        '</div>' +
      '</div>' +
      '</div></div>' + // the tab's content, then the left column
      '<div class="pg-side" id="pg-side">' +
        '<div class="pg-card pg-pops"><header><h2>Populations</h2><button class="btn sm" id="pg-showall" data-focus="" hidden>Show all</button></header>' +
          '<div id="pg-pops"></div>' +
          '<section><h3>Ripe plants</h3><div id="pg-plants"></div></section>' +
          '<details><summary>Add animals</summary><div class="pg-inspbar pg-add"><select id="pg-addsp" aria-label="Species to add"></select><input type="number" id="pg-addn" aria-label="How many to add" min="1" max="20" step="1" value="5"><button class="btn sm" id="pg-add">Add</button></div><p class="pg-small">Puts animals into this world on random land, set up like the ones it started with (any age, partly hungry and thirsty). The population cap still applies, and a species that died out comes back.</p></details>' +
        '</div>' +
        '<div class="pg-card pg-insp" id="pg-inspcard"><h2>Inspector</h2><div class="pg-inspbar"><button class="btn sm" id="pg-pick" title="Select a creature (of the picked-out species if there is one); press again for the next">Pick a creature</button><button class="btn sm" id="pg-follow" aria-pressed="false" title="Keep this animal in the middle of the map" hidden>Follow</button><button class="btn sm" id="pg-unpick" hidden>Clear</button></div><div id="pg-insp"><p class="pg-small">Click a creature on the map, or press Pick a creature: the map zooms in and follows it, and its needs and reasons appear here.</p></div></div>' +
      '</div></div></div>' + // the side column, the two columns, the page width
    '</div>';

  var $ = function(id){ return root.querySelector("#" + id); };
  var mapC = $("pg-map"), tsC = $("pg-ts"), phC = $("pg-ph");

  function setPlaying(on){ playing = on; $("pg-play").innerHTML = icon(on ? "pause" : "play") + (on ? "Pause" : "Play"); }

  /* ---- Tabs ---- */
  var tab = "map";
  function showsGraph(){ return tab === "map" || tab === "charts"; }
  function showTab(id){
    if(tab === id) return;
    tab = id;
    TABS.forEach(function(t){
      var b = $("pg-tab-" + t[0]), on = t[0] === id;
      b.setAttribute("aria-selected", on); b.tabIndex = on ? 0 : -1; $("pg-view-" + t[0]).hidden = !on;
    });
    $("pg-more").hidden = $("pg-inspcard").hidden = id !== "map";
    // The banner says the season and the time, so the clock beside the buttons shows only without it.
    $("pg-land").hidden = $("pg-hero").hidden = !showsGraph();
    $("pg-clock").hidden = showsGraph();
    $("pg-side").hidden = id === "tests";
    $("pg-main").className = "pg-main" + (id === "map" ? " onmap" : id === "tests" ? " wide" : "");
    // Drawings take their size from the page, so the ones in this tab are made now that they have one.
    if(id === "map") sizeMap();
    drawAll(); drawSweep();
  }
  function openExperiments(on){ $("pg-exps").hidden = !on; $("pg-expopen").setAttribute("aria-expanded", on); }

  /* ---- Settings form ---- */
  function fieldHtml(group, f, sp){
    var v = params[group][f[0]];
    var id = "pg-f-" + group + "-" + f[0];
    var changed = v !== DEFAULTS[group][f[0]];
    return '<div class="pg-field' + (changed ? ' changed' : '') + '" title="' + escH(f[6]) + '">' +
      '<label for="' + id + '">' + escH(f[1]) + (f[5] ? ' <small>new world</small>' : '') + '</label>' +
      '<output for="' + id + '" id="' + id + '-o">' + fmtV(v, f[4]) + '</output>' +
      '<input type="range" id="' + id + '" data-g="' + group + '" data-k="' + f[0] + '" min="' + f[2] + '" max="' + f[3] + '" step="' + f[4] + '" value="' + v + '" aria-describedby="' + id + '-d">' +
      '<small class="pg-desc" id="' + id + '-d">' + escH(f[6]) + '</small>' +
    '</div>';
  }
  // Each collapsed card says how many of its settings differ from the defaults.
  function updateChangedCounts(){
    root.querySelectorAll("#pg-params details").forEach(function(d){
      var tag = d.querySelector("summary small.pg-chg"); if(!tag) return;
      var n = d.querySelectorAll(".pg-field.changed, .pg-rule.changed").length;
      tag.textContent = n ? n + " changed" : ""; tag.hidden = !n;
    });
    var rulesOn = root.querySelector("#pg-params .pg-rules summary small");
    if(rulesOn) rulesOn.textContent = RULES.filter(function(r){ return params.rules[r[0]]; }).length + " of " + RULES.length + " on";
  }
  // Settings that only take effect in a new world, and differ from the world that is running.
  function updatePending(){
    var n = 0;
    ALL_WORLD.forEach(function(f){ if(f[5] && params.world[f[0]] !== sim.p.world[f[0]]) n++; });
    if(params.world.seed !== sim.p.world.seed) n++;
    SPECIES.forEach(function(sp){
      if(params[sp].on !== sim.p[sp].on) n++;
      SPECIES_FIELDS.forEach(function(f){ if(f[5] && f[0] in params[sp] && params[sp][f[0]] !== sim.p[sp][f[0]]) n++; });
    });
    var text = n === 1 ? "1 change waits for a new world" : n + " changes wait for a new world";
    ["pg-pending", "pg-pending2"].forEach(function(id){ var el = $(id); if(el){ el.textContent = text; el.hidden = !n; } });
  }
  function renderParams(){
    var html = '<details class="pg-card"><summary><h3>World</h3><small>map, plants, cap</small><small class="pg-chg" hidden></small></summary>' + WORLD_FIELDS.map(function(f){ return fieldHtml("world", f); }).join("") +
      '<div class="pg-field' + (params.world.seed !== DEFAULTS.world.seed ? ' changed' : '') + '"><label for="pg-seed">Seed <small>new world</small></label><span></span>' +
      '<input type="number" id="pg-seed" style="grid-column:1/-1" min="1" max="99999" step="1" value="' + params.world.seed + '"></div></details>';

    SPECIES.forEach(function(sp){
      var d = DEF[sp];
      var onId = "pg-on-" + sp;
      html += '<details class="pg-card"><summary>' + dotHtml(sp) + '<h3>' + d.name + '</h3><small>' + (params[sp].on ? '' : 'not in this world') + '</small><small class="pg-chg" hidden></small></summary>' +
        '<div class="pg-rule' + (params[sp].on !== DEFAULTS[sp].on ? ' changed' : '') + '" style="margin:4px 0 8px"><input type="checkbox" id="' + onId + '" data-on="' + sp + '"' + (params[sp].on ? ' checked' : '') + '>' +
        '<label for="' + onId + '"><span class="pg-vh">' + d.name + ': </span>In this world <small style="color:var(--muted);font-weight:400">new world</small></label></div>' +
        '<p class="pg-small" style="margin:0 0 4px">Eats ' + d.diet.map(function(f){ return DEF[f] ? DEF[f].name.toLowerCase() : f; }).join(", ") + (d.scavenges ? ' and carcasses' : '') +
        (d.predators.length ? '; hunted by ' + d.predators.map(function(f){ return DEF[f].name.toLowerCase(); }).join(" and ") : '') +
        (d.shelter ? '; hides in ' + (d.shelter === "burrows" ? "burrows" : d.shelter + " thickets") : '') + (d.prefers ? '; prefers ' + DEF[d.diet[0]].name.toLowerCase() : '') + '.</p>' +
        SPECIES_FIELDS.filter(function(f){ return f[0] in params[sp]; }).map(function(f){ return fieldHtml(sp, f); }).join("") + '</details>';
    });
    html += '<details class="pg-card"><summary><h3>Environment</h3><small>seasons, droughts, water</small><small class="pg-chg" hidden></small></summary>' + ENV_FIELDS.map(function(f){ return fieldHtml("world", f); }).join("") + '</details>';
    html += '<details class="pg-card pg-rules" open><summary><h3>Rules</h3><small>' + RULES.filter(function(r){ return params.rules[r[0]]; }).length + ' of ' + RULES.length + ' on</small></summary><p class="pg-small" style="margin:0">All on by default. Switch one off to see what it does; the numbers behind them are under Environment and on each species.</p>' +
      '<div class="pg-rulelist">' + RULES.map(function(r){
        var id = "pg-r-" + r[0];
        return '<div class="pg-rule' + (params.rules[r[0]] !== DEFAULTS.rules[r[0]] ? ' changed' : '') + '"><input type="checkbox" id="' + id + '" data-rule="' + r[0] + '"' + (params.rules[r[0]] ? ' checked' : '') + ' aria-describedby="' + id + '-d">' +
          '<label for="' + id + '">' + escH(r[1]) + '</label><small id="' + id + '-d">' + escH(r[2]) + '</small></div>';
      }).join("") + '</div></details>';
    var openNow = {};
    root.querySelectorAll("#pg-params details").forEach(function(d, k){ openNow[k] = d.open; });
    $("pg-params").innerHTML = html;
    root.querySelectorAll("#pg-params details").forEach(function(d, k){ if(k in openNow) d.open = openNow[k]; });
    $("pg-json").value = JSON.stringify(params, null, 2);
    updateChangedCounts(); updatePending(); updateStale();
  }
  // Settings that differ from the defaults, as one line of base64 behind a versioned "eco1:" prefix. Bump the
  // version when parameters are renamed or change meaning, so old codes are refused instead of misread.
  function setupCode(p){
    var diff = {};
    Object.keys(DEFAULTS).forEach(function(g){ Object.keys(DEFAULTS[g]).forEach(function(k){
      if(p[g][k] !== DEFAULTS[g][k]){ (diff[g] = diff[g] || {})[k] = p[g][k]; }
    }); });
    return CODE_PREFIX + btoa(unescape(encodeURIComponent(JSON.stringify(diff))));
  }
  function renderPresets(){
    setTimeout(renderCompareOptions, 0);
    var names = Object.keys(presets).sort();
    $("pg-presel").innerHTML = names.length ? names.map(function(n){ return '<option>' + escH(n) + '</option>'; }).join("") : '<option value="">No saved presets</option>';
    $("pg-load").disabled = $("pg-del").disabled = !names.length;
  }
  function setParams(p, restart){
    params = mergeParams(p); lsSet(LS_PARAMS, params);
    renderParams();
    if(restart) newWorld(); else applyLive();
  }
  // After a change made by hand: the settings are the user's own again, and are saved.
  function settingsEdited(){
    ownSettings = true;
    lsSet(LS_PARAMS, params); $("pg-json").value = JSON.stringify(params, null, 2);
    updateStale();
  }
  // Actions that replace all the settings keep the user's own, so the note above the controls can offer them back.
  // Settings that an experiment, the defaults or a watched seed put there are not the user's own, so several of those
  // in a row still lead back to what the user had. A preset, a link or a pasted setup is the user's own choice.
  var undoParams = null, ownSettings = true;
  function replaceParams(p, title, text, expId, isOwn){
    if(ownSettings) undoParams = clone(params);
    setParams(p, true);
    ownSettings = !!isOwn;
    showNote(title, text, expId);
  }
  function showNote(title, text, expId){
    var note = $("pg-expnote"), btns = [];
    if(undoParams && JSON.stringify(undoParams) !== JSON.stringify(params)) btns.push('<button class="btn sm" id="pg-restore">Restore my settings</button>');
    if(expId) btns.push('<button class="btn sm" id="pg-explink" data-link-exp="' + escH(expId) + '" title="Copy a link that opens this experiment">Copy link</button>');
    btns.push('<button class="btn sm" id="pg-noteclose">Close</button>');
    note.innerHTML = '<b>' + escH(title) + '</b>' + escH(text || "") + '<div class="pg-notebtns">' + btns.join("") + '<span class="pg-small pg-linkmsg" role="status"></span></div>';
    note.hidden = false;
    announce(title + (text ? " " + text : ""));
  }
  // A setup code ("eco1:" + base64 JSON) or plain JSON, back to settings. mergeParams keeps only known numeric settings.
  function parseSetup(txt){
    txt = String(txt || "").trim();
    if(/^eco\d*:/.test(txt) && txt.indexOf(CODE_PREFIX) !== 0 && txt.indexOf("eco:") !== 0) throw new Error("version");
    var body = txt.indexOf(CODE_PREFIX) === 0 ? txt.slice(CODE_PREFIX.length) : txt.indexOf("eco:") === 0 ? txt.slice(4) : null;
    return body !== null ? JSON.parse(decodeURIComponent(escape(atob(body)))) : JSON.parse(txt);
  }
  // Links carry a setup (#setup=<code>) or an experiment (#exp=<id>) in the part after #, which never reaches a server.
  function linkFor(hash){ return location.href.split("#")[0] + "#" + hash; }
  function copyText(text, okMsg){
    var msg = $("pg-jsonmsg"), note = $("pg-expnote");
    var show = function(t){ msg.textContent = t; if(!note.hidden){ var s = note.querySelector(".pg-linkmsg"); if(s) s.textContent = t; } announce(t); };
    try { navigator.clipboard.writeText(text).then(function(){ show(okMsg); }, function(){ window.prompt("Copy this link:", text); }); }
    catch(err){ window.prompt("Copy this link:", text); }
  }
  function openFromLink(){
    var h = (location.hash || "").slice(1), m;
    if(!h) return;
    // A link cut in the middle of a %3D can't be decoded. It stays as it is, and is reported below as unreadable.
    try { h = decodeURIComponent(h); } catch(err){}
    if((m = /^exp=([a-z]+)$/.exec(h)) && EXPERIMENTS.some(function(x){ return x.id === m[1]; })) runExperiment(m[1], true);
    else if((m = /^setup=(.+)$/.exec(h))){
      try { replaceParams(parseSetup(m[1]), "Settings from the link you opened, in a new world", "", null, true); }
      catch(err){ showNote("The link's settings could not be read", err && err.message === "version" ? "They are from a different version of the playground." : "Check that the whole link was copied."); }
    }
    // The link has done its job; reloading the page shouldn't apply it again over later changes.
    if(history.replaceState) history.replaceState(null, "", location.pathname + location.search);
  }
  // Screen readers hear short status messages through one polite live region.
  function announce(text){ var el = $("pg-announce"); el.textContent = ""; setTimeout(function(){ el.textContent = text; }, 60); }
  function applyLive(){
    // Live settings go straight into the running simulation.
    ALL_WORLD.forEach(function(f){ if(!f[5]) sim.p.world[f[0]] = params.world[f[0]]; });
    SPECIES.forEach(function(sp){ SPECIES_FIELDS.forEach(function(f){ if(!f[5] && f[0] in params[sp]) sim.p[sp][f[0]] = params[sp][f[0]]; }); });
    RULES.forEach(function(r){ sim.p.rules[r[0]] = params.rules[r[0]]; });
  }
  function newWorld(){
    cancelFF(); stopSearch(""); closeReplay(); past = [];
    bigHover = -1; pin = null;
    following = false; if(zoomBefore !== null){ setZoom(zoomBefore); zoomBefore = null; }
    sim = createSim(params); selected = null; acc = 0; dirtyCharts = true;
    events = []; lastState = {}; tileCount = {}; renderPops(); renderLegend(); renderAddOptions(); updatePending();
    sizeMap(); drawAll();
  }

  // One step of the simulation. Before it, everyone's place is noted, and the last few seconds are kept: when a predator
  // catches something, both their paths are read from there for the replay. Most catches are not long chases, so noting
  // only the hunts under way would leave little to show.
  var past = [], PAST = 16;
  function advance(){
    var now = new Int32Array(sim.agents.length * 3), n = 0;
    sim.agents.forEach(function(a){ if(a.alive){ now[n++] = a.id; now[n++] = a.x; now[n++] = a.y; } });
    past.push(now); if(past.length > PAST) past.shift();
    var last = sim.killLog[sim.killLog.length - 1];
    step(sim);
    for(var i = sim.killLog.length - 1; i >= 0 && sim.killLog[i] !== last; i--){
      var k = sim.killLog[i];
      k.path = past.map(function(p){
        var by = null, prey = null;
        for(var j = 0; j < p.length; j += 3){ if(p[j] === k.byId) by = j; else if(p[j] === k.id) prey = j; }
        return by !== null && prey !== null ? [p[by + 1], p[by + 2], p[prey + 1], p[prey + 2]] : null;
      }).filter(Boolean).concat([[k.byX, k.byY, k.x, k.y]]);
    }
  }

  /* ---- Fast-forward ---- */
  function cancelFF(){ if(ff){ ff = null; $("pg-ff").textContent = "Fast-forward"; } }
  function startFF(){
    if(ff){ cancelFF(); return; }
    stopSearch("");
    var len = +$("pg-ffsel").value;
    ff = {from: sim.t, to: sim.t + len};
    $("pg-ff").textContent = "Stop";
  }
  function runFF(){
    var t0 = performance.now();
    while(sim.t < ff.to && performance.now() - t0 < 14) advance();
    var done = sim.t >= ff.to;
    var pct = Math.min(100, (sim.t - ff.from) / (ff.to - ff.from) * 100);
    $("pg-ff").textContent = "Stop at " + Math.round(pct) + "%";
    dirtyCharts = true;
    if(done) cancelFF();
  }

  /* ---- Map ---- */
  var tile = 8;
  var zoom = 1, focusSp = null, showPlants = true;
  function sizeMap(){
    var wrap = $("pg-mapwrap");
    // The whole map at 1×. Zoomed in, a window onto it as tall as that, so the page below doesn't jump (taller on a phone).
    wrap.style.maxHeight = zoom > 1 ? "min(78vh, " + Math.max(420, Math.round((wrap.clientWidth || 600) / sim.W * sim.H)) + "px)" : "none";
    tile = Math.max(3, (wrap.clientWidth || 600) / sim.W) * zoom;
    mapC.style.width = (sim.W * tile) + "px";
    var dpr = window.devicePixelRatio || 1;
    mapC.width = Math.round(sim.W * tile * dpr); mapC.height = Math.round(sim.H * tile * dpr);
    mapC.style.height = (sim.H * tile) + "px";
    mapC.getContext("2d").setTransform(dpr, 0, 0, dpr, 0, 0);
    moveCamera(0);
  }

  // The camera: picking an animal zooms in and keeps it in the middle. Scrolling the map by hand stops the following, and
  // Clear goes back to the zoom from before.
  var following = false, zoomBefore = null, cam = null, camSet = null;
  function setZoom(z){
    if(z === zoom) return;
    // The middle of the view stays the middle.
    var wrap = $("pg-mapwrap"), mx = (wrap.scrollLeft + wrap.clientWidth / 2) / tile, my = (wrap.scrollTop + wrap.clientHeight / 2) / tile;
    zoom = z; root.querySelectorAll("[data-zoom]").forEach(function(x){ x.setAttribute("aria-pressed", +x.dataset.zoom === z); });
    sizeMap();
    cam = {x: mx, y: my}; scrollMap(cam.x, cam.y);
  }
  function scrollMap(x, y){
    var wrap = $("pg-mapwrap");
    wrap.scrollLeft = x * tile - wrap.clientWidth / 2; wrap.scrollTop = y * tile - wrap.clientHeight / 2;
    camSet = [wrap.scrollLeft, wrap.scrollTop];
  }
  function moveCamera(dt){
    if(!following || !selected || !selected.alive || !cam) return;
    var s = shown.get(selected.id) || selected, k = stillMotion.matches || !dt ? 1 : 1 - Math.exp(-dt * 5);
    cam.x += (s.x + 0.5 - cam.x) * k; cam.y += (s.y + 0.5 - cam.y) * k;
    scrollMap(cam.x, cam.y);
  }
  function follow(on){
    following = on && !!selected;
    if(!following) return;
    if(zoom < 2){ zoomBefore = zoom; setZoom(2); }
    var wrap = $("pg-mapwrap");
    cam = {x: (wrap.scrollLeft + wrap.clientWidth / 2) / tile, y: (wrap.scrollTop + wrap.clientHeight / 2) / tile};
    if(!playing) moveCamera(0); // a paused map isn't redrawn, so the camera goes there at once
  }
  function select(a){
    selected = a;
    if(a) follow(true);
    else { following = false; if(zoomBefore !== null){ setZoom(zoomBefore); zoomBefore = null; } }
    drawAll();
  }
  $("pg-mapwrap").addEventListener("scroll", function(){
    var wrap = $("pg-mapwrap");
    if(following && camSet && Math.abs(wrap.scrollLeft - camSet[0]) + Math.abs(wrap.scrollTop - camSet[1]) > 3){ following = false; renderInspector(); }
  });
  function colors(){
    var cs = getComputedStyle(root.firstChild);
    var g = function(n){ return cs.getPropertyValue(n).trim(); };
    var out = {plant: g("--pg-plant"), shrub: g("--pg-shrub"), browse: g("--pg-browse"), night: +g("--pg-night") || 0,
      water: g("--water"), ink: g("--ink"), muted: g("--muted"), line: g("--line"), surface: g("--surface"), sunk: g("--sunk"), warn: g("--warn")};
    SPECIES.forEach(function(sp){ out[sp] = g("--pg-" + sp) || g("--muted"); });
    var bg = g("--bg"); out.lines = {};
    CAUSES.forEach(function(c){ out[c] = g("--pg-" + c); });
    SPECIES.concat(["plant", "shrub", "browse"]).forEach(function(k){ out.lines[k] = lineColor(out[k], bg); });
    return out;
  }
  // The ground is painted once at 16 pixels a tile, and after that only the tiles that changed: a plant eaten or grown,
  // a pond a little lower, the plants shown or hidden.
  var ground = null, groundLook = [], groundSim = null;
  function paintGround(){
    var W = sim.W, H = sim.H, i, look;
    if(groundSim !== sim){
      ground = document.createElement("canvas"); ground.width = W * 16; ground.height = H * 16;
      groundLook = []; groundSim = sim;
    }
    var g = ground.getContext("2d");
    for(i = 0; i < W * H; i++){
      if(sim.water[i]){
        // Eight steps from full to empty, when ponds can run dry.
        var pond = sim.ponds[sim.pondOf[i]];
        look = 10 + (sim.p.rules.pondsDry ? Math.ceil(8 * Math.max(0, Math.min(1, pond.level / (pond.tiles * sim.p.world.pondWater)))) : 8);
      }
      else look = !sim.fertile[i] || !showPlants ? 0 : sim.plant[i] >= 1 ? 3 : sim.plant[i] >= 0.5 ? 2 : 1;
      if(groundLook[i] !== look){ groundLook[i] = look; paintTile(g, i, i % W, (i / W) | 0, look); }
    }
  }
  function mix(a, b, t){ var p = hexRgb(a), q = hexRgb(b); return "rgb(" + p.map(function(v, k){ return Math.round(v + (q[k] - v) * t); }).join(",") + ")"; }
  function paintTile(g, i, x, y, look){
    var W = sim.W, px = x * 16, py = y * 16, kind = sim.fertile[i];
    // A fixed number per tile, so the specks don't move when a tile is painted again.
    var r = ((i * 7919 + 3659) * 1723) % 997;
    var box = function(dx, dy, w, h, col){ g.fillStyle = col; g.fillRect(px + dx, py + dy, w, h); };
    if(sim.water[i]){
      var dry = 1 - (look - 10) / 8, mud = "#b39a6b";
      box(0, 0, 16, 16, mix(r % 4 ? "#5fbabb" : "#68c4c0", mud, dry));
      // Banks where the pond meets land: shaded at the top and left, light at the bottom and right.
      if(y === 0 || !sim.water[i - W]) box(0, 0, 16, 4, mix("#378d91", "#8a7350", dry));
      if(x === 0 || !sim.water[i - 1]) box(0, 0, 3, 16, mix("#378d91", "#8a7350", dry));
      if(y === sim.H - 1 || !sim.water[i + W]) box(0, 13, 16, 3, mix("#a0e3cf", "#cdb888", dry));
      if(x === W - 1 || !sim.water[i + 1]) box(13, 0, 3, 16, mix("#a0e3cf", "#cdb888", dry));
      if(r % 3 === 0 && dry < 1) box(4, 8, 7, 2, mix("#b4efdc", mud, dry));
      return;
    }
    var hill = Math.sin(x * 0.32 + Math.cos(y * 0.4)) + Math.sin(y * 0.45 + x * 0.14) + r / 1800;
    box(0, 0, 16, 16, sim.shore[i] ? "#c3c974" : hill > 1.3 ? "#a6c76a" : hill > 0 ? "#9dc363" : hill > -0.7 ? "#93bb5b" : "#88b35e");
    if(r % 3) box(r % 12, r % 13, 3, 2, r % 2 ? "#b9d778" : "#85ad52");
    // Grass just eaten leaves a bare patch; ripe grass stands in tufts.
    if(kind === 1 && look === 1) box(3, 6, 10, 6, "#b3b765");
    else if(kind === 1 && look > 1) g.drawImage(TILE_ART.grass[3 - look], px, py);
    else if(kind > 1 && look) g.drawImage(TILE_ART[kind === 2 ? "shrub" : "browse"][3 - look], px, py);
    if(sim.burrow[i]) g.drawImage(TILE_ART.burrow[0], px, py);
  }

  // Where each animal is drawn. The simulation moves animals a whole tile at a time; on the map they walk there.
  var shown = new Map(), shownSim = null, moving = false;
  var stillMotion = window.matchMedia ? window.matchMedia("(prefers-reduced-motion: reduce)") : {matches: false};
  function settle(dt){
    if(shownSim !== sim){ shown = new Map(); shownSim = sim; }
    // The faster the world runs, the sooner they arrive; with reduced motion they are there at once.
    var k = stillMotion.matches || ff ? 1 : 1 - Math.exp(-dt * 5 * (playing ? speed : 2));
    moving = false;
    sim.agents.forEach(function(a){
      if(!a.alive){ shown.delete(a.id); return; }
      var s = shown.get(a.id);
      if(!s){ shown.set(a.id, {x: a.x, y: a.y, left: a.id % 2 === 1, walk: false}); if(a.age > 0 && a.age < 2 && marksOn()) addMoment("born", a.x, a.y); return; }
      var dx = a.x - s.x, dy = a.y - s.y, far = Math.abs(dx) + Math.abs(dy);
      if(Math.abs(dx) > 0.3) s.left = dx < 0;
      s.walk = far > 0.08 && k < 1;
      if(!s.walk){ s.x = a.x; s.y = a.y; } else { s.x += dx * k; s.y += dy * k; moving = true; }
    });
  }
  // Standing, one of two steps while walking, or head down while eating or drinking.
  function pose(a, s){ return a.busy > 0 ? 3 : s.walk ? 1 + ((performance.now() / 160 + a.id) & 1) : 0; }
  function drawAnimal(ctx, a, s, t, C, scale){
    var w = (WIDTH[a.sp] || 1.6) * t * scale * (a.age < sim.p[a.sp].mature ? YOUNG : 1), h = w * 22 / 26;
    var cx = (s.x + 0.5) * t, foot = (s.y + 0.5) * t + h * 0.4, art = SPRITES[a.sp];
    if(!art){ ctx.fillStyle = C[a.sp]; ctx.beginPath(); ctx.arc(cx, foot - w / 2, w / 3, 0, Math.PI*2); ctx.fill(); return; }
    ctx.fillStyle = "rgba(25,46,48,.35)";
    ctx.fillRect(Math.round(cx - w * 0.32), Math.round(foot - w * 0.04), Math.round(w * 0.64), Math.max(1, Math.round(w * 0.07)));
    ctx.drawImage(art[s.left ? "left" : "right"][pose(a, s)], Math.round(cx - w / 2), Math.round(foot - h * 20 / 22), Math.round(w), Math.round(h));
  }

  // Marks over the animals say what each is doing, for someone who sees the map for the first time. Births and deaths get a
  // mark too, which rises and fades. At more than 4× they would only flicker, so they are left out.
  var showMarks = true, marks = new Map(), moments = [], momentsAt = 0, marksSim = null, markBoxes = [];
  function marksOn(){ return showMarks && !ff && search === null && (!playing || speed <= 4); }
  function markOf(a){
    var hunter = !DEF[a.sp].plants;
    if(a.busy > 0) return a.busyKind === "drink" ? "water" : hunter ? "meat" : "plants";
    return a.act === "flee" || a.act === "burrow" ? "alert" : a.act === "water" ? "water" : a.act === "mate" ? "mate" : a.act === "carrion" ? "meat" : a.act === "food" ? (hunter ? "meat" : "plants") : null;
  }
  function addMoment(kind, x, y){ moments.push({kind: kind, x: x, y: y, at: performance.now()}); }
  // Deaths since the last picture. Births are noted where the map first draws an animal (see settle).
  function watchDeaths(){
    if(marksSim !== sim){ marksSim = sim; momentsAt = sim.t; moments = []; marks.clear(); }
    if(marksOn()) for(var i = sim.deathLog.length - 1; i >= 0 && sim.deathLog[i].t >= momentsAt; i--) addMoment(sim.deathLog[i].cause === "eaten" ? "caught" : "died", sim.deathLog[i].x, sim.deathLog[i].y);
    momentsAt = sim.t;
  }
  function drawMarks(ctx, t, scale, herd, sel){
    watchDeaths();
    if(!marksOn()){ marks.clear(); moments = []; return; }
    var now = performance.now(), dpr = window.devicePixelRatio || 1, wrap = $("pg-mapwrap"), list = [];
    // Whole screen pixels for every pixel of the mark, so that it stays sharp.
    var k = Math.max(1, Math.round(t * MARK_SIZE * dpr / 13)) / dpr, w = 13 * k, h = 16 * k;
    var x0 = wrap.scrollLeft - w, x1 = wrap.scrollLeft + wrap.clientWidth, y0 = wrap.scrollTop - h, y1 = wrap.scrollTop + wrap.clientHeight + h;
    moments = moments.filter(function(m){ return now - m.at < 1400; });
    moments.forEach(function(m){ var age = (now - m.at) / 1400; list.push({kind: m.kind, mix: 0, x: (m.x + 0.5) * t, y: (m.y + 0.2 - (stillMotion.matches ? 0 : age)) * t, rank: 3, fade: age > 0.6 ? (1 - age) / 0.4 : 1}); });
    var hunted = new Set();
    herd.forEach(function(a){ if(!DEF[a.sp].plants && a.act === "food" && a.busy <= 0) hunted.add(a.tid); });
    herd.forEach(function(a){
      var kind = markOf(a), m = marks.get(a.id);
      if(kind && a !== sel && focusSp && a.sp !== focusSp) kind = null;
      // A mark stays for at least half a second, or a short drink at 4× couldn't be seen.
      if(kind && (!m || m.kind !== kind)) marks.set(a.id, m = {kind: kind, since: now, drawn: false});
      else if(!kind && m && now - m.since > 500){ marks.delete(a.id); m = null; }
      if(!m) return;
      var s = shown.get(a.id), size = (WIDTH[a.sp] || 1.6) * t * scale * (a.age < sim.p[a.sp].mature ? YOUNG : 1);
      list.push({kind: m.kind, mark: m, mix: a.id * 7919 % 997, x: (s.x + 0.5) * t, y: (s.y + 0.5) * t - size * 0.34, fade: 1,
        rank: a === sel ? 9 : hunted.has(a.id) ? 6 : (m.kind === "meat" ? 5 : m.kind === "mate" || (m.kind === "water" ? a.thirst : a.hunger) > 0.75 ? 2 : 1) + (m.drawn ? 1.5 : 0)});
    });
    // The most important marks are drawn first: the picked animal, hunts, births and deaths, then mates and animals close to
    // dying. One that would cover another is left out, and so is everything past the first 60, so a crowd stays readable.
    // A mark that was there keeps its place, so they don't flicker. Equals go in a fixed mixed order, spread over the map.
    list.sort(function(a, b){ return b.rank - a.rank || a.mix - b.mix; });
    markBoxes = [];
    ctx.imageSmoothingEnabled = false;
    list.forEach(function(l){
      var x = Math.round((l.x - w / 2) * dpr) / dpr, y = Math.round((l.y - h) * dpr) / dpr;
      var free = markBoxes.length < 60 && x > x0 && x < x1 && y > y0 && y < y1 && !markBoxes.some(function(b){ return Math.abs(b[0] - x) < w * 0.85 && Math.abs(b[1] - y) < h * 0.8; });
      if(l.mark) l.mark.drawn = free;
      if(!free) return;
      markBoxes.push([x, y]); ctx.globalAlpha = l.fade; ctx.drawImage(MARK_ART[l.kind], x, y, w, h);
    });
    ctx.globalAlpha = 1;
  }
  // A dashed line from each hunter to the animal it is after.
  function drawHunts(ctx, t, herd){
    if(!marksOn()) return;
    ctx.strokeStyle = "#a3202e"; ctx.lineWidth = 2; ctx.setLineDash([4, 3]); ctx.globalAlpha = 0.9; ctx.beginPath();
    herd.forEach(function(a){
      if(DEF[a.sp].plants || a.act !== "food" || a.busy > 0 || (focusSp && a.sp !== focusSp)) return;
      var p = shown.get(a.tid), s = shown.get(a.id); if(!p) return;
      ctx.moveTo((s.x + 0.5) * t, (s.y + 0.6) * t); ctx.lineTo((p.x + 0.5) * t, (p.y + 0.6) * t);
    });
    ctx.stroke(); ctx.setLineDash([]); ctx.globalAlpha = 1;
  }

  // A small credit in the map's corner, drawn into the canvas so screenshots and recordings keep it.
  var CREDIT_LONG = "EcoSim playground · keryen.github.io/Ecosystem-Sim", CREDIT_SHORT = "EcoSim playground";
  function drawCredit(ctx, C, w, h){
    var fs = w < 520 ? 10 : 11;
    ctx.font = "600 " + fs + "px " + getComputedStyle(root).fontFamily;
    var text = CREDIT_LONG, tw = ctx.measureText(text).width;
    if(tw > w * 0.6){ text = CREDIT_SHORT; tw = ctx.measureText(text).width; }
    var pad = 4, x = w - tw - pad*2 - 6, y = h - fs - pad*2 - 6;
    ctx.globalAlpha = 0.72; ctx.fillStyle = C.surface; ctx.fillRect(x, y, tw + pad*2, fs + pad*2);
    ctx.globalAlpha = 0.85; ctx.fillStyle = C.ink; ctx.textAlign = "left"; ctx.textBaseline = "top";
    ctx.fillText(text, x + pad, y + pad + 0.5);
    ctx.globalAlpha = 1;
  }

  // The map is drawn in layers: the ground with its plants, carcasses, the overlay, then the animals from back to front.
  function drawMap(C){
    var ctx = mapC.getContext("2d"), W = sim.W, H = sim.H, t = tile;
    paintGround();
    // Sharp pixels when the picture is enlarged; smoothed when it is shrunk, where dropping pixels would leave gaps.
    ctx.imageSmoothingEnabled = t * (window.devicePixelRatio || 1) < 16;
    ctx.drawImage(ground, 0, 0, W*t, H*t);
    sim.carcasses.forEach(function(c){ ctx.drawImage(TILE_ART.carcass[0], c.x*t, c.y*t, t, t); });
    ctx.imageSmoothingEnabled = false;
    // The dark theme turns the light down; picking out a species fades the ground a little.
    if(C.night){ ctx.fillStyle = "rgba(8,20,34," + C.night + ")"; ctx.fillRect(0, 0, W*t, H*t); }
    if(focusSp !== null){ ctx.fillStyle = C.night ? "rgba(8,20,34,.3)" : "rgba(238,243,181,.45)"; ctx.fillRect(0, 0, W*t, H*t); }
    var sel = selected && selected.alive ? selected : null;
    var mark = C.night ? "#FFE9A8" : "#16352B";
    if(sel && sel.act !== "explore" && sel.act !== "hide" && sel.tx >= 0){
      var from = shown.get(sel.id) || sel;
      ctx.strokeStyle = mark; ctx.globalAlpha = 0.8; ctx.setLineDash([4, 4]); ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(from.x*t + t/2, from.y*t + t/2); ctx.lineTo(sel.tx*t + t/2, sel.ty*t + t/2); ctx.stroke();
      ctx.setLineDash([]); ctx.globalAlpha = 1;
    }
    // Overlay: where animals died in the last 10 minutes, counted in 3x3-tile blocks (a focused species only).
    var ov = $("pg-overlay") ? $("pg-overlay").value : "";
    if(ov){
      var B = 3, bw = Math.ceil(W / B), bh = Math.ceil(H / B), grid = new Array(bw * bh).fill(0), mx = 0;
      sim.deathLog.forEach(function(d){
        if(d.t < sim.t - 600 || (focusSp && d.sp !== focusSp)) return;
        if(ov === "eaten" && d.cause !== "eaten") return;
        if(ov === "starve" && d.cause !== "hunger" && d.cause !== "thirst") return;
        var k = ((d.y / B) | 0) * bw + ((d.x / B) | 0); grid[k]++; if(grid[k] > mx) mx = grid[k];
      });
      ctx.fillStyle = "#a3202e";
      for(var gk = 0; gk < grid.length; gk++) if(grid[gk] >= mx * 0.2){
        ctx.globalAlpha = 0.7 * Math.pow(grid[gk] / mx, 1.5);
        ctx.fillRect((gk % bw) * B * t, ((gk / bw) | 0) * B * t, B * t, B * t);
      }
      ctx.globalAlpha = 1;
    }
    // The animals further down the map stand in front; a picked-out species goes on top of the rest, and the followed
    // animal on top of all. Past about 300 animals they are drawn smaller, so a boom doesn't hide the ground.
    var herd = sim.agents.filter(function(a){ return a.alive && shown.has(a.id); });
    var rank = function(a){ return shown.get(a.id).y + (a.sp === focusSp ? H : 0) + (a === sel ? 2 * H : 0); };
    var scale = Math.max(0.75, Math.min(1, Math.sqrt(300 / Math.max(1, herd.length))));
    herd.sort(function(a, b){ return rank(a) - rank(b); });
    drawHunts(ctx, t, herd);
    herd.forEach(function(a){
      var s = shown.get(a.id);
      if(a === sel){
        // A gold ring on the ground under the followed animal.
        var rx = (WIDTH[a.sp] || 1.6) * t * scale * 0.55, cy = (s.y + 0.5) * t + rx * 0.5;
        ctx.globalAlpha = 1;
        [["#25202e", 5], ["#FFCF66", 2.5]].forEach(function(p){ ctx.strokeStyle = p[0]; ctx.lineWidth = p[1]; ctx.beginPath(); ctx.ellipse((s.x + 0.5) * t, cy, rx, rx * 0.45, 0, 0, Math.PI*2); ctx.stroke(); });
      }
      ctx.globalAlpha = focusSp !== null && a.sp !== focusSp && a !== sel ? 0.16 : ov && a !== sel ? 0.45 : a.act === "hide" ? 0.6 : 1; // the deaths show through the animals
      drawAnimal(ctx, a, s, t, C, scale);
    });
    ctx.globalAlpha = 1;
    drawMarks(ctx, t, scale, herd, sel);
    drawCredit(ctx, C, W*t, H*t);
  }
  function creatureAt(e, reach){
    var r = mapC.getBoundingClientRect();
    var x = (e.clientX - r.left) / tile - 0.5, y = (e.clientY - r.top) / tile - 0.5, best = null, bd = reach * reach;
    sim.agents.forEach(function(a){
      if(!a.alive || (focusSp && a.sp !== focusSp)) return;
      var s = shown.get(a.id) || a, d = (s.x-x)*(s.x-x) + (s.y-y)*(s.y-y);
      if(d < bd){ bd = d; best = a; }
    });
    return best;
  }
  mapC.addEventListener("pointermove", function(e){
    var a = creatureAt(e, 0.9), tip = $("pg-maptip");
    if(!a){ tip.hidden = true; return; }
    var s = sim.p[a.sp], state = a.busy > 0 ? (a.busyKind === "eat" ? "Eating" : "Drinking") : (ACT_LABEL[a.act] || a.act);
    tip.innerHTML = dotHtml(a.sp) + ' <b>' + DEF[a.sp].one + '</b> · ' + (a.female ? "female" : "male") + (a.age < s.mature ? ", young" : "") +
      '<br>' + escH(state) + '<br><span style="color:var(--muted)">Hunger ' + a.hunger.toFixed(2) + ' · thirst ' + a.thirst.toFixed(2) + '</span>';
    tip.hidden = false;
    var wrap = $("pg-mapwrap"), wr = wrap.getBoundingClientRect();
    var px = e.clientX - wr.left + wrap.scrollLeft + 14, py = e.clientY - wr.top + wrap.scrollTop + 14;
    if(px + tip.offsetWidth > wrap.scrollLeft + wrap.clientWidth) px -= tip.offsetWidth + 28;
    if(py + tip.offsetHeight > wrap.scrollTop + wrap.clientHeight) py -= tip.offsetHeight + 28;
    tip.style.left = px + "px"; tip.style.top = py + "px";
  });
  mapC.addEventListener("pointerleave", function(){ $("pg-maptip").hidden = true; });
  // Click picks the same creature hover describes, with a little more reach for small or moving targets.
  mapC.addEventListener("click", function(e){ select(creatureAt(e, 1.5)); });
  // Keyboard route to the inspector: steps through living creatures (of the picked-out species, if any) by id.
  function pickNext(){
    var pool = sim.agents.filter(function(a){ return a.alive && (!focusSp || a.sp === focusSp); }).sort(function(p, q){ return p.id - q.id; });
    if(!pool.length){ announce("No creatures to pick."); return; }
    var cur = selected && selected.alive ? selected.id : -1;
    select(pool.filter(function(a){ return a.id > cur; })[0] || pool[0]);
    announce(DEF[selected.sp].one + " #" + selected.id + " selected.");
  }

  /* ---- Side panel ---- */
  // Status of a species from its recent history: the chip text, and whether it needs attention.
  function statusOf(sp){
    var h = sim.hist, n = h.t.length, now = n ? h[sp][n-1] : 0;
    if(!present(sp)) return {label: "Not in world", cls: "", now: 0, trend: null};
    if(sim.extinct[sp] !== null) return {label: "Gone at " + fmtT(sim.extinct[sp]), cls: "bad", now: 0, trend: null};
    var k = n - 1; while(k > 0 && h.t[k] > sim.t - 120) k--;
    var before = n ? h[sp][k] : now, trend = before > 0 ? (now - before) / before : 0;
    // At risk: only a handful left, or under a quarter of the most there have been this run.
    var peak = Math.max.apply(null, h[sp].concat([0]));
    if(now <= 4 || now < peak * 0.25) return {label: "At risk", cls: "bad", now: now, trend: trend};
    if(trend <= -0.5) return {label: "Crashing", cls: "bad", now: now, trend: trend};
    if(trend <= -0.15) return {label: "Falling", cls: "", now: now, trend: trend};
    if(trend >= 0.5) return {label: "Booming", cls: "up", now: now, trend: trend};
    if(trend >= 0.15) return {label: "Rising", cls: "up", now: now, trend: trend};
    return {label: "Steady", cls: "", now: now, trend: trend};
  }
  function present(sp){ return sim.p[sp].on !== 0 && sim.p[sp].start > 0; }
  function spark(sp){
    var h = sim.hist, n = h.t.length, from = n - 1;
    while(from > 0 && h.t[from] > sim.t - 600) from--;
    var pts = h[sp].slice(from), mx = Math.max.apply(null, pts.concat([1]));
    if(pts.length < 2) return '<svg viewBox="0 0 100 24" preserveAspectRatio="none"></svg>';
    var d = pts.map(function(v, i){ return (i / (pts.length - 1) * 100).toFixed(1) + "," + (22 - v / mx * 20).toFixed(1); }).join(" ");
    return '<svg viewBox="0 0 100 24" preserveAspectRatio="none" aria-hidden="true"><polyline points="' + d + '" fill="none" stroke="var(--pg-' + sp + ')" stroke-width="2" vector-effect="non-scaling-stroke" stroke-linejoin="round"/></svg>';
  }
  var PLANT_INFO = [["plants", "Grass", "plant", 1], ["shrubs", "Shrubs", "shrub", 2], ["browse", "Browse", "browse", 3]];
  function plantTiles(kind){ var n = 0; for(var i = 0; i < sim.fertile.length; i++) if(sim.fertile[i] === kind) n++; return n || 1; }
  var tileCount = {};
  // The rows are built once per world and then only their contents change: replacing a button five times a second would
  // lose clicks and the keyboard focus.
  function renderPops(){
    if(focusSp && !present(focusSp)) focusSp = null;
    $("pg-pops").innerHTML = SPECIES.filter(present).map(function(sp){
      return '<button class="pg-pop" data-focus="' + sp + '" title="Pick out the ' + DEF[sp].name.toLowerCase() + ' on the map and the graph">' + (FACE_URL[sp] ? pixelImg(FACE_URL[sp], 39, 33) : dotHtml(sp)) +
        '<span class="name">' + DEF[sp].name + '<span class="pg-chip"></span></span><span class="line"></span><span class="num"><b></b><span class="pg-tr" title="Change over the last 2 simulated minutes; steady means within 15%"></span></span></button>';
    }).join("");
    markFocus();
  }
  function markFocus(){
    root.querySelectorAll(".pg-pop").forEach(function(b){ b.setAttribute("aria-pressed", b.dataset.focus === focusSp); });
    $("pg-showall").hidden = !focusSp;
  }
  function setFocusSp(sp){
    var before = focusSp;
    focusSp = sp && focusSp !== sp ? sp : null;
    var hadAll = document.activeElement === $("pg-showall");
    markFocus(); dirtyCharts = true; drawMap(colors());
    // Show all hides itself, so the keyboard focus goes back to the species it released.
    if(hadAll && before) root.querySelector('.pg-pop[data-focus="' + before + '"]').focus();
  }
  function renderGlance(){
    root.querySelectorAll(".pg-pop").forEach(function(b){
      var sp = b.dataset.focus, st = statusOf(sp), tr = st.trend, chip = b.querySelector(".pg-chip");
      // Arrows only where the status says rising or falling (15% or more); smaller changes are shown as a plain number.
      var pc = tr === null ? 0 : Math.round(tr * 100);
      b.querySelector("b").textContent = st.now;
      b.querySelector(".pg-tr").textContent = tr === null || sim.hist.t.length < 2 ? "" : tr >= 0.15 ? "▲ " + pc + "%" : tr <= -0.15 ? "▼ " + -pc + "%" : (pc > 0 ? "+" : pc < 0 ? "−" : "±") + Math.abs(pc) + "%";
      chip.textContent = st.label; chip.className = "pg-chip " + st.cls;
      b.querySelector(".line").innerHTML = spark(sp);
    });
  }
  // Food web: predators on top, plant eaters in the middle, plants at the bottom; arrows point from eater to food.
  function renderWeb(c){
    var preds = SPECIES.filter(function(sp){ return !DEF[sp].plants; }), herbs = SPECIES.filter(function(sp){ return DEF[sp].plants; });
    var W = 260, H = 196, rows = [[preds, 30], [herbs, 98], [PLANT_INFO.map(function(p){ return p[0]; }), 166]], pos = {};
    rows.forEach(function(r){ r[0].forEach(function(id, k){ pos[id] = [W * (k + 0.5) / r[0].length, r[1]]; }); });
    var kindKey = {grass: "plants", shrubs: "shrubs", browse: "browse"};
    var edges = "";
    SPECIES.forEach(function(sp){
      if(!present(sp)) return;
      DEF[sp].diet.forEach(function(f){
        var to = DEF[f] ? f : kindKey[f]; if(!pos[to] || (DEF[f] && !present(f))) return;
        var a = pos[sp], b = pos[to];
        // Arrows to an animal stop above its name label; arrows to a plant stop at its square.
        edges += '<line x1="' + a[0].toFixed(1) + '" y1="' + (a[1] + 15) + '" x2="' + b[0].toFixed(1) + '" y2="' + (b[1] - (DEF[f] ? 31 : 14)) + '" stroke="var(--muted)" stroke-opacity=".7" stroke-width="1.4" marker-end="url(#pg-arrow)"/>';
      });
    });
    var nodes = "";
    SPECIES.forEach(function(sp){
      if(!present(sp)) return;
      var p = pos[sp], st = statusOf(sp);
      nodes += (st.cls === "bad" ? '<circle cx="' + p[0].toFixed(1) + '" cy="' + p[1] + '" r="19" fill="none" stroke="var(--warn)" stroke-width="2.5"/>' : '') +
        (FACE_URL[sp] ? '<image href="' + FACE_URL[sp] + '" x="' + (p[0] - 16).toFixed(1) + '" y="' + (p[1] - 15) + '" width="32" height="27" style="image-rendering:pixelated"/>'
                      : '<circle cx="' + p[0].toFixed(1) + '" cy="' + p[1] + '" r="13" fill="var(--pg-' + sp + ')"/>') +
        '<text x="' + p[0].toFixed(1) + '" y="' + (p[1] - 18) + '" text-anchor="middle" font-size="11" fill="var(--muted)">' + DEF[sp].name + ' <tspan font-weight="700" fill="var(--ink)">' + c[sp] + '</tspan></text>';
    });
    PLANT_INFO.forEach(function(pi){
      var p = pos[pi[0]];
      nodes += '<image href="' + TILE_URL[{plants: "grass", shrubs: "shrub", browse: "browse"}[pi[0]]] + '" x="' + (p[0] - 14).toFixed(1) + '" y="' + (p[1] - 16) + '" width="28" height="28" style="image-rendering:pixelated"/>' +
        '<text x="' + p[0].toFixed(1) + '" y="' + (p[1] + 24) + '" text-anchor="middle" font-size="11" fill="var(--muted)">' + pi[1] + '</text>';
    });
    var defs = '<defs><marker id="pg-arrow" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="6" markerHeight="6" orient="auto-start-reverse"><path d="M0,0 L8,4 L0,8 z" fill="var(--muted)"/></marker></defs>';
    $("pg-web").innerHTML = '<svg viewBox="0 0 ' + W + ' ' + (H + 14) + '" role="img" aria-label="Food web: arrows point from each animal to what it eats; numbers are current populations">' + defs + edges + nodes + '</svg>';
    $("pg-plants").innerHTML = PLANT_INFO.map(function(pi){
      if(!tileCount[pi[3]]) tileCount[pi[3]] = plantTiles(pi[3]);
      var pct = Math.round(c[pi[0]] / tileCount[pi[3]] * 100);
      return '<div class="pg-plantbar" title="Share of ' + pi[1].toLowerCase() + ' tiles that are ripe"><span>' + pi[1] + '</span><span class="m"><span style="width:' + pct + '%;background:var(--pg-' + pi[2] + ')"></span></span><b>' + pct + '%</b></div>';
    }).join("");
  }
  // Event log: notable changes, newest first.
  var events = [], lastState = {}, logHtml = null;
  function logEvent(text, bad){ events.unshift({t: sim.t, text: text, bad: bad}); events = events.slice(0, 8); if(bad) announce(text); }
  function watchEvents(){
    var d = sim.droughts.length ? sim.droughts[sim.droughts.length - 1] : null;
    var key = d ? d.from + ":" + (d.to === null) : "";
    if(key !== lastState.drought){
      if(d && d.to === null) logEvent("Drought started: plant growth and pond refill drop to " + Math.round((1 - sim.p.world.droughtSeverity) * 100) + "%.", true);
      else if(d && lastState.drought) logEvent("Drought over.", false);
      lastState.drought = key;
    }
    SPECIES.filter(present).forEach(function(sp){
      var st = statusOf(sp), prev = lastState[sp];
      if(prev !== undefined && st.label !== prev){
        if(sim.extinct[sp] !== null) logEvent(extinctionStory(sim, sp), true);
        else if(st.label === "At risk") logEvent(DEF[sp].name + " down to " + st.now + ".", true);
        else if(st.label === "Crashing") logEvent(DEF[sp].name + " crashing: " + Math.round(-st.trend * 100) + "% fewer in 2 min, now " + st.now + ".", true);
        else if((prev === "At risk" || prev === "Crashing") && st.label !== "At risk" && st.label !== "Crashing") logEvent(DEF[sp].name + " recovering: " + st.now + ".", false);
      }
      lastState[sp] = st.label;
    });
    if(sim.capHits && sim.capHits !== lastState.cap){ if(!lastState.cap) logEvent("Population cap reached: births are being stopped.", true); lastState.cap = sim.capHits; }
    var html = events.length ? events.map(function(e){
      return '<li><time>' + fmtT(e.t) + '</time><span class="' + (e.bad ? 'bad' : '') + '">' + escH(e.text) + '</span></li>';
    }).join("") : '<li><time></time><span class="pg-small">Nothing yet.</span></li>';
    // Redrawn only when it changes: this runs five times a second, and redrawing drops the reader's text selection.
    if(html !== logHtml){ logHtml = html; $("pg-log").innerHTML = html; }
  }

  /* ---- Kill record ---- */
  var killKey = null, replay = null, search = null;
  function killText(k){ return DEF[k.by].one + " caught a " + (k.young ? "young " : "") + DEF[k.sp].one.toLowerCase(); }
  function renderKills(){
    var hunters = SPECIES.filter(function(sp){ return !DEF[sp].plants && (present(sp) || Object.keys(sim.kills[sp]).length); });
    var total = 0, totals = hunters.map(function(by){
      var n = 0, parts = SPECIES.filter(function(sp){ return sim.kills[by][sp]; }).map(function(sp){
        n += sim.kills[by][sp];
        return '<span title="' + DEF[sp].name + ' caught by ' + DEF[by].name.toLowerCase() + '">' + dotHtml(sp) + sim.kills[by][sp] + '<span class="pg-vh"> ' + DEF[sp].name.toLowerCase() + '</span></span>';
      }).join("");
      total += n;
      return '<div>' + dotHtml(by) + DEF[by].name + ' <b>' + n + '</b> ' + (n ? '<span class="pg-vh">: </span>' + parts : '') + '</div>';
    }).join("");
    var last = sim.killLog[sim.killLog.length - 1], key = [sim.p.world.seed, total, last ? last.t : "", hunters.join(), replay ? replay.kill.t + ":" + replay.kill.id : ""].join("|");
    $("pg-nextkill").disabled = !hunters.length;
    if(key === killKey) return; // redrawn only when it changes, so clicks and the keyboard focus survive
    killKey = key;
    $("pg-killtotals").innerHTML = totals || '<span class="pg-small">There are no predators in this world.</span>';
    var list = $("pg-killlist"), had = list.contains(document.activeElement) ? document.activeElement.dataset.kill : null;
    list.innerHTML = sim.killLog.slice().reverse().map(function(k){
      return '<li><button data-kill="' + k.byId + ":" + k.id + '" aria-pressed="' + !!(replay && replay.kill === k) + '" title="Replay it in slow motion">' + icon("play") + dotHtml(k.by) + '<span>' + killText(k) + '</span><time>' + fmtT(k.t) + '</time></button></li>';
    }).join("");
    if(had){ var again = list.querySelector('[data-kill="' + had + '"]') || list.querySelector("button"); if(again) again.focus(); }
  }
  // The replay runs at half speed and then holds the last picture.
  function startReplay(k){
    replay = {kill: k, at: 0};
    $("pg-stage").hidden = false; $("pg-stage").parentNode.classList.add("on");
    $("pg-replaytext").textContent = killText(k) + " at " + fmtT(k.t) + ".";
    killKey = null; renderKills(); drawReplay(0);
  }
  function closeReplay(){ replay = null; killKey = null; $("pg-stage").hidden = true; $("pg-stage").parentNode.classList.remove("on"); }
  function drawReplay(dt){
    var k = replay.kill, path = k.path, end = (path.length - 1) * DT, t;
    if(stillMotion.matches) replay.at = end + 1; // reduced motion: only the last picture, with the whole path
    replay.at = Math.min(end + 1, replay.at + dt * 0.5);
    t = Math.min(end, replay.at);
    // The view holds the whole chase, at least 12 tiles across.
    var xs = [], ys = []; path.forEach(function(p){ xs.push(p[0], p[2]); ys.push(p[1], p[3]); });
    var x0 = Math.min.apply(null, xs), x1 = Math.max.apply(null, xs), y0 = Math.min.apply(null, ys), y1 = Math.max.apply(null, ys);
    var w = Math.min(sim.W, Math.max(12, x1 - x0 + 5, (y1 - y0 + 5) * 1.7)), h = w / 1.7;
    var left = Math.max(0, Math.min(sim.W - w, (x0 + x1 + 1 - w) / 2)), top = Math.max(0, Math.min(sim.H - h, (y0 + y1 + 1 - h) / 2));
    var c = $("pg-replay"), g = prep(c, (c.parentNode.clientWidth || 400) / 1.7), ctx = g.ctx, tl = g.w / w, C = colors();
    paintGround();
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(ground, left * 16, top * 16, w * 16, h * 16, 0, 0, g.w, g.h);
    if(C.night){ ctx.fillStyle = "rgba(8,20,34," + C.night + ")"; ctx.fillRect(0, 0, g.w, g.h); }
    ctx.translate(-left * tl, -top * tl);
    var i = Math.min(path.length - 1, Math.floor(t / DT)), n = Math.min(path.length - 1, i + 1), f = t / DT - i;
    var at = function(q){ return path[i][q] + (path[n][q] - path[i][q]) * f; };
    // The way each of them ran, up to this moment.
    [[2, "#fff9ec"], [0, "#a3202e"]].forEach(function(p){
      ctx.strokeStyle = p[1]; ctx.lineWidth = 2; ctx.setLineDash([5, 4]); ctx.globalAlpha = 0.85; ctx.beginPath();
      for(var m = 0; m <= i; m++) ctx.lineTo((path[m][p[0]] + 0.5) * tl, (path[m][p[0] + 1] + 0.5) * tl);
      ctx.lineTo((at(p[0]) + 0.5) * tl, (at(p[0] + 1) + 0.5) * tl); ctx.stroke();
    });
    ctx.setLineDash([]); ctx.globalAlpha = 1;
    var done = t >= end, walk = !done && !stillMotion.matches, by = {x: at(0), y: at(1)}, prey = {x: at(2), y: at(3)};
    var facing = function(q){ for(var m = n; m > 0; m--) if(path[m][q] !== path[m-1][q]) return path[m][q] < path[m-1][q]; return path[0][2 - q] < path[0][q]; };
    var figure = function(sp, id, young, s, q, busy){
      s.left = facing(q); s.walk = walk;
      drawAnimal(ctx, {sp: sp, id: id, age: young ? 0 : Infinity, busy: busy ? 1 : 0}, s, tl, C, 1);
    };
    if(!done) figure(k.sp, k.id, k.young, prey, 2, false);
    else {
      // Where it was caught: a red burst.
      var cx = (prey.x + 0.5) * tl, cy = (prey.y + 0.5) * tl;
      ctx.strokeStyle = "#a3202e"; ctx.lineWidth = Math.max(3, tl * 0.14); ctx.lineCap = "round"; ctx.beginPath();
      for(var m = 0; m < 8; m++){
        var dx = Math.cos(m * Math.PI / 4 + 0.3) * tl, dy = Math.sin(m * Math.PI / 4 + 0.3) * tl;
        ctx.moveTo(cx + dx * 0.5, cy + dy * 0.5); ctx.lineTo(cx + dx * 0.9, cy + dy * 0.9);
      }
      ctx.stroke();
    }
    figure(k.by, k.byId, k.byYoung, by, 0, done);
  }
  // Running to the next kill: as fast as the page can, for a simulated minute at most.
  function stopSearch(text){ search = null; $("pg-nextkill").textContent = "Run to the next kill"; $("pg-killmsg").textContent = text; }
  function runSearch(){
    var t0 = performance.now(), last = sim.killLog[sim.killLog.length - 1];
    while(sim.t < search && performance.now() - t0 < 14){
      advance();
      var k = sim.killLog[sim.killLog.length - 1];
      if(k !== last){ stopSearch(""); setPlaying(false); startReplay(k); announce(killText(k) + " at " + fmtT(k.t) + ". The world is paused."); break; }
    }
    dirtyCharts = true;
    if(search !== null && sim.t >= search){ stopSearch("No hunt succeeded in the next simulated minute. The world is paused."); setPlaying(false); announce($("pg-killmsg").textContent); }
  }

  // Add animals card: only species that are in this world, since turning one on needs a new world.
  function renderAddOptions(){
    var sel = $("pg-addsp"), keep = sel.value, list = SPECIES.filter(present);
    sel.innerHTML = list.map(function(sp){ return '<option value="' + sp + '">' + DEF[sp].name + '</option>'; }).join("");
    if(list.indexOf(keep) >= 0) sel.value = keep;
    sel.disabled = $("pg-add").disabled = !list.length;
  }
  function addFromCard(){
    var sp = $("pg-addsp").value, n = Math.max(1, Math.min(20, Math.round(+$("pg-addn").value) || 1));
    if(!sp) return;
    $("pg-addn").value = n;
    var wasGone = sim.extinct[sp] !== null, added = addAnimals(sim, sp, n);
    var what = (added === 1 ? DEF[sp].one : DEF[sp].name).toLowerCase();
    if(!added) logEvent("Population cap reached: no " + DEF[sp].name.toLowerCase() + " added.", true);
    else {
      var text = "Added " + added + " " + what + (wasGone ? ", bringing them back" : "") + (added < n ? "; the population cap stopped " + (n - added) + " more" : "") + ".";
      logEvent(text, added < n);
      if(added === n) announce(text);
    }
    // The addition explains the change, so the status it causes is not logged again as a recovery.
    lastState[sp] = statusOf(sp).label;
    dirtyCharts = true; renderSide(); drawAll();
  }
  function renderLegend(){
    var tileImg = function(k){ return pixelImg(TILE_URL[k], 20, 20); };
    // Replacing the button drops the keyboard focus, so it is put back.
    var key = $("pg-legend"), had = key.contains(document.activeElement);
    key.innerHTML = '<button data-plants="1" class="' + (showPlants ? '' : 'off') + '" aria-pressed="' + showPlants + '" title="Show or hide the plants">' +
      tileImg("grass") + 'Grass ' + tileImg("shrub") + 'Shrubs ' + tileImg("browse") + 'Browse</button>' +
      '<span>' + tileImg("burrow") + 'Burrow</span><span>' + tileImg("carcass") + 'Carcass</span><span><span class="pg-pond"></span>Water, browner when low</span><span>Small: young</span><span>Faded: hiding</span>';
    if(had) key.querySelector("button").focus();
  }
  // The season's name, or nothing in a world without seasons.
  function season(){
    var w = sim.p.world;
    if(!sim.p.rules.seasons || !(w.seasonSwing > 0)) return "";
    var ph = (sim.t % w.yearLength) / w.yearLength;
    return ph >= 0.125 && ph < 0.375 ? "Summer" : ph >= 0.375 && ph < 0.625 ? "Autumn" : ph >= 0.625 && ph < 0.875 ? "Winter" : "Spring";
  }
  function renderSide(){
    var c = counts(sim);
    var envBits = [];
    if(season()) envBits.push(season());
    var curD = sim.droughts.length && sim.droughts[sim.droughts.length - 1].to === null;
    if(curD) envBits.push("drought, " + fmtT(Math.max(0, droughtEnd(sim) - sim.t)) + " left");
    $("pg-clock").innerHTML = '<span class="pg-vh">Simulated time </span>' + escH(envBits.join(", ")) + ' <b>' + fmtT(sim.t) + '</b>';
    var when = envBits.join(", ") || "No seasons";
    $("pg-landwhen").textContent = when.charAt(0).toUpperCase() + when.slice(1) + " · " + fmtT(sim.t);
    var env = ["Plant growth ×" + sim.env.toFixed(2)];
    if(sim.p.rules.pondsDry) env.push("water " + Math.round(waterShare(sim) * 100) + "%");
    if(sim.p.rules.carcasses) env.push(sim.carcasses.length + " carcasses");
    if(sim.capHits) env.push("cap stopped " + sim.capHits + " births");
    $("pg-env").textContent = env.join(" · ");
    renderGlance(); renderWeb(c); watchEvents(); renderKills();
    renderInspector();
  }
  function needRow(label, v){
    var pct = Math.max(0, Math.min(1, v)) * 100;
    return '<div class="pg-need"><span>' + label + '</span><span class="m"><span class="' + (v >= 0.75 ? "hot" : "") + '" style="width:' + pct.toFixed(0) + '%"></span></span><b>' + v.toFixed(2) + '</b></div>';
  }
  function renderInspector(){
    var a = selected, el = $("pg-insp"), pickLabel = a ? "Next creature" : "Pick a creature";
    if($("pg-pick").textContent !== pickLabel) $("pg-pick").textContent = pickLabel;
    $("pg-unpick").hidden = !a; $("pg-follow").hidden = !a || !a.alive;
    $("pg-follow").setAttribute("aria-pressed", following); if($("pg-follow").textContent !== (following ? "Stop following" : "Follow")) $("pg-follow").textContent = following ? "Stop following" : "Follow";
    if(!a){ if(el.dataset.empty !== "1"){ el.dataset.empty = "1"; el.innerHTML = '<p class="pg-small">Click a creature on the map, or press Pick a creature: the map zooms in and follows it, and its needs and reasons appear here.</p>'; } return; }
    el.dataset.empty = "";
    var s = sim.p[a.sp], name = DEF[a.sp].one + " #" + a.id;
    if(!a.alive){ el.innerHTML = '<p><b>' + name + '</b></p><p class="pg-small">Died of ' + ({hunger: "hunger", thirst: "thirst", eaten: "a predator", age: "old age"}[a.cause] || "something") + ' at ' + Math.round(a.age) + ' s old.</p>'; return; }
    var adult = a.age >= s.mature;
    var state = a.busy > 0 ? (a.busyKind === "eat" ? "Eating" : "Drinking") : (ACT_LABEL[a.act] || a.act);
    el.innerHTML = '<p style="margin:0 0 6px"><b>' + name + '</b> · ' + (a.female ? "female" : "male") + ', ' + Math.round(a.age) + ' s old' + (adult ? "" : " (young)") +
      (a.female && a.preg >= 0 ? ', pregnant, birth in ' + Math.ceil(a.preg) + ' s' : '') + '</p>' +
      needRow("Hunger", a.hunger) + (sim.p.rules.fatReserves ? needRow("Fat", a.fat) : '') + needRow("Thirst", a.thirst) + needRow("Mating", adult && !(a.female && a.preg >= 0) ? a.urge : 0) +
      '<p class="pg-why"><b>' + escH(state) + '.</b> ' + escH(a.busy > 0 ? "" : a.why) + '</p>' +
      '<p class="pg-small">Acts on a need above ' + s.actAt + '.</p>';
  }

  /* ---- Charts ---- */
  function prep(c, h){
    var w = c.parentNode.clientWidth || 400, dpr = window.devicePixelRatio || 1;
    c.width = Math.round(w*dpr); c.height = Math.round(h*dpr); c.style.height = h + "px";
    var ctx = c.getContext("2d"); ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    return {ctx: ctx, w: w, h: h};
  }
  function niceMax(v){ if(v <= 4) return 4; var p = Math.pow(10, Math.floor(Math.log10(v))), n = v / p; return (n <= 1 ? 1 : n <= 2 ? 2 : n <= 5 ? 5 : 10) * p; }
  var BASE_PANELS = [["plantsPct", "Ripe plants, % of their tiles", "plant", false, true]].concat(SPECIES.map(function(sp){ return [sp, DEF[sp].name, sp]; }));
  var PANELS = BASE_PANELS;
  function envShown(){ return (sim.p.rules.seasons && sim.p.world.seasonSwing > 0) || sim.droughts.length > 0 || (sim.p.rules.droughts && sim.p.world.droughtAt > 0); }
  var tsGeom = null;
  // One panel for the three plant kinds, as the share of their tiles that are ripe (same unit, one axis), labelled at the line ends.
  function drawPlantPanel(ctx, C, P, y0, ph, X, L, W, h, n){
    var Y = function(v){ return y0 + ph - v / 100 * (ph - 16); };
    ctx.fillStyle = C.muted; ctx.textAlign = "left"; ctx.textBaseline = "top"; ctx.fillText(P[1], L + 4, y0);
    ctx.strokeStyle = C.line; ctx.lineWidth = 1;
    [0, 50, 100].forEach(function(v){
      var y = Math.round(Y(v)) + 0.5; ctx.beginPath(); ctx.moveTo(L, y); ctx.lineTo(L + W, y); ctx.stroke();
      ctx.textAlign = "right"; ctx.textBaseline = "middle"; ctx.fillText(v + "%", L - 6, y);
    });
    PLANT_INFO.forEach(function(pi){
      if(!tileCount[pi[3]]) tileCount[pi[3]] = plantTiles(pi[3]);
      var tot = tileCount[pi[3]], data = h[pi[0]];
      // Each plant kind has its own dash as well as its colour, so the lines can be told apart without colour.
      ctx.strokeStyle = C.lines[pi[2]]; ctx.lineWidth = 2; ctx.lineJoin = "round"; ctx.setLineDash(PLANT_DASH[pi[2]]); ctx.beginPath();
      for(var i = 0; i < n; i++){ var x = X(h.t[i]), y = Y(data[i] / tot * 100); if(i) ctx.lineTo(x, y); else ctx.moveTo(x, y); }
      ctx.stroke(); ctx.setLineDash([]);
    });
    // Direct labels at the line ends, nudged apart so they don't overlap, each with a short sample of its line.
    if(!n) return;
    var labs = PLANT_INFO.map(function(pi){ return {t: pi[1], k: pi[2], y: Y(h[pi[0]][n-1] / tileCount[pi[3]] * 100)}; }).sort(function(a, b){ return a.y - b.y; });
    for(var k = 1; k < labs.length; k++) if(labs[k].y - labs[k-1].y < 12) labs[k].y = labs[k-1].y + 12;
    ctx.font = "11px " + getComputedStyle(root).fontFamily; ctx.textAlign = "left"; ctx.textBaseline = "middle";
    labs.forEach(function(l){
      ctx.fillStyle = C.ink; ctx.fillText(l.t, L + W + 13, l.y);
      ctx.strokeStyle = C.lines[l.k]; ctx.lineWidth = 2; ctx.setLineDash(PLANT_DASH[l.k].map(function(d){ return d * 0.6; }));
      ctx.beginPath(); ctx.moveTo(L + W + 2, l.y); ctx.lineTo(L + W + 11, l.y); ctx.stroke(); ctx.setLineDash([]);
    });
    ctx.font = "12px " + getComputedStyle(root).fontFamily;
  }
  function drawSeries(C){
    var narrow = (tsC.parentNode.clientWidth || 400) < 520;
    PANELS = envShown() ? BASE_PANELS.concat([["env", "Plant growth (season × drought)", "muted", true]]) : BASE_PANELS;
    var ph = PANELS.length > 7 ? (narrow ? 60 : 66) : PANELS.length > 4 ? (narrow ? 72 : 82) : (narrow ? 92 : 104), gap = 10, top = 6, bottom = 22;
    var g = prep(tsC, top + PANELS.length*ph + (PANELS.length-1)*gap + bottom), ctx = g.ctx;
    var h = sim.hist, n = h.t.length, L = 44, R = narrow ? 54 : 60, W = g.w - L - R;
    var tMax = Math.max(60, h.t[n-1] || 0);
    var X = function(t){ return L + (t / tMax) * W; };
    tsGeom = {L: L, W: W, tMax: tMax, top: top, ph: ph, gap: gap};
    ctx.font = "12px " + getComputedStyle(root).fontFamily;
    // Shade droughts across every panel.
    var yEnd = top + PANELS.length*ph + (PANELS.length-1)*gap;
    ctx.fillStyle = C.warn; ctx.globalAlpha = 0.12;
    sim.droughts.forEach(function(d){ var x0 = X(d.from), x1 = X(d.to === null ? sim.t : d.to); ctx.fillRect(x0, top, Math.max(1, x1 - x0), yEnd - top); });
    ctx.globalAlpha = 1;
    PANELS.forEach(function(P, k){
      var y0 = top + k*(ph + gap);
      if(P[4]){ drawPlantPanel(ctx, C, P, y0, ph, X, L, W, h, n); return; }
      var data = h[P[0]], peak = Math.max.apply(null, data.concat([1]));
      var max = P[3] ? Math.max(1, Math.ceil(peak * 2) / 2) : niceMax(peak);
      var Y = function(v){ return y0 + ph - (v / max) * (ph - 16); };
      ctx.fillStyle = C.muted; ctx.textAlign = "left"; ctx.textBaseline = "top";
      ctx.fillText(P[1], L + 4, y0);
      ctx.strokeStyle = C.line; ctx.lineWidth = 1;
      [0, max/2, max].forEach(function(v){
        var y = Math.round(Y(v)) + 0.5;
        ctx.beginPath(); ctx.moveTo(L, y); ctx.lineTo(L + W, y); ctx.stroke();
        ctx.textAlign = "right"; ctx.textBaseline = "middle"; ctx.fillText(P[3] ? "×" + (+v.toFixed(2)) : v >= 1000 ? (v/1000) + "k" : String(v), L - 6, y);
      });
      ctx.strokeStyle = C.lines[P[2]] || C[P[2]]; ctx.lineWidth = 2; ctx.lineJoin = "round";
      ctx.beginPath();
      for(var i = 0; i < n; i++){ var x = X(h.t[i]), y = Y(data[i]); if(i) ctx.lineTo(x, y); else ctx.moveTo(x, y); }
      ctx.stroke();
      SPECIES.forEach(function(sp){
        if(P[0] === sp && sim.extinct[sp] !== null){
          var ex = X(sim.extinct[sp]); ctx.fillStyle = C.ink; ctx.beginPath(); ctx.arc(ex, Y(0), 4, 0, Math.PI*2); ctx.fill();
        }
      });
      if(hoverIdx >= 0 && hoverIdx < n){
        var hx = X(h.t[hoverIdx]);
        ctx.fillStyle = C.lines[P[2]] || C[P[2]]; ctx.strokeStyle = C.surface; ctx.lineWidth = 2;
        ctx.beginPath(); ctx.arc(hx, Y(data[hoverIdx]), 4.5, 0, Math.PI*2); ctx.fill(); ctx.stroke();
      }
    });
    var yb = yEnd;
    ctx.fillStyle = C.muted; ctx.textBaseline = "top";
    var ticks = narrow ? 3 : 5;
    for(var k2 = 0; k2 <= ticks; k2++){
      var tt = tMax * k2 / ticks; ctx.textAlign = k2 === 0 ? "left" : k2 === ticks ? "right" : "center";
      ctx.fillText(fmtT(tt), X(tt), yb + 6);
    }
    if(hoverIdx >= 0 && hoverIdx < n){
      var hx2 = Math.round(X(h.t[hoverIdx])) + 0.5;
      ctx.strokeStyle = C.muted; ctx.lineWidth = 1; ctx.setLineDash([2, 3]);
      ctx.beginPath(); ctx.moveTo(hx2, top); ctx.lineTo(hx2, yb); ctx.stroke(); ctx.setLineDash([]);
    }
  }
  function drawPhase(C){
    var narrow = (phC.parentNode.clientWidth || 300) < 520;
    var size = Math.min(phC.parentNode.clientWidth || 300, 380);
    var g = prep(phC, Math.max(240, Math.min(size, 3*104 + 2*14 + 28))), ctx = g.ctx;
    var h = sim.hist, n = h.t.length, L = 44, B = 40, T = 10, R = 10, W = g.w - L - R, H = g.h - T - B;
    var preyIds = SPECIES.filter(function(sp){ return DEF[sp].predators.length; }), predIds = SPECIES.filter(function(sp){ return !DEF[sp].plants; });
    var sumOf = function(ids){ return h.t.map(function(_, i){ return ids.reduce(function(s, sp){ return s + h[sp][i]; }, 0); }); };
    var px = sumOf(preyIds), py = sumOf(predIds);
    var mx = niceMax(Math.max.apply(null, px.concat([1]))), my = niceMax(Math.max.apply(null, py.concat([1])));
    var X = function(v){ return L + v / mx * W; }, Y = function(v){ return T + H - v / my * H; };
    ctx.font = "12px " + getComputedStyle(root).fontFamily;
    ctx.strokeStyle = C.line; ctx.lineWidth = 1; ctx.fillStyle = C.muted;
    [0, 0.5, 1].forEach(function(f){
      var x = Math.round(X(mx*f)) + 0.5, y = Math.round(Y(my*f)) + 0.5;
      ctx.beginPath(); ctx.moveTo(x, T); ctx.lineTo(x, T + H); ctx.stroke();
      ctx.beginPath(); ctx.moveTo(L, y); ctx.lineTo(L + W, y); ctx.stroke();
      ctx.textAlign = f === 1 ? "right" : "center"; ctx.textBaseline = "top"; ctx.fillText(String(mx*f), f === 1 ? x + 4 : x, T + H + 6);
      ctx.textAlign = "right"; ctx.textBaseline = "middle"; ctx.fillText(String(my*f), L - 6, y);
    });
    ctx.textAlign = "center"; ctx.textBaseline = "bottom"; ctx.fillText("Prey (" + preyIds.map(function(sp){ return DEF[sp].name.toLowerCase(); }).join(" + ") + ")", L + W/2, g.h - 2);
    ctx.save(); ctx.translate(12, T + H/2); ctx.rotate(-Math.PI/2); ctx.textBaseline = "middle"; ctx.fillText("Predators", 0, 0); ctx.restore();
    // Older parts of the trail fade so the current loop stands out.
    ctx.lineWidth = 2; ctx.lineJoin = "round"; ctx.strokeStyle = C.ink;
    var seg = Math.max(1, Math.ceil(n / 60));
    for(var i = 1; i < n; i += seg){
      var j = Math.min(n - 1, i + seg);
      ctx.globalAlpha = 0.12 + 0.75 * (j / (n - 1));
      ctx.beginPath(); ctx.moveTo(X(px[i-1]), Y(py[i-1]));
      for(var k = i; k <= j; k++) ctx.lineTo(X(px[k]), Y(py[k]));
      ctx.stroke();
    }
    ctx.globalAlpha = 1;
    var pi = hoverIdx >= 0 && hoverIdx < n ? hoverIdx : n - 1;
    if(n){
      // The current point is all predators together, so it takes a neutral colour rather than one species'.
      ctx.fillStyle = C.water; ctx.strokeStyle = C.surface; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(X(px[pi]), Y(py[pi]), 5, 0, Math.PI*2); ctx.fill(); ctx.stroke();
    }
  }
  tsC.addEventListener("pointermove", function(e){
    if(!tsGeom) return;
    var r = tsC.getBoundingClientRect(), x = e.clientX - r.left, h = sim.hist, n = h.t.length;
    var t = (x - tsGeom.L) / tsGeom.W * tsGeom.tMax;
    if(t < 0 || t > tsGeom.tMax * 1.01 || !n){ hideTip(); return; }
    var best = 0;
    for(var i = 1; i < n; i++) if(Math.abs(h.t[i] - t) < Math.abs(h.t[best] - t)) best = i;
    hoverIdx = best;
    var tip = $("pg-tip");
    var ripe = function(pi){
      if(!tileCount[pi[3]]) tileCount[pi[3]] = plantTiles(pi[3]);
      var v = h[pi[0]][best];
      return '<br><i style="background:var(--pg-' + pi[2] + ')"></i>Ripe ' + pi[1].toLowerCase() + ' ' + Math.round(v / tileCount[pi[3]] * 100) + '% <span style="color:var(--muted)">(' + v + ' tiles)</span>';
    };
    tip.innerHTML = '<b>' + fmtT(h.t[best]) + '</b>' + PLANT_INFO.map(ripe).join("") +
      SPECIES.map(function(sp){ return '<br><i style="background:var(--pg-' + sp + ')"></i>' + DEF[sp].name + ' ' + h[sp][best]; }).join("") +
      (envShown() ? '<br><i style="background:var(--muted)"></i>Plant growth ×' + (+h.env[best]).toFixed(2) : '');
    tip.hidden = false;
    var px = x + 14, w = tip.offsetWidth;
    if(px + w > r.width) px = x - w - 14;
    tip.style.left = Math.max(0, px) + "px"; tip.style.top = Math.max(0, e.clientY - r.top - 40) + "px";
    dirtyCharts = true;
  });
  function hideTip(){ $("pg-tip").hidden = true; if(hoverIdx !== -1){ hoverIdx = -1; dirtyCharts = true; } }
  tsC.addEventListener("pointerleave", hideTip);

  /* ---- Main graph: the landscape, one large graph, and the key moments ---- */
  var bigC = $("pg-big"), graph = "population", bigHover = -1, pin = null, bigGeom = null, momentsHtml = "";
  function renderScene(C){
    var h = sim.hist, dry = inDrought(sim), c = counts(sim), alive = SPECIES.filter(function(sp){ return c[sp] > 0; }), here = SPECIES.filter(present);
    var sum = function(f){ return SPECIES.reduce(function(n, sp){ return n + f(sp); }, 0).toLocaleString("en"); };
    $("pg-land").dataset.scene = dry ? "drought" : (season() || "Summer").toLowerCase();
    $("pg-landcount").textContent = sum(function(sp){ return c[sp]; }) + " animals";
    $("pg-landmore").textContent = alive.length + " of " + Math.max(here.length, alive.length) + " species · " + sum(function(sp){ return sim.births[sp]; }) + " births · " +
      sum(function(sp){ return CAUSES.reduce(function(n, k){ return n + sim.deaths[sp][k]; }, 0); }) + " deaths";
    var key = alive.join();
    if($("pg-herd").dataset.key !== key){
      $("pg-herd").dataset.key = key;
      $("pg-herd").innerHTML = alive.filter(function(sp){ return FACE_URL[sp]; }).map(function(sp){
        var w = Math.round(26 * WIDTH[sp] / 1.3);
        return '<img src="' + FACE_URL[sp] + '" width="' + w + '" height="' + Math.round(w * 22 / 26) + '" alt="" title="' + DEF[sp].name + '">';
      }).join("");
    }
  }
  // What the graph draws: one entry per line, with its values, colour, dash, name and picture.
  function graphLines(C){
    var h = sim.hist;
    if(graph === "food") return PLANT_INFO.map(function(pi){
      if(!tileCount[pi[3]]) tileCount[pi[3]] = plantTiles(pi[3]);
      return {id: pi[0], name: pi[1], color: C.lines[pi[2]], dash: PLANT_DASH[pi[2]], v: h[pi[0]].map(function(v){ return v / tileCount[pi[3]] * 100; }), img: TILE_ART[{plants: "grass", shrubs: "shrub", browse: "browse"}[pi[0]]][0]};
    }).concat([{id: "water", name: "Water", color: C.water, dash: [9, 3, 2, 3], v: h.water}]);
    if(graph === "deaths") return ["eaten", "hunger", "thirst", "age"].map(function(c){
      // Deaths in the minute before each moment, from the running totals.
      var d = h["died:" + c], k = 0;
      return {id: c, name: CAUSE_NAME[c], color: C[c], dash: CAUSE_DASH[c], v: d.map(function(v, i){ while(h.t[k] < h.t[i] - 60) k++; return (v - d[k]) * 60 / Math.max(60, h.t[i] - h.t[k]); })};
    });
    return SPECIES.filter(function(sp){ return present(sp) || Math.max.apply(null, h[sp].concat([0])) > 0; }).map(function(sp){
      var peak = Math.max.apply(null, h[sp].concat([1]));
      return {id: sp, name: DEF[sp].name, color: C.lines[sp], dash: [], raw: h[sp], v: $("pg-share").checked ? h[sp].map(function(v){ return v / peak * 100; }) : h[sp],
        img: SPRITES[sp] ? SPRITES[sp].right[0] : null, faded: !!focusSp && sp !== focusSp, gone: sim.extinct[sp]};
    });
  }
  function drawBig(C){
    var narrow = (bigC.parentNode.clientWidth || 400) < 560, boxW = (bigC.parentNode.clientWidth || 400) - 28, dpr = window.devicePixelRatio || 1, H = narrow ? 260 : 340;
    bigC.width = Math.round(boxW * dpr); bigC.height = Math.round(H * dpr); bigC.style.height = H + "px";
    var ctx = bigC.getContext("2d"); ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    var h = sim.hist, n = h.t.length, L = 42, R = narrow ? 80 : 124, T = 26, B = 24, W = boxW - L - R, ht = H - T - B;
    var lines = graphLines(C), pct = graph === "food" || (graph === "population" && $("pg-share").checked);
    var t1 = Math.max(60, h.t[n-1] || 0), len = +$("pg-range").value, t0 = len ? Math.max(0, t1 - len) : 0;
    var from = 0; while(from < n - 1 && h.t[from + 1] < t0) from++;
    var peak = 1; lines.forEach(function(l){ for(var i = from; i < n; i++) if(l.v[i] > peak) peak = l.v[i]; });
    var p10 = Math.pow(10, Math.floor(Math.log10(peak))), max = pct ? 100 : Math.max(4, [1, 1.5, 2, 3, 4, 5, 6, 8, 10].filter(function(m){ return m * p10 >= peak; })[0] * p10);
    var X = function(t){ return L + (t - t0) / (t1 - t0) * W; }, Y = function(v){ return T + ht - v / max * ht; };
    bigGeom = {L: L, W: W, t0: t0, t1: t1, from: from};
    var font = getComputedStyle(root).fontFamily; ctx.font = "12px " + font;
    ctx.fillStyle = C.muted; ctx.textAlign = "left"; ctx.textBaseline = "top";
    ctx.fillText(graph === "food" ? "Ripe plants, % of their tiles, and water in the ponds, % of full" : graph === "deaths" ? "Deaths per minute, all species together" : pct ? "Animals, % of each species’ highest number" : "Number of animals", L, 2);
    // Droughts are shaded and named.
    sim.droughts.forEach(function(d){
      var a = Math.max(L, X(d.from)), b = Math.min(L + W, X(d.to === null ? sim.t : d.to)); if(b <= a) return;
      ctx.fillStyle = C.warn; ctx.globalAlpha = 0.12; ctx.fillRect(a, T, b - a, ht); ctx.globalAlpha = 1;
      if(b - a > 54){ ctx.textAlign = "center"; ctx.fillText("Drought", (a + b) / 2, T + 4); }
    });
    ctx.strokeStyle = C.line; ctx.lineWidth = 1; ctx.fillStyle = C.muted;
    [0, 0.5, 1].forEach(function(f){
      var y = Math.round(Y(max * f)) + 0.5; ctx.beginPath(); ctx.moveTo(L, y); ctx.lineTo(L + W, y); ctx.stroke();
      ctx.textAlign = "right"; ctx.textBaseline = "middle"; ctx.fillText(+(max * f).toFixed(1) + (pct ? "%" : ""), L - 6, y);
    });
    var ticks = narrow ? 2 : 5; ctx.textBaseline = "top";
    for(var k = 0; k <= ticks; k++){ var tt = t0 + (t1 - t0) * k / ticks; ctx.textAlign = k === 0 ? "left" : k === ticks ? "right" : "center"; ctx.fillText(fmtT(tt), X(tt), T + ht + 7); }
    // The lines, a picked-out species last so that it is on top.
    ctx.save(); ctx.beginPath(); ctx.rect(L - 1, T - 4, W + 2, ht + 8); ctx.clip(); ctx.lineJoin = "round";
    lines.slice().sort(function(a, b){ return !!b.faded - !!a.faded; }).forEach(function(l){
      ctx.globalAlpha = l.faded ? 0.22 : 1; ctx.strokeStyle = l.color; ctx.lineWidth = focusSp && graph === "population" && !l.faded ? 3 : 2; ctx.setLineDash(l.dash); ctx.beginPath();
      for(var i = from; i < n; i++) ctx.lineTo(X(h.t[i]), Y(l.v[i]));
      ctx.stroke(); ctx.setLineDash([]);
      if(l.gone !== undefined && l.gone !== null){ ctx.fillStyle = C.ink; ctx.beginPath(); ctx.arc(X(l.gone), Y(0), 4, 0, Math.PI * 2); ctx.fill(); }
    });
    ctx.restore(); ctx.globalAlpha = 1;
    // Each line is named at its end, pushed apart where they would overlap.
    if(n){
      var gap = 21, labs = lines.map(function(l){ return {l: l, y: Y(l.v[n-1])}; }).sort(function(a, b){ return a.y - b.y; });
      labs.forEach(function(a, i){ if(i && a.y < labs[i-1].y + gap) a.y = labs[i-1].y + gap; });
      for(var q = labs.length - 1, low = T + ht + 6; q >= 0; q--, low -= gap) if(labs[q].y > low) labs[q].y = low;
      ctx.textAlign = "left"; ctx.textBaseline = "middle"; ctx.imageSmoothingEnabled = false;
      labs.forEach(function(a){
        var l = a.l, x = L + W + 6, v = l.raw ? l.raw[n-1] : Math.round(l.v[n-1]);
        ctx.globalAlpha = l.faded ? 0.4 : 1; ctx.strokeStyle = l.color; ctx.lineWidth = 3; ctx.setLineDash(l.dash.map(function(d){ return d * 0.6; }));
        ctx.beginPath(); ctx.moveTo(x, a.y); ctx.lineTo(x + 10, a.y); ctx.stroke(); ctx.setLineDash([]); x += 13;
        if(l.img && !(narrow && graph === "food")){ var iw = l.img.width > 22 ? 22 : 18, ih = Math.round(iw * l.img.height / l.img.width); ctx.drawImage(l.img, x, Math.round(a.y - ih / 2), iw, ih); x += iw + 3; }
        ctx.fillStyle = C.ink; ctx.fillText(narrow ? (l.img && graph === "population" ? String(v) : l.name) : l.name + " " + v + (graph === "food" ? "%" : ""), x, a.y);
      });
      ctx.globalAlpha = 1;
    }
    // The moment under the pointer, or the key moment that was clicked.
    var at = bigHover >= 0 ? Math.min(bigHover, n - 1) : pin && pin.t >= t0 ? nearest(pin.t) : -1;
    if(at >= 0){
      var hx = Math.round(X(h.t[at])) + 0.5;
      ctx.strokeStyle = C.ink; ctx.lineWidth = 1; ctx.beginPath(); ctx.moveTo(hx, T); ctx.lineTo(hx, T + ht); ctx.stroke();
      lines.forEach(function(l){ if(l.faded) return; ctx.fillStyle = l.color; ctx.strokeStyle = C.surface; ctx.lineWidth = 2; ctx.beginPath(); ctx.arc(hx, Y(l.v[at]), 4.5, 0, Math.PI * 2); ctx.fill(); ctx.stroke(); });
    }
    var tip = $("pg-bigtip"); tip.hidden = at < 0;
    if(at >= 0){
      tip.innerHTML = '<b>' + fmtT(h.t[at]) + '</b>' + (bigHover < 0 && pin ? ' ' + escH(pin.name) : '') + lines.slice().sort(function(a, b){ return b.v[at] - a.v[at]; }).map(function(l){
        return '<br><i style="background:' + l.color + '"></i>' + l.name + ' ' + (l.raw ? l.raw[at] + (pct ? ' <span style="color:var(--muted)">(' + Math.round(l.v[at]) + '%)</span>' : '') : Math.round(l.v[at]) + (graph === "food" ? "%" : ""));
      }).join("");
      var left = 14 + X(h.t[at]) + 12; if(left + tip.offsetWidth > boxW - 4) left = 14 + X(h.t[at]) - tip.offsetWidth - 12;
      tip.style.left = Math.max(0, left) + "px"; tip.style.top = (T + 8) + "px";
    }
    $("pg-sharelab").hidden = graph !== "population";
    bigC.setAttribute("aria-label", GRAPHS.filter(function(g){ return g[0] === graph; })[0][1] + " over time. Now: " + lines.map(function(l){ return l.name + " " + Math.round(l.raw ? l.raw[n-1] : l.v[n-1]); }).join(", ") + ". Left and right arrow keys move through time.");
  }
  function nearest(t){
    var h = sim.hist.t, lo = 0, hi = h.length - 1;
    while(hi - lo > 1){ var mid = (lo + hi) >> 1; if(h[mid] < t) lo = mid; else hi = mid; }
    return hi >= 0 && Math.abs(h[hi] - t) < Math.abs(h[lo] - t) ? hi : lo;
  }
  // Key moments of this run, oldest first. Each is found from the history, so they also cover time that was fast-forwarded.
  function findMoments(){
    var h = sim.hist, n = h.t.length, out = [], total = h.t.map(function(_, i){ return SPECIES.reduce(function(s, sp){ return s + h[sp][i]; }, 0); });
    var k1 = sim.firstKill, top = 0, drop = 0, dropAt = 0, j = 0;
    if(k1) out.push({id: "kill", t: k1.t, name: "First kill", text: DEF[k1.by].one + " caught a " + DEF[k1.sp].one.toLowerCase(), face: k1.by});
    for(var i = 1; i < n; i++){
      if(total[i] > total[top]) top = i;
      while(h.t[j] < h.t[i] - 30) j++;
      if(total[j] - total[i] > drop){ drop = total[j] - total[i]; dropAt = j; }
    }
    // The highest number counts once it has passed; while the animals are still growing it would move all the time.
    if(n && total[n-1] < total[top] * 0.95) out.push({id: "top", t: h.t[top], name: "Most animals", text: total[top].toLocaleString("en") + " alive"});
    if(drop >= 10) out.push({id: "drop", t: h.t[dropAt], name: "Biggest drop", text: drop + " fewer in 30 s"});
    sim.droughts.slice(-2).forEach(function(d){ out.push({id: "dry" + d.from, t: d.from, name: "Drought starts", text: d.to === null ? "still going" : "lasts " + fmtT(d.to - d.from)}); });
    SPECIES.forEach(function(sp){ if(sim.extinct[sp] !== null) out.push({id: "gone" + sp, t: sim.extinct[sp], name: DEF[sp].name + " die out", text: "none left", face: sp}); });
    return out.sort(function(a, b){ return a.t - b.t; });
  }
  function renderMoments(){
    var ms = findMoments(), box = $("pg-moments");
    if(pin && !ms.some(function(m){ return m.id === pin.id; })) pin = null;
    var html = ms.length ? ms.map(function(m){
      return '<button data-moment="' + m.id + '" aria-pressed="' + !!(pin && pin.id === m.id) + '" title="Show this moment on the graph">' + (m.face ? dotHtml(m.face) : '') + '<span><b>' + escH(m.name) + '</b><small>' + fmtT(m.t) + ' · ' + escH(m.text) + '</small></span></button>';
    }).join("") : '<span class="pg-small">Key moments, such as the first kill, appear here as they happen.</span>';
    if(html === momentsHtml) return;
    var had = box.contains(document.activeElement) ? document.activeElement.dataset.moment : null;
    momentsHtml = html; box.innerHTML = html;
    if(had){ var b = box.querySelector('[data-moment="' + had + '"]'); if(b) b.focus(); }
  }
  function goToMoment(id){
    pin = pin && pin.id === id ? null : findMoments().filter(function(m){ return m.id === id; })[0] || null;
    bigHover = -1;
    // A moment before the time shown widens it to the whole run.
    if(pin && bigGeom && pin.t < bigGeom.t0) $("pg-range").value = "0";
    if(pin) announce(pin.name + ", " + fmtT(pin.t) + ", " + pin.text);
    drawCharts(colors());
  }
  bigC.addEventListener("pointermove", function(e){
    if(!bigGeom || !sim.hist.t.length) return;
    var x = e.clientX - bigC.getBoundingClientRect().left, t = bigGeom.t0 + (x - bigGeom.L) / bigGeom.W * (bigGeom.t1 - bigGeom.t0), at = x < bigGeom.L - 4 || x > bigGeom.L + bigGeom.W + 4 ? -1 : Math.max(bigGeom.from, nearest(t));
    if(at !== bigHover){ bigHover = at; drawBig(colors()); }
  });
  function leaveBig(){ if(bigHover !== -1){ bigHover = -1; drawBig(colors()); } }
  bigC.addEventListener("pointerleave", leaveBig); bigC.addEventListener("blur", leaveBig);
  bigC.addEventListener("keydown", function(e){
    var n = sim.hist.t.length, d = e.key === "ArrowLeft" ? -1 : e.key === "ArrowRight" ? 1 : 0;
    if(e.key === "Escape"){ pin = null; bigHover = -1; drawCharts(colors()); return; }
    if(!d || !n || !bigGeom) return;
    e.preventDefault();
    var span = n - bigGeom.from, at = bigHover >= 0 ? bigHover : pin ? nearest(pin.t) : n - 1;
    bigHover = Math.max(bigGeom.from, Math.min(n - 1, at + d * Math.max(1, Math.round(span / 60)))); drawBig(colors());
    announce($("pg-bigtip").textContent.replace(/([0-9%)])([A-Z])/g, "$1, $2"));
  });

  function renderDeaths(){
    $("pg-deaths").innerHTML = SPECIES.map(function(sp){
      var d = sim.deaths[sp], tot = CAUSES.reduce(function(s, c){ return s + d[c]; }, 0);
      var ate = sim.carrionBy[sp] || 0;
      return '<div class="pg-card"><h3>' + DEF[sp].name + ' <span class="pg-small">' + tot + ' deaths, ' + sim.births[sp] + ' births' +
        (ate ? ', ' + ate + ' carcasses eaten' : '') + '</span></h3>' +
        (!tot ? '<p class="pg-small">No deaths yet.</p>' : '') +
        CAUSES.filter(function(c){ return tot && (DEF[sp].predators.length || c !== "eaten"); }).map(function(c){
          var pct = tot ? d[c] / tot * 100 : 0;
          return '<div class="pg-drow"><span>' + CAUSE_NAME[c] + '</span><span class="m"><span style="width:' + pct.toFixed(1) + '%;background:var(--pg-' + sp + ')"></span></span><b>' + Math.round(pct) + '%</b></div>';
        }).join("") + '</div>';
    }).join("");
  }

  var lastSide = 0, lastCharts = 0;
  // The banner and the large graph are on both tabs, the detailed charts only under Charts.
  function drawCharts(C){
    renderScene(C); renderMoments(); drawBig(C);
    if(tab === "charts"){ drawSeries(C); drawPhase(C); renderDeaths(); }
    dirtyCharts = false;
  }
  function drawAll(){
    var C = colors();
    settle(0); renderSide();
    if(tab === "map"){ drawMap(C); if(replay) drawReplay(0); }
    if(showsGraph()) drawCharts(C);
  }

  /* ---- Loop ---- */
  function visible(){ return root.offsetParent !== null && !document.hidden; }
  function frame(now){
    requestAnimationFrame(frame);
    var dt = lastFrame ? Math.min(0.1, (now - lastFrame) / 1000) : 0; lastFrame = now;
    if(!visible()) return;
    var C = null;
    if(ff){ runFF(); }
    else if(search !== null) runSearch();
    else if(playing){
      acc += dt * speed;
      var t0 = performance.now();
      while(acc >= DT && performance.now() - t0 < 14){ advance(); acc -= DT; dirtyCharts = true; }
      if(acc > DT * 8) acc = 0; // can't keep up: drop time rather than spiral
    }
    if(tab === "map" && replay && replay.at < (replay.kill.path.length - 1) * DT + 1) drawReplay(dt);
    if(tab === "map" && (playing || ff || moving)){ C = colors(); settle(dt); moveCamera(dt); drawMap(C); }
    if(now - lastSide > 200){ lastSide = now; renderSide(); }
    if(showsGraph() && dirtyCharts && now - lastCharts > (ff ? 120 : 400)){
      lastCharts = now; drawCharts(C || colors());
    }
  }

  /* ---- Background runs (batch and sweep) ---- */
  // Workers run their own copy of the simulation core, built from its source.
  var WORKER_SRC = "var K=(" + ecoCore.toString() + ")();onmessage=function(e){var d=e.data;postMessage({r:K.runSummary(d.params,d.seed,d.T)});};";
  var workerUrl = null;
  function runJobs(jobs, onResult, onDone){
    var queue = jobs.slice(), job = {cancelled: false, done: 0, total: jobs.length, workers: []}, finished = false;
    function finish(){ if(finished) return; finished = true; job.workers.forEach(function(w){ w.terminate(); }); onDone(); }
    function fallback(){
      // No workers available here: run on the page in small slices.
      job.workers.forEach(function(w){ w.terminate(); }); job.workers = [];
      (function nextJob(){
        if(job.cancelled) return;
        var j = queue.shift(); if(!j){ finish(); return; }
        var p = clone(j.params); p.world.seed = j.seed;
        var s = createSim(p);
        (function slice(){
          if(job.cancelled) return;
          var t0 = performance.now();
          var gone = function(){ return SPECIES.some(function(sp){ return s.extinct[sp] !== null; }); };
          while(s.t < j.T && !gone() && performance.now() - t0 < 12) step(s);
          if(s.t < j.T && !gone()){ setTimeout(slice, 0); return; }
          job.done++; onResult(j, summarize(s, j.T)); setTimeout(nextJob, 0);
        })();
      })();
    }
    var n = Math.max(1, Math.min(6, (navigator.hardwareConcurrency || 4) - 1, jobs.length));
    try {
      if(!workerUrl) workerUrl = URL.createObjectURL(new Blob([WORKER_SRC], {type: "text/javascript"}));
      for(var i = 0; i < n; i++) job.workers.push(new Worker(workerUrl));
    } catch(err){ fallback(); return job; }
    var anyResult = false, busy = 0;
    function feed(w){
      if(job.cancelled) return;
      var j = queue.shift();
      if(!j){ if(busy === 0) finish(); return; }
      w.job = j; busy++;
      w.postMessage({params: j.params, seed: j.seed, T: j.T});
    }
    job.workers.forEach(function(w){
      w.onmessage = function(e){ anyResult = true; busy--; job.done++; onResult(w.job, e.data.r); feed(w); };
      w.onerror = function(ev){
        if(ev && ev.preventDefault) ev.preventDefault();
        if(anyResult || job.cancelled) return;
        // Workers blocked (e.g. by the page's security policy): put their jobs back and run on the page.
        job.workers.forEach(function(x){ if(x.job){ queue.unshift(x.job); x.job = null; } });
        busy = 0; fallback();
      };
      feed(w);
    });
    return job;
  }
  function progressHtml(job, t0, label){
    var pct = job.total ? job.done / job.total * 100 : 0, secs = (performance.now() - t0) / 1000;
    var eta = job.done ? secs / job.done * (job.total - job.done) : 0;
    return '<div class="pg-progress"><span class="m"><span style="width:' + pct.toFixed(1) + '%"></span></span><span>' + label + ' ' + job.done + ' of ' + job.total + ' runs' +
      (job.done && job.done < job.total ? ', about ' + Math.max(1, Math.round(eta)) + ' s left' : '') + '</span></div>';
  }
  function durLabel(T){ for(var i = 0; i < DURATIONS.length; i++) if(DURATIONS[i][0] === T) return DURATIONS[i][1]; return fmtT(T); }
  function fmtMin(s){ return s >= 3600 ? (s/3600).toFixed(1).replace(/\.0$/, "") + " h" : Math.round(s/60) + " min"; }
  function median(a){ if(!a.length) return null; var b = a.slice().sort(function(x, y){ return x - y; }); var m = b.length >> 1; return b.length % 2 ? b[m] : (b[m-1] + b[m]) / 2; }
  function outcome(r){
    var bits = [];
    if(r.survived) bits.push("All alive at " + fmtT(r.T));
    else SPECIES.forEach(function(sp){ if(r.extinct[sp] !== null) bits.push(DEF[sp].name + " died out at " + fmtT(r.extinct[sp])); });
    if(r.capHits) bits.push("cap stopped " + r.capHits + " births");
    return bits.join(", ");
  }
  function cycleText(r){
    if(!r.survived) return "–";
    return r.period.kind === "cycle" ? "about " + fmtMin(r.period.period) : r.period.kind === "steady" ? "steady" : "run longer to measure";
  }
  function range(st){ return Math.round(st.min) + "–" + Math.round(st.max); }
  function staleNote(id){ return '<p class="pg-stale" id="' + id + '" hidden>Settings have changed since this ran; the results below are for the settings at that time.</p>'; }
  // Shows each result's note when the settings differ from those it ran with. The seed doesn't count, since these runs
  // use seeds of their own, and neither does the setting a sweep changes.
  function updateStale(){
    var differs = function(ranWith, g, k){
      var cur = clone(params); cur.world.seed = ranWith.world.seed;
      if(g) cur[g][k] = ranWith[g][k];
      return JSON.stringify(ranWith) !== JSON.stringify(cur);
    };
    if($("pg-bstale")) $("pg-bstale").hidden = !differs(batch.params);
    if($("pg-swstale")) $("pg-swstale").hidden = !differs(sweep.params, sweep.g, sweep.f[0]);
  }

  // Batch, optionally against a second setup on the same seeds.
  var batch = null, batchJob = null;
  function renderCompareOptions(){
    var sel = $("pg-bcmp"); if(!sel) return;
    var cur = sel.value;
    sel.innerHTML = '<option value="">Nothing</option><option value="@defaults">Default settings</option>' +
      Object.keys(presets).sort().map(function(n){ return '<option value="' + escH(n) + '">Preset: ' + escH(n) + '</option>'; }).join("");
    if(cur && Array.prototype.some.call(sel.options, function(o){ return o.value === cur; })) sel.value = cur;
  }
  // False when every species is switched off or starts at 0: nothing can die out, so every run would count as a success.
  function hasAnimals(p){ return SPECIES.some(function(sp){ return p[sp].on !== 0 && p[sp].start > 0; }); }
  function runBatch(){
    if(batchJob){ batchJob.cancelled = true; batchJob.workers.forEach(function(w){ w.terminate(); }); batchJob = null; $("pg-brun").textContent = "Run batch"; $("pg-bprog").innerHTML = ""; renderBatch(); return; }
    var n = +$("pg-bseeds").value, T = +$("pg-bdur").value, jobs = [], cmp = $("pg-bcmp").value;
    var other = cmp === "@defaults" ? mergeParams(DEFAULTS) : cmp && presets[cmp] ? mergeParams(presets[cmp]) : null;
    if(!hasAnimals(params) || (other && !hasAnimals(other))){ batch = null; $("pg-bout").innerHTML = '<p class="pg-stale">No species is switched on in ' + (hasAnimals(params) ? escH(cmp) : "these settings") + ', so there is nothing to test.</p>'; return; }
    batch = {params: clone(params), T: T, n: n, results: [], other: other, otherName: cmp === "@defaults" ? "Default settings" : cmp, resultsB: []};
    for(var i = 1; i <= n; i++){
      jobs.push({params: batch.params, seed: i, T: T, set: "A"});
      if(other) jobs.push({params: other, seed: i, T: T, set: "B"});
    }
    var t0 = performance.now();
    $("pg-brun").textContent = "Stop";
    batchJob = runJobs(jobs, function(j, r){
      (j.set === "B" ? batch.resultsB : batch.results).push(r);
      $("pg-bprog").innerHTML = progressHtml(batchJob, t0, "Ran");
      renderBatch();
    }, function(){
      batchJob = null; $("pg-brun").textContent = "Run batch"; $("pg-bprog").innerHTML = ""; renderBatch();
      announce("Batch finished: every species alive in " + rate(batch.results) + "% of seeds.");
    });
    $("pg-bprog").innerHTML = progressHtml(batchJob, t0, "Ran");
    renderBatch();
  }
  // The range the true share of surviving seeds likely lies in (Wilson's 95% interval), as [low, high] from 0 to 1.
  // Few runs give a wide range: 12 of 12 can come from settings that fail on one seed in five.
  function likelyRange(ok, n){
    var z = 1.96, z2 = z*z, p = ok / n, mid = (p + z2 / (2*n)) / (1 + z2/n);
    var half = z * Math.sqrt(p*(1-p)/n + z2 / (4*n*n)) / (1 + z2/n);
    return [Math.max(0, mid - half), Math.min(1, mid + half)];
  }
  function rangeText(ok, n){ var r = likelyRange(ok, n); return Math.round(r[0] * 100) + "–" + Math.round(r[1] * 100) + "%"; }
  function survivors(rs){ return rs.filter(function(r){ return r.survived; }).length; }
  function rate(rs){ return rs.length ? Math.round(survivors(rs) / rs.length * 100) : 0; }
  function renderBatch(){
    if(!batch){ return; }
    var bySeedB = {}, cmp = !!batch.other; batch.resultsB.forEach(function(r){ bySeedB[r.seed] = r; });
    // A comparison only counts the seeds that both setups have finished.
    var rs = batch.results.filter(function(r){ return !cmp || bySeedB[r.seed]; }).sort(function(a, b){ return a.seed - b.seed; });
    if(!rs.length){
      $("pg-bout").innerHTML = '<p class="pg-small">' + (batchJob ? "Waiting for the first result." : "Stopped before " + (cmp ? "both setups had finished a seed" : "any run finished") + ", so there is no result.") + '</p>';
      return;
    }
    var rsB = rs.map(function(r){ return bySeedB[r.seed]; }), ok = rs.filter(function(r){ return r.survived; });
    var periods = ok.filter(function(r){ return r.period.kind === "cycle"; }).map(function(r){ return r.period.period; });
    var exText = SPECIES.map(function(sp){ var n = rs.filter(function(r){ return r.extinct[sp] !== null; }).length; return n ? DEF[sp].name.toLowerCase() + " in " + n : ""; }).filter(Boolean);
    var shown = SPECIES.filter(function(sp){ return batch.params[sp].on !== 0 && batch.params[sp].start > 0; });
    var med = median(periods);
    var head = cmp
      ? '<p class="pg-head">Every species alive for ' + durLabel(batch.T) + ': <span class="big">' + rate(rs) + '%</span> with these settings, <span class="big">' + rate(rsB) + '%</span> with ' + escH(batch.otherName) + '</p>'
      : '<p class="pg-head"><span class="big">' + rate(rs) + '%</span> of seeds keep every species alive for ' + durLabel(batch.T) + (batch.params.rules.droughts && batch.params.world.droughtAt > 0 && batch.params.world.droughtAt < batch.T ? ', with droughts from ' + fmtT(batch.params.world.droughtAt) : '') + '</p>';
    var likely = cmp
      ? '<p class="pg-small">On many more seeds, likely ' + rangeText(ok.length, rs.length) + ' with these settings and ' + rangeText(survivors(rsB), rsB.length) + ' with ' + escH(batch.otherName) + '. If the ranges overlap a lot, the difference may be chance; more seeds narrow them.</p>'
      : '<p class="pg-small">On many more seeds, likely ' + rangeText(ok.length, rs.length) + '. More seeds narrow the range.</p>';
    var html = staleNote("pg-bstale") + head + likely +
      '<p class="pg-small">' + ok.length + ' of ' + rs.length + ' runs' + (rs.length < batch.n ? ' so far (' + batch.n + ' planned)' : '') +
      '. ' + (exText.length ? 'Died out: ' + exText.join(", ") + '.' : 'No species died out.') + (med ? ' Typical cycle where measurable: about ' + fmtMin(med) + '.' : '') +
      (cmp ? ' Both setups ran on the same seeds.' : ' Species columns give the lowest and highest count in the second half of each run.') + '</p>' +
      '<div class="pg-scroll"><table class="pg-table"><thead><tr><th class="n">Seed</th><th>Outcome</th>' + (cmp ? '<th>' + escH(batch.otherName) + '</th>' : shown.map(function(sp){ return '<th class="n">' + DEF[sp].name + '</th>'; }).join("") + '<th>Cycle</th>') + '<th></th></tr></thead><tbody>' +
      rs.map(function(r){
        var row = '<tr class="' + (r.survived ? "" : "bad") + '"><td class="n">' + r.seed + '</td><td>' + escH(outcome(r)) + '</td>' +
          (cmp ? '<td>' + escH(outcome(bySeedB[r.seed])) + '</td>' : shown.map(function(sp){ return '<td class="n">' + range(r[sp]) + '</td>'; }).join("") + '<td>' + cycleText(r) + '</td>') +
          '<td><button class="btn" data-watch="' + r.seed + '" title="Load this seed into the live view, with the settings this batch ran">Watch</button></td></tr>';
        if(!r.survived && r.story) row += '<tr class="pg-story"><td></td><td colspan="' + (cmp ? 3 : shown.length + 3) + '">' + escH(r.story) + '</td></tr>';
        return row;
      }).join("") + '</tbody></table></div>';
    $("pg-bout").innerHTML = html;
    updateStale();
  }

  // Sweep
  var SWEEPABLE = [];
  WORLD_FIELDS.forEach(function(f){ SWEEPABLE.push(["world", f, "World"]); });
  ENV_FIELDS.forEach(function(f){ SWEEPABLE.push(["world", f, "Environment"]); });
  SPECIES.forEach(function(sp){ SPECIES_FIELDS.forEach(function(f){ if(f[0] in DEFAULTS[sp]) SWEEPABLE.push([sp, f, DEF[sp].name]); }); });
  function sweepField(){ var v = $("pg-swparam").value.split("."); return SWEEPABLE.filter(function(x){ return x[0] === v[0] && x[1][0] === v[1]; })[0]; }
  function snap(v, f){ var st = f[4]; v = Math.max(f[2], Math.min(f[3], Math.round(v / st) * st)); return +v.toFixed(st < 1 ? 2 : 0); }
  function sweepDefaults(){
    var sf = sweepField(), f = sf[1], v = params[sf[0]][f[0]];
    $("pg-swfrom").value = snap(v * 0.5, f); $("pg-swto").value = snap(v * 1.5, f);
    $("pg-swfrom").step = $("pg-swto").step = f[4];
  }
  function renderSweepOptions(){
    var groups = {};
    SWEEPABLE.forEach(function(x){ (groups[x[2]] = groups[x[2]] || []).push(x); });
    $("pg-swparam").innerHTML = Object.keys(groups).map(function(g){
      return '<optgroup label="' + g + '">' + groups[g].map(function(x){ return '<option value="' + x[0] + "." + x[1][0] + '">' + escH(x[1][1]) + '</option>'; }).join("") + '</optgroup>';
    }).join("");
    $("pg-swparam").value = "fox.hunger"; sweepDefaults();
  }
  // After setting one litter size of a species, moves the other one if needed, so the smallest is never above the largest.
  function fitLitter(s, changed){
    if(changed === "litterMin") s.litterMax = Math.max(s.litterMax, s.litterMin);
    if(changed === "litterMax") s.litterMin = Math.min(s.litterMin, s.litterMax);
  }
  var sweep = null, sweepJob = null, swHover = -1;
  function runSweep(){
    if(sweepJob){ sweepJob.cancelled = true; sweepJob.workers.forEach(function(w){ w.terminate(); }); sweepJob = null; $("pg-swrun").textContent = "Run sweep"; $("pg-swprog").innerHTML = ""; renderSweep(); return; }
    var sf = sweepField(), f = sf[1];
    var a = snap(+$("pg-swfrom").value, f), b = snap(+$("pg-swto").value, f), n = +$("pg-swn").value, S = +$("pg-swseeds").value, T = +$("pg-swdur").value;
    if(!isFinite(a) || !isFinite(b) || a === b){ $("pg-swout").innerHTML = '<p class="pg-stale">Pick two different values for From and To.</p>'; return; }
    if(!hasAnimals(params)){ sweep = null; $("pg-swout").innerHTML = '<p class="pg-stale">No species is switched on in these settings, so there is nothing to test.</p>'; return; }
    if(a > b){ var tmp = a; a = b; b = tmp; }
    var values = [];
    for(var i = 0; i < n; i++){ var v = snap(a + (b - a) * i / (n - 1), f); if(values.indexOf(v) < 0) values.push(v); }
    var base = clone(params), jobs = [];
    sweep = {params: base, g: sf[0], f: f, label: sf[2] + ": " + f[1], values: values, S: S, T: T, results: {}, now: base[sf[0]][f[0]]};
    values.forEach(function(v){
      var p = clone(base); p[sf[0]][f[0]] = v;
      fitLitter(p[sf[0]], f[0]);
      sweep.results[v] = [];
      for(var s = 1; s <= S; s++) jobs.push({params: p, seed: s, T: T, value: v});
    });
    var t0 = performance.now();
    $("pg-swrun").textContent = "Stop";
    sweepJob = runJobs(jobs, function(j, r){
      sweep.results[j.value].push(r);
      $("pg-swprog").innerHTML = progressHtml(sweepJob, t0, "Ran");
      renderSweep();
    }, function(){ sweepJob = null; $("pg-swrun").textContent = "Run sweep"; $("pg-swprog").innerHTML = ""; renderSweep(); announce("Sweep finished."); });
    $("pg-swprog").innerHTML = progressHtml(sweepJob, t0, "Ran");
    renderSweep();
  }
  function sweepRows(){
    return sweep.values.map(function(v){
      var rs = sweep.results[v], ok = rs.filter(function(r){ return r.survived; });
      var per = median(ok.filter(function(r){ return r.period.kind === "cycle"; }).map(function(r){ return r.period.period; }));
      var row = {v: v, n: rs.length, ok: ok.length, rate: rs.length ? ok.length / rs.length : null, period: per, mean: {}, ex: {}};
      SPECIES.forEach(function(sp){
        row.mean[sp] = ok.length ? Math.round(ok.reduce(function(sum, r){ return sum + r[sp].mean; }, 0) / ok.length) : null;
        row.ex[sp] = rs.filter(function(r){ return r.extinct[sp] !== null; }).length;
      });
      return row;
    });
  }
  function renderSweep(){
    if(!sweep) return;
    var rows = sweepRows(), ran = rows.reduce(function(sum, r){ return sum + r.n; }, 0), planned = rows.length * sweep.S;
    // The values run one after another, so the highest is only known once every value has run all its seeds.
    var best = ran < planned ? null : rows.slice().sort(function(a, b){ return b.rate - a.rate || Math.abs(a.v - sweep.now) - Math.abs(b.v - sweep.now); })[0];
    var fv = function(v){ return fmtV(v, sweep.f[4]); };
    var html = staleNote("pg-swstale") +
      (best ? '<p class="pg-head">' + escH(sweep.label) + ': highest at ' + fv(best.v) + ', <span class="big">' + Math.round(best.rate * 100) + '%</span> of seeds keep every species alive</p>' : '') +
      (!best && !sweepJob ? '<p class="pg-small">Stopped after ' + ran + ' of ' + planned + ' runs, so the highest value is not known.</p>' : '') +
      '<p class="pg-small">Now set to ' + fv(sweep.now) + '. ' + sweep.S + ' seeds per value, ' + durLabel(sweep.T) + ' each. The bars show the range each value likely has on many more seeds; if two overlap a lot, the difference may be chance.</p>' +
      '<div class="pg-swfig"><canvas id="pg-sw" aria-label="Share of seeds where every species survives, for each value"></canvas><div class="pg-tip" id="pg-swtip" hidden></div></div>' +
      '<div class="pg-scroll"><table class="pg-table"><thead><tr><th class="n">Value</th><th class="n">All survive</th><th class="n">Likely range</th><th>Died out</th>' + SPECIES.filter(function(sp){ return sweep.params[sp].on !== 0 && sweep.params[sp].start > 0; }).map(function(sp){ return '<th class="n">Mean ' + DEF[sp].name.toLowerCase() + '</th>'; }).join("") + '<th>Cycle</th><th></th></tr></thead><tbody>' +
      rows.map(function(r){
        var died = SPECIES.filter(function(sp){ return r.ex[sp]; }).map(function(sp){ return DEF[sp].name.toLowerCase() + " " + r.ex[sp]; }).join(", ");
        return '<tr><td class="n">' + fv(r.v) + (r.v === sweep.now ? ' (now)' : '') + '</td><td class="n">' + (r.n ? r.ok + ' of ' + r.n : '…') + '</td><td class="n">' + (r.n ? rangeText(r.ok, r.n) : '') + '</td><td>' + (r.n ? (died || 'none') : '') + '</td>' +
          SPECIES.filter(function(sp){ return sweep.params[sp].on !== 0 && sweep.params[sp].start > 0; }).map(function(sp){ return '<td class="n">' + (r.mean[sp] == null ? '–' : r.mean[sp]) + '</td>'; }).join("") +
          '<td>' + (r.period ? 'about ' + fmtMin(r.period) : '–') + '</td>' +
          '<td>' + (r.v === sweep.now ? '' : '<button class="btn" data-use="' + r.v + '" title="Set this value in the settings">Use</button>') + '</td></tr>';
      }).join("") + '</tbody></table></div>';
    $("pg-swout").innerHTML = html;
    updateStale();
    drawSweep();
  }
  function drawSweep(){
    var c = $("pg-sw"); if(!c || !sweep || tab !== "tests") return;
    var C = colors(), g = prep(c, 220), ctx = g.ctx, rows = sweepRows();
    var narrow = g.w < 520, L = 44, R = 16, T = 12, B = 30, W = g.w - L - R, H = g.h - T - B;
    var lo = sweep.values[0], hi = sweep.values[sweep.values.length - 1];
    var X = function(v){ return L + (hi === lo ? W/2 : (v - lo) / (hi - lo) * W); }, Y = function(p){ return T + H - p * H; };
    ctx.font = "12px " + getComputedStyle(root).fontFamily;
    ctx.strokeStyle = C.line; ctx.fillStyle = C.muted; ctx.lineWidth = 1;
    [0, 0.5, 1].forEach(function(p){
      var y = Math.round(Y(p)) + 0.5; ctx.beginPath(); ctx.moveTo(L, y); ctx.lineTo(L + W, y); ctx.stroke();
      ctx.textAlign = "right"; ctx.textBaseline = "middle"; ctx.fillText(Math.round(p * 100) + "%", L - 6, y);
    });
    var every = narrow ? Math.ceil(sweep.values.length / 4) : 1;
    sweep.values.forEach(function(v, i){
      if(i % every && i !== sweep.values.length - 1) return;
      ctx.textAlign = i === 0 ? "left" : i === sweep.values.length - 1 ? "right" : "center"; ctx.textBaseline = "top";
      ctx.fillText(fmtV(v, sweep.f[4]), X(v), T + H + 8);
    });
    if(sweep.now >= lo && sweep.now <= hi){
      var nx = Math.round(X(sweep.now)) + 0.5;
      ctx.strokeStyle = C.muted; ctx.setLineDash([3, 3]); ctx.beginPath(); ctx.moveTo(nx, T); ctx.lineTo(nx, T + H); ctx.stroke(); ctx.setLineDash([]);
      ctx.textAlign = nx > L + W - 30 ? "right" : "left"; ctx.textBaseline = "top"; ctx.fillText("now", nx + (nx > L + W - 30 ? -4 : 4), T);
    }
    var pts = rows.filter(function(r){ return r.n; });
    // The likely range of each value, behind the line.
    ctx.strokeStyle = C.muted; ctx.globalAlpha = 0.45; ctx.lineWidth = 6;
    pts.forEach(function(r){ var lr = likelyRange(r.ok, r.n); ctx.beginPath(); ctx.moveTo(X(r.v), Y(lr[0])); ctx.lineTo(X(r.v), Y(lr[1])); ctx.stroke(); });
    ctx.globalAlpha = 1;
    ctx.strokeStyle = C.ink; ctx.lineWidth = 2; ctx.lineJoin = "round"; ctx.beginPath();
    pts.forEach(function(r, i){ var x = X(r.v), y = Y(r.rate); if(i) ctx.lineTo(x, y); else ctx.moveTo(x, y); });
    ctx.stroke();
    pts.forEach(function(r){
      ctx.fillStyle = C.ink; ctx.strokeStyle = C.surface; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(X(r.v), Y(r.rate), r.v === swHover ? 6 : 4.5, 0, Math.PI*2); ctx.fill(); ctx.stroke();
    });
    sweep.geom = {X: X, Y: Y};
  }
  root.addEventListener("pointermove", function(e){
    var c = $("pg-sw"); if(!c || e.target !== c || !sweep || !sweep.geom) return;
    var r = c.getBoundingClientRect(), x = e.clientX - r.left, rows = sweepRows().filter(function(q){ return q.n; }), best = null, bd = 1e9;
    rows.forEach(function(q){ var d = Math.abs(sweep.geom.X(q.v) - x); if(d < bd){ bd = d; best = q; } });
    var tip = $("pg-swtip");
    if(!best || bd > 40){ tip.hidden = true; if(swHover !== -1){ swHover = -1; drawSweep(); } return; }
    tip.innerHTML = '<b>' + fmtV(best.v, sweep.f[4]) + '</b><br>All survive in ' + best.ok + ' of ' + best.n + ' seeds<br>Likely range ' + rangeText(best.ok, best.n) + (best.period ? '<br>Cycle about ' + fmtMin(best.period) : '');
    tip.hidden = false;
    var px = sweep.geom.X(best.v) + 12; if(px + tip.offsetWidth > r.width) px = sweep.geom.X(best.v) - tip.offsetWidth - 12;
    tip.style.left = Math.max(0, px) + "px"; tip.style.top = Math.max(0, sweep.geom.Y(best.rate) - 50) + "px";
    if(swHover !== best.v){ swHover = best.v; drawSweep(); }
  });
  root.addEventListener("pointerout", function(e){ if(e.target && e.target.id === "pg-sw"){ $("pg-swtip").hidden = true; if(swHover !== -1){ swHover = -1; drawSweep(); } } });

  // Clicking an experiment starts the world. One opened from a link leaves it as it is: paused for visitors who ask for
  // reduced motion, running for the rest.
  function runExperiment(id, fromLink){
    var x = EXPERIMENTS.filter(function(e){ return e.id === id; })[0];
    if(id === "drought"){ sim.manualDrought = sim.t + params.world.droughtLength; dirtyCharts = true; showNote(x.label, x.watch, id); }
    else {
      var p = mergeParams(DEFAULTS);
      if(x.change) x.change(p);
      replaceParams(p, x.label + ": new world from the default settings", x.watch, id);
    }
    if(!playing && !fromLink) setPlaying(true);
    openExperiments(false); showTab("map"); renderSide();
  }

  /* ---- Events ---- */
  root.addEventListener("click", function(e){
    var b = e.target.closest("button"); if(!b || !root.contains(b)) return;
    if(b.id === "pg-play"){ setPlaying(!playing); return; }
    if(b.id === "pg-step"){ for(var i = 0; i < 1 / DT; i++) advance(); dirtyCharts = true; drawAll(); return; }
    if(b.dataset.speed){ speed = +b.dataset.speed; root.querySelectorAll("[data-speed]").forEach(function(x){ x.setAttribute("aria-pressed", x === b); }); return; }
    if(b.id === "pg-ff"){ startFF(); return; }
    if(b.id === "pg-nextkill"){
      if(search !== null){ stopSearch(""); return; }
      cancelFF(); search = sim.t + 60; b.textContent = "Stop"; $("pg-killmsg").textContent = ""; return;
    }
    if(b.dataset.kill){ var kl = sim.killLog.filter(function(k){ return k.byId + ":" + k.id === b.dataset.kill; })[0]; if(kl) startReplay(kl); return; }
    if(b.id === "pg-again"){ startReplay(replay.kill); return; }
    if(b.id === "pg-stageclose"){ closeReplay(); renderKills(); $("pg-nextkill").focus(); return; }
    if(b.dataset.tab){ showTab(b.dataset.tab); return; }
    if(b.id === "pg-expopen"){ openExperiments($("pg-exps").hidden); return; }
    if(b.id === "pg-noteclose"){ $("pg-expnote").hidden = true; $("pg-expopen").focus(); return; }
    if(b.dataset.exp){ runExperiment(b.dataset.exp); $("pg-expopen").focus(); return; }
    if(b.dataset.zoom){
      // At 1× the whole map is in view, so there is nothing left to follow.
      if(b.dataset.zoom === "1"){ following = false; zoomBefore = null; }
      setZoom(+b.dataset.zoom); drawAll(); return;
    }
    if(b.dataset.focus !== undefined){ if(tab !== "charts") showTab("map"); setFocusSp(b.dataset.focus); return; }
    if(b.dataset.moment){ goToMoment(b.dataset.moment); return; }
    if(b.dataset.graph){ graph = b.dataset.graph; root.querySelectorAll("[data-graph]").forEach(function(x){ x.setAttribute("aria-pressed", x === b); }); drawBig(colors()); return; }
    if(b.id === "pg-marks"){ showMarks = !showMarks; b.setAttribute("aria-pressed", showMarks); b.className = showMarks ? "" : "off"; drawMap(colors()); return; }
    if(b.dataset.plants){ showPlants = !showPlants; renderLegend(); drawMap(colors()); return; }
    if(b.id === "pg-drought"){ sim.manualDrought = sim.t + params.world.droughtLength; dirtyCharts = true; renderSide(); return; }
    if(b.id === "pg-brun"){ runBatch(); return; }
    if(b.id === "pg-swrun"){ runSweep(); return; }
    if(b.dataset.watch && batch){
      var wp = clone(batch.params); wp.world.seed = +b.dataset.watch;
      replaceParams(wp, "Watching seed " + b.dataset.watch + " with the settings the batch ran", "");
      showTab("map"); root.scrollIntoView(); $("pg-play").focus(); return;
    }
    if(b.id === "pg-restore" && undoParams){
      var back = undoParams; undoParams = null; ownSettings = true; setParams(back, true); showNote("Your settings are back, in a new world.", ""); return;
    }
    if(b.id === "pg-add"){ addFromCard(); return; }
    if(b.id === "pg-pick"){ pickNext(); return; }
    if(b.id === "pg-unpick"){ select(null); $("pg-pick").focus(); return; }
    if(b.id === "pg-follow"){ follow(!following); drawAll(); return; }
    if(b.dataset.use && sweep){
      var up = clone(params), uv = +b.dataset.use; up[sweep.g][sweep.f[0]] = uv; fitLitter(up[sweep.g], sweep.f[0]);
      setParams(up, sweep.f[5]); settingsEdited(); sweep.now = uv; renderSweep(); return;
    }
    if(b.id === "pg-reset"){ newWorld(); return; }
    if(b.id === "pg-save"){
      var name = $("pg-name").value.trim(); if(!name){ $("pg-name").focus(); return; }
      if(presets[name] && !window.confirm("Replace the saved preset “" + name + "” with the current settings?")) return;
      presets[name] = clone(params); lsSet(LS_PRESETS, presets); renderPresets(); $("pg-presel").value = name; $("pg-name").value = ""; return;
    }
    if(b.id === "pg-load"){ var n = $("pg-presel").value; if(presets[n]) replaceParams(presets[n], "Preset “" + n + "” loaded in a new world", "", null, true); return; }
    if(b.id === "pg-del"){
      var n2 = $("pg-presel").value;
      if(presets[n2] && window.confirm("Delete the saved preset “" + n2 + "”?")){ delete presets[n2]; lsSet(LS_PRESETS, presets); renderPresets(); }
      return;
    }
    if(b.id === "pg-defaults"){ replaceParams(DEFAULTS, "Back to defaults: new world with the default settings", ""); return; }
    if(b.id === "pg-copy"){
      var txt = $("pg-json").value;
      var ok = function(){ $("pg-jsonmsg").textContent = "Copied."; };
      try { navigator.clipboard.writeText(txt).then(ok, function(){ $("pg-json").select(); $("pg-jsonmsg").textContent = "Selected: press Ctrl+C to copy."; }); }
      catch(err){ $("pg-json").select(); $("pg-jsonmsg").textContent = "Selected: press Ctrl+C to copy."; }
      return;
    }
    if(b.id === "pg-code"){
      var code = setupCode(params);
      var okc = function(){ $("pg-jsonmsg").textContent = "Setup code copied."; };
      var fail = function(){ $("pg-json").value = code; $("pg-json").select(); $("pg-jsonmsg").textContent = "Code shown above: press Ctrl+C to copy."; };
      try { navigator.clipboard.writeText(code).then(okc, fail); } catch(err){ fail(); }
      return;
    }
    if(b.id === "pg-apply"){
      try {
        replaceParams(parseSetup($("pg-json").value), "Pasted settings loaded in a new world", "", null, true); $("pg-jsonmsg").textContent = "Loaded into a new world.";
      } catch(err){ $("pg-jsonmsg").textContent = err && err.message === "version" ? "That setup code is from a different version of the playground." : "That isn’t valid JSON or a setup code."; }
      return;
    }
    if(b.id === "pg-link"){ copyText(linkFor("setup=" + encodeURIComponent(setupCode(params))), "Link copied: it opens these settings."); return; }
    if(b.id === "pg-explink"){ copyText(linkFor("exp=" + b.dataset.linkExp), "Link copied: it opens this experiment."); return; }
  });
  // Arrow keys move between tabs, as in any tab list; Escape or a click elsewhere closes the experiments.
  root.addEventListener("keydown", function(e){
    if(e.key === "Escape" && !$("pg-exps").hidden){ openExperiments(false); $("pg-expopen").focus(); return; }
    if(!e.target.dataset.tab) return;
    var k = TABS.findIndex(function(t){ return t[0] === tab; }), n = TABS.length;
    var to = e.key === "ArrowRight" ? (k + 1) % n : e.key === "ArrowLeft" ? (k + n - 1) % n : e.key === "Home" ? 0 : e.key === "End" ? n - 1 : -1;
    if(to < 0) return;
    e.preventDefault(); showTab(TABS[to][0]); $("pg-tab-" + TABS[to][0]).focus();
  });
  document.addEventListener("pointerdown", function(e){ if(!$("pg-exps").hidden && !$("pg-exps").contains(e.target) && !$("pg-expopen").contains(e.target)) openExperiments(false); });
  root.addEventListener("input", function(e){
    var el = e.target;
    if(el.type === "range" && el.dataset.g){
      var g = el.dataset.g, k = el.dataset.k, v = +el.value;
      params[g][k] = v;
      if(k === "litterMin" && params[g].litterMax < v){ params[g].litterMax = v; var mxEl = $("pg-f-" + g + "-litterMax"); if(mxEl){ mxEl.value = v; $("pg-f-" + g + "-litterMax-o").textContent = v; } }
      if(k === "litterMax" && params[g].litterMin > v){ params[g].litterMin = v; var mnEl = $("pg-f-" + g + "-litterMin"); if(mnEl){ mnEl.value = v; $("pg-f-" + g + "-litterMin-o").textContent = v; } }
      var f = (g === "world" ? ALL_WORLD : SPECIES_FIELDS).filter(function(x){ return x[0] === k; })[0];
      $(el.id + "-o").textContent = fmtV(v, f[4]);
      el.parentNode.classList.toggle("changed", v !== DEFAULTS[g][k]);
      settingsEdited(); applyLive();
      updateChangedCounts(); updatePending();
    }
  });
  root.addEventListener("change", function(e){
    if(e.target.dataset && e.target.dataset.rule){
      var rk = e.target.dataset.rule;
      params.rules[rk] = e.target.checked ? 1 : 0;
      e.target.parentNode.classList.toggle("changed", params.rules[rk] !== DEFAULTS.rules[rk]);
      settingsEdited(); applyLive();
      updateChangedCounts();
      return;
    }
    if(e.target.id === "pg-explain"){ $("pg-params").classList.toggle("explain", e.target.checked); return; }
    if(e.target.id === "pg-swparam"){ sweepDefaults(); return; }
    if(e.target.id === "pg-range" || e.target.id === "pg-share"){ drawBig(colors()); return; }
    if(e.target.id === "pg-overlay"){ drawMap(colors()); return; }
    if(e.target.dataset && e.target.dataset.on){
      var osp = e.target.dataset.on; params[osp].on = e.target.checked ? 1 : 0;
      e.target.parentNode.classList.toggle("changed", params[osp].on !== DEFAULTS[osp].on);
      settingsEdited();
      updateChangedCounts(); updatePending();
      return;
    }
    if(e.target.id === "pg-seed"){
      var v = Math.max(1, Math.min(99999, Math.round(+e.target.value) || 1));
      e.target.value = v; params.world.seed = v; settingsEdited();
      e.target.parentNode.classList.toggle("changed", v !== DEFAULTS.world.seed);
      updateChangedCounts(); updatePending();
    }
  });
  var ro = new ResizeObserver(function(){ sizeMap(); drawAll(); drawSweep(); });
  ro.observe($("pg-main"));

  // On a phone-width screen the whole map at 1× leaves faces too small to tell apart, so it starts at 2×.
  if(root.clientWidth < 520){ zoom = 2; root.querySelectorAll("[data-zoom]").forEach(function(x){ x.setAttribute("aria-pressed", x.dataset.zoom === "2"); }); }
  setPlaying(playing);
  renderParams(); renderPresets(); renderSweepOptions(); renderPops(); renderLegend(); renderAddOptions(); sizeMap(); drawAll();
  openFromLink(); window.addEventListener("hashchange", openFromLink);
  requestAnimationFrame(frame);
  root.__pg = {sim: function(){ return sim; }};
  return root.__pg;
}

window.EcoPlayground = {mount: mount};
})();
