/* EcoSim ecosystem playground: page and charts.
   Part of EcoSim by Enrique Gonzalez Rodriguez, https://github.com/Keryen/Ecosystem-Sim
   License: not chosen yet; until one is added, all rights are reserved.

   Needs core.js loaded first. Call EcoPlayground.mount(element, {autoplay: true}) to build the playground inside an
   element. Colours come from CSS custom properties (--bg, --ink, --muted, --surface, --sunk, --line, --water,
   --warn, --dusk) that the host page defines for light and dark themes. */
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
var NOTE = "The animals' decision-making is deliberately simple: flee a predator in sight, otherwise act on the most urgent need. " +
  "This is a balancing sandbox, not EcoSim's AI, which plans each creature's actions with a goal-oriented planner inside Unreal Engine.";
// One-click experiments. Each starts a new world from the default settings with one change (drought acts on the current world).
var EXPERIMENTS = [
  {id: "drought", label: "Start a drought", watch: "Plant growth falls to 40% and the ponds start to pale. Watch which animal falls first, and how fat reserves carry the rest through. The drought ends by itself."},
  {id: "territories", label: "Switch off territories", change: function(p){ p.rules.territories = 0; },
   watch: "Foxes and wolves now breed wherever they are. Watch their numbers climb until they have eaten too much of their prey, then fall."},
  {id: "nowolves", label: "Remove the wolves", change: function(p){ p.wolf.on = 0; },
   watch: "Nothing hunts deer or boars any more. Watch them multiply until browse runs short."},
  {id: "nohiding", label: "No hiding places", change: function(p){ p.rules.refuge = 0; },
   watch: "Rabbits, mice, deer and boars can no longer shelter from predators. Watch how fast the prey goes, and what happens to the predators after."}
];
var DURATIONS = [[900, "15 min"], [1800, "30 min"], [3600, "1 hour"], [7200, "2 hours"]];
var SPEEDS = [1, 4, 16, 64];
var ACT_LABEL = {disperse: "Leaving home", carrion: "Going to a carcass", explore: "Wandering", food: "Going for food", water: "Going for water", mate: "Going to a mate",
  flee: "Fleeing", burrow: "Running to shelter", hide: "Hiding in shelter"};

// How each species is drawn: shape and size relative to a tile. Unknown species get a circle.
var STYLE = {rabbit: {shape: "circle", size: 0.5}, mouse: {shape: "tri", size: 0.44}, deer: {shape: "trid", size: 0.68},
  boar: {shape: "hex", size: 0.6}, fox: {shape: "dia", size: 0.64}, wolf: {shape: "dia", size: 0.8}};
function styleOf(sp){ return STYLE[sp] || {shape: "circle", size: 0.36}; }
function dotClass(sp){ var sh = styleOf(sp).shape; return sh === "circle" ? "" : sh; }
// Face icons for HTML (legend, tiles, cards), filled in by the playground once colours are known.
var FACE_URL = {};
function dotHtml(sp){
  if(FACE_URL[sp]) return '<img class="pg-face" src="' + FACE_URL[sp] + '" width="18" height="18" alt="">';
  return '<span class="pg-dot ' + dotClass(sp) + '" style="background:var(--pg-' + sp + ')"></span>';
}

/* ---- Animal faces ----
   Each face is drawn around (0,0) in units of the animal's radius r; ears and antlers reach past it.
   Below about 6 px of radius only the silhouette is drawn; eyes and nose need more room. */
function ell(ctx, x, y, rx, ry, rot){ ctx.beginPath(); ctx.ellipse(x, y, rx, ry, rot || 0, 0, Math.PI*2); }
function poly(ctx, pts){ ctx.beginPath(); pts.forEach(function(p, i){ if(i) ctx.lineTo(p[0], p[1]); else ctx.moveTo(p[0], p[1]); }); ctx.closePath(); }
var FACES = {
  rabbit: function(d){
    d.part(function(c, r){ ell(c, -0.24*r, -0.62*r, 0.15*r, 0.48*r, -0.15); });
    d.part(function(c, r){ ell(c, 0.24*r, -0.62*r, 0.15*r, 0.48*r, 0.15); });
    d.part(function(c, r){ ell(c, 0, 0.2*r, 0.56*r, 0.5*r); });
    d.eyes(0.2, 0.1, 0.08); d.nose(0, 0.38, 0.09, "#e58aa4");
  },
  mouse: function(d){
    d.part(function(c, r){ ell(c, -0.48*r, -0.32*r, 0.34*r, 0.34*r); });
    d.part(function(c, r){ ell(c, 0.48*r, -0.32*r, 0.34*r, 0.34*r); });
    d.part(function(c, r){ ell(c, 0, 0.18*r, 0.5*r, 0.46*r); });
    d.eyes(0.18, 0.08, 0.08); d.nose(0, 0.48, 0.08, "#333");
  },
  deer: function(d){
    d.line(function(c, r){ c.beginPath(); c.moveTo(-0.2*r, -0.4*r); c.lineTo(-0.45*r, -1.0*r); c.moveTo(-0.32*r, -0.68*r); c.lineTo(-0.62*r, -0.78*r);
      c.moveTo(0.2*r, -0.4*r); c.lineTo(0.45*r, -1.0*r); c.moveTo(0.32*r, -0.68*r); c.lineTo(0.62*r, -0.78*r); });
    d.part(function(c, r){ ell(c, -0.52*r, -0.28*r, 0.26*r, 0.13*r, 0.5); });
    d.part(function(c, r){ ell(c, 0.52*r, -0.28*r, 0.26*r, 0.13*r, -0.5); });
    d.part(function(c, r){ ell(c, 0, 0.12*r, 0.38*r, 0.6*r); });
    d.eyes(0.17, -0.02, 0.07); d.nose(0, 0.58, 0.11, "#333");
  },
  boar: function(d){
    d.part(function(c, r){ poly(c, [[-0.55*r, -0.2*r], [-0.48*r, -0.7*r], [-0.18*r, -0.38*r]]); });
    d.part(function(c, r){ poly(c, [[0.55*r, -0.2*r], [0.48*r, -0.7*r], [0.18*r, -0.38*r]]); });
    d.part(function(c, r){ ell(c, 0, 0.05*r, 0.66*r, 0.56*r); });
    d.snout(0, 0.38, 0.26, 0.18); d.eyes(0.24, -0.08, 0.07);
    d.tusks();
  },
  fox: function(d){
    d.part(function(c, r){ poly(c, [[-0.66*r, -0.85*r], [-0.25*r, -0.32*r], [0.25*r, -0.32*r], [0.66*r, -0.85*r], [0.72*r, 0.02*r], [0, 0.78*r], [-0.72*r, 0.02*r]]); });
    d.cheeks(); d.eyes(0.24, -0.02, 0.08); d.nose(0, 0.68, 0.09, "#222");
  },
  wolf: function(d){
    d.part(function(c, r){ poly(c, [[-0.62*r, -0.72*r], [-0.3*r, -0.36*r], [0.3*r, -0.36*r], [0.62*r, -0.72*r], [0.78*r, 0.0*r], [0.42*r, 0.55*r], [0, 0.72*r], [-0.42*r, 0.55*r], [-0.78*r, 0.0*r]]); });
    d.muzzle(); d.eyes(0.27, -0.06, 0.08); d.nose(0, 0.6, 0.1, "#222");
  }
};
// Draws one face: first every part stroked in the outline colour, then filled, then the details on top.
function drawFace(ctx, sp, r, fill, outline, lw, detail){
  var parts = [], lines = [], details = [];
  var d = {
    part: function(f){ parts.push(f); },
    line: function(f){ lines.push(f); },
    eyes: function(dx, y, s){ details.push(function(){ ctx.fillStyle = "#1b1b1b"; ell(ctx, -dx*r, y*r, s*r, s*r); ctx.fill(); ell(ctx, dx*r, y*r, s*r, s*r); ctx.fill(); }); },
    nose: function(x, y, s, col){ details.push(function(){ ctx.fillStyle = col; ell(ctx, x*r, y*r, s*r*1.2, s*r); ctx.fill(); }); },
    snout: function(x, y, rx, ry){ details.push(function(){ ctx.fillStyle = "rgba(255,255,255,.45)"; ell(ctx, x*r, y*r, rx*r, ry*r); ctx.fill();
      ctx.fillStyle = "#3a2a2a"; ell(ctx, -0.09*r, y*r, 0.05*r, 0.06*r); ctx.fill(); ell(ctx, 0.09*r, y*r, 0.05*r, 0.06*r); ctx.fill(); }); },
    tusks: function(){ details.push(function(){ ctx.fillStyle = "#fffbe8"; poly(ctx, [[-0.3*r, 0.4*r], [-0.22*r, 0.42*r], [-0.3*r, 0.2*r]]); ctx.fill(); poly(ctx, [[0.3*r, 0.4*r], [0.22*r, 0.42*r], [0.3*r, 0.2*r]]); ctx.fill(); }); },
    cheeks: function(){ details.push(function(){ ctx.fillStyle = "rgba(255,255,255,.85)"; poly(ctx, [[-0.62*r, 0.06*r], [-0.12*r, 0.32*r], [0, 0.7*r]]); ctx.fill(); poly(ctx, [[0.62*r, 0.06*r], [0.12*r, 0.32*r], [0, 0.7*r]]); ctx.fill(); }); },
    muzzle: function(){ details.push(function(){ ctx.fillStyle = "rgba(255,255,255,.4)"; ell(ctx, 0, 0.42*r, 0.3*r, 0.26*r); ctx.fill(); }); }
  };
  (FACES[sp] || function(dd){ dd.part(function(c, rr){ ell(c, 0, 0, rr, rr); }); })(d);
  ctx.lineJoin = "round"; ctx.lineCap = "round";
  if(outline){
    ctx.strokeStyle = outline;
    lines.forEach(function(f){ f(ctx, r); ctx.lineWidth = Math.max(1, r*0.14) + lw*2; ctx.stroke(); });
    parts.forEach(function(f){ f(ctx, r); ctx.lineWidth = lw*2; ctx.stroke(); });
  }
  ctx.strokeStyle = "#5a3d22";
  lines.forEach(function(f){ f(ctx, r); ctx.lineWidth = Math.max(1, r*0.14); ctx.stroke(); });
  ctx.fillStyle = fill;
  parts.forEach(function(f){ f(ctx, r); ctx.fill(); });
  if(detail) details.forEach(function(f){ f(); });
}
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

var CSS = [
".pg{--pg-plant:#008a17;--pg-shrub:#ec4647;--pg-browse:#86701c;--pg-rabbit:#6a4ce2;--pg-mouse:#257de0;--pg-deer:#f2a600;--pg-boar:#ee7fac;--pg-fox:#f47230;--pg-wolf:#00b894;--pg-land:#EEF2EA;--pg-fert:#E2EAD9;--pg-burrow:#4A3B2C}",
"@media (prefers-color-scheme: dark){:root:not([data-theme=light]) .pg{--pg-plant:#0aac23;--pg-shrub:#eb6263;--pg-browse:#c2a64e;--pg-rabbit:#9887ef;--pg-mouse:#338ced;--pg-deer:#d28e05;--pg-boar:#e24d8b;--pg-fox:#e76624;--pg-wolf:#00a888;--pg-land:#202B26;--pg-fert:#26332B;--pg-burrow:#C9B79A}}",
":root[data-theme=dark] .pg{--pg-plant:#0aac23;--pg-shrub:#eb6263;--pg-browse:#c2a64e;--pg-rabbit:#9887ef;--pg-mouse:#338ced;--pg-deer:#d28e05;--pg-boar:#e24d8b;--pg-fox:#e76624;--pg-wolf:#00a888;--pg-land:#202B26;--pg-fert:#26332B;--pg-burrow:#C9B79A}",
".pg-dot.tri{border-radius:0;clip-path:polygon(50% 0,100% 100%,0 100%)}",
".pg-dot.trid{border-radius:0;clip-path:polygon(0 0,100% 0,50% 100%)}",
".pg-dot.hex{border-radius:0;clip-path:polygon(25% 0,75% 0,100% 50%,75% 100%,25% 100%,0 50%)}",
".pg{padding:24px 0 8px}",
".pg-try{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:0 0 10px}.pg-try .pg-small{margin:0}",
".pg-expnote{border:1px solid color-mix(in srgb,var(--water) 45%,var(--line));border-radius:6px;background:color-mix(in srgb,var(--water) 9%,var(--surface));padding:10px 14px;margin:0 0 12px;font-size:.95rem;max-width:90ch}.pg-expnote b{display:block;margin-bottom:2px}",
".pg p{max-width:62ch;text-wrap:pretty}.pg .pg-tile p,.pg .pg-card p{max-width:none}",
".pg input::placeholder{color:var(--muted);opacity:1}",
".pg-vh{position:absolute;width:1px;height:1px;overflow:hidden;clip:rect(0 0 0 0);white-space:nowrap}",
".pg-intro{display:grid;gap:6px;margin-bottom:16px}.pg-intro h2{margin:0}.pg-intro p{color:var(--muted);margin:0}",
".pg-note{font-size:.88rem;color:var(--muted);border-left:3px solid var(--dusk);padding:2px 0 2px 10px;max-width:72ch}",
".pg-bar{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:0 0 12px}",
".pg .btn{appearance:none;font:inherit;font-weight:500;min-height:40px;padding:0 14px;border-radius:6px;border:1px solid var(--line);background:var(--surface);color:var(--ink);cursor:pointer}",
".pg .btn:hover{border-color:var(--muted)}.pg .btn.primary{background:var(--water);border-color:var(--water);color:#fff}",
":root[data-theme=dark] .pg .btn.primary{color:#0F1513}@media (prefers-color-scheme: dark){:root:not([data-theme=light]) .pg .btn.primary{color:#0F1513}}",
".pg select,.pg input[type=number],.pg input[type=text]{font:inherit;font-size:16px;min-height:40px;padding:0 8px;border-radius:6px;border:1px solid var(--line);background:var(--surface);color:var(--ink)}",
".pg-seg{display:inline-flex;border:1px solid var(--line);border-radius:6px;overflow:hidden}.pg-seg button{appearance:none;font:inherit;font-size:.9rem;min-height:38px;min-width:44px;border:0;border-right:1px solid var(--line);background:var(--surface);color:var(--muted);cursor:pointer}.pg-seg button:last-child{border-right:0}.pg-seg button[aria-pressed=true]{background:var(--sunk);color:var(--ink);font-weight:600}",
".pg-clock{font-variant-numeric:tabular-nums;font-weight:600;margin-left:auto;white-space:nowrap}",
".pg-main{display:grid;grid-template-columns:minmax(0,1fr) 280px;gap:16px;align-items:start}",
".pg-glance{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:8px;margin:0 0 12px}",
".pg-tile{background:var(--surface);border:1px solid var(--line);border-radius:6px;padding:8px 10px 6px;display:grid;gap:2px;min-width:0}",
".pg-tile.bad{border-color:var(--warn)}",
".pg-tile-h{display:flex;align-items:center;gap:6px;font-size:.86rem;color:var(--muted)}",
".pg-tile-n{display:flex;align-items:baseline;gap:8px;font-variant-numeric:tabular-nums}.pg-tile-n b{font-size:1.45rem;line-height:1.1}",
".pg-tr{font-size:.8rem;color:var(--muted);white-space:nowrap}",
".pg-chip{justify-self:start;font-size:.75rem;font-weight:600;border-radius:999px;padding:1px 8px;background:var(--sunk);color:var(--ink)}",
".pg-chip.bad{background:var(--warn);color:#fff}.pg-chip.up{background:var(--water);color:#fff}",
":root[data-theme=dark] .pg-chip.bad,:root[data-theme=dark] .pg-chip.up{color:#0F1513}@media (prefers-color-scheme: dark){:root:not([data-theme=light]) .pg-chip.bad,:root:not([data-theme=light]) .pg-chip.up{color:#0F1513}}",
".pg-tile svg{width:100%;height:24px;display:block}",
".pg-plantbar{display:grid;grid-template-columns:5.5em 1fr 2.6em;gap:6px;align-items:center;font-size:.82rem;margin:2px 0}.pg-plantbar .m{height:8px;background:var(--sunk);border-radius:4px;overflow:hidden}.pg-plantbar .m span{display:block;height:100%;border-radius:4px}.pg-plantbar b{text-align:right;font-weight:500;font-variant-numeric:tabular-nums}",
".pg-legend{display:flex;flex-wrap:wrap;gap:4px 14px;margin:8px 2px 0;font-size:.82rem;color:var(--muted)}.pg-legend span{display:inline-flex;align-items:center;gap:5px;white-space:nowrap}",
".pg-legend .ring{width:9px;height:9px;border:2px solid var(--pg-burrow);border-radius:50%;display:inline-block}",
".pg-web svg{width:100%;display:block}",
".pg-env{font-size:.85rem;color:var(--muted);margin:6px 0 0}",
".pg-log{list-style:none;margin:0;padding:0;display:grid;gap:4px;font-size:.86rem}.pg-log li{display:grid;grid-template-columns:3.6em 1fr;gap:6px}.pg-log time{color:var(--muted);font-variant-numeric:tabular-nums}.pg-log .bad{color:var(--warn)}",
"details.pg-card>summary{list-style:none;display:flex;flex-wrap:wrap;align-items:center;gap:2px 8px;cursor:pointer;min-height:32px}details.pg-card>summary::-webkit-details-marker{display:none}",
"details.pg-card>summary h3{margin:0;flex:1 0 auto;white-space:nowrap}details.pg-card>summary::after{content:'+';color:var(--muted);font-size:1.2rem}details.pg-card[open]>summary::after{content:'–'}",
"details.pg-card>summary small{color:var(--muted);font-size:.8rem}",
"@media (max-width:820px){.pg-main{grid-template-columns:minmax(0,1fr)}}",
".pg-map{position:relative;border:1px solid var(--line);border-radius:6px;overflow:auto;max-height:72vh;background:var(--pg-land);cursor:crosshair;touch-action:manipulation}.pg-map canvas{display:block;max-width:none}",
".pg-maptools{display:flex;flex-wrap:wrap;align-items:center;gap:8px;margin:0 0 8px}.pg-maptools .pg-small{margin:0}",
".pg-legend button{appearance:none;font:inherit;font-size:.82rem;display:inline-flex;align-items:center;gap:6px;min-height:32px;padding:0 10px;border:1px solid var(--line);border-radius:999px;background:var(--surface);color:var(--ink);cursor:pointer}",
".pg-legend button[aria-pressed=true]{border-color:var(--ink);box-shadow:inset 0 0 0 1px var(--ink)}.pg-legend button.off{opacity:.45}",
".pg-sw{width:12px;height:12px;border-radius:3px;display:inline-block}",
".pg-face{width:18px;height:18px;display:inline-block;vertical-align:middle;flex:none}",
".pg-side{display:grid;gap:12px}",
".pg-card{background:var(--surface);border:1px solid var(--line);border-radius:6px;padding:12px 14px}",
".pg-card h3{font-size:1.05rem;margin:0 0 8px}",
".pg-dot{width:10px;height:10px;border-radius:50%;display:inline-block}.pg-dot.sq{border-radius:2px}.pg-dot.dia{border-radius:1px;transform:rotate(45deg) scale(.85)}",
".pg-small{font-size:.85rem;color:var(--muted);margin:6px 0 0}.pg-warn{color:var(--warn)}",
".pg-need{display:grid;grid-template-columns:4.5em 1fr 2.6em;gap:8px;align-items:center;font-size:.88rem;margin:3px 0}.pg-need .m{height:8px;background:var(--sunk);border-radius:4px;overflow:hidden}.pg-need .m span{display:block;height:100%;background:var(--muted);border-radius:4px}.pg-need .m span.hot{background:var(--warn)}.pg-need b{font-weight:500;text-align:right;font-variant-numeric:tabular-nums}",
".pg-why{font-size:.9rem;margin:6px 0 0}",
".pg-progress{display:flex;gap:10px;align-items:center;font-size:.9rem}.pg-progress .m{width:160px;height:6px;background:var(--sunk);border-radius:3px;overflow:hidden}.pg-progress .m span{display:block;height:100%;background:var(--water)}",
".pg .pg-sec{font-size:1.25rem;margin:28px 0 4px}",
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
".pg-field input[type=range]{grid-column:1/-1;width:100%;accent-color:var(--water);height:24px;margin:0}",
".pg-field.changed label{font-weight:600}",
".pg-presets{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:4px 0 12px}",
".pg textarea{width:100%;min-height:120px;font:13px/1.45 ui-monospace,Menlo,Consolas,monospace;border:1px solid var(--line);border-radius:6px;background:var(--surface);color:var(--ink);padding:8px}",
".pg details summary{cursor:pointer;font-weight:500;min-height:32px}",
".pg-rule{display:grid;grid-template-columns:22px minmax(0,1fr);gap:2px 10px;margin:10px 0;align-items:start;align-content:start}",
".pg-rule input{width:20px;height:20px;margin:2px 0 0;accent-color:var(--water)}.pg-rule label{font-size:.92rem;font-weight:500}.pg-rule small{grid-column:2;color:var(--muted);font-size:.84rem;line-height:1.4}",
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
// The population tiles stay in view while scrolling through charts and settings, so a change shows its effect.
"@media (min-width:821px) and (min-height:700px){.pg-glance{position:sticky;top:0;z-index:3;background:var(--bg);padding:8px 0;margin:-8px 0 4px}}",
".pg-desc{display:none;grid-column:1/-1;font-size:.8rem;color:var(--muted);line-height:1.4;margin:2px 0 0}.pg-params.explain .pg-desc{display:block}",
".pg-explain{display:inline-flex;align-items:center;gap:8px;font-size:.9rem;min-height:32px;cursor:pointer}.pg-explain input{width:18px;height:18px;margin:0;accent-color:var(--water)}",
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

// Builds the playground inside root. opts.autoplay starts it running; opts.intro: false leaves out the heading and
// introduction when the host page has its own.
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
      (opts.intro === false ? '' : '<div class="pg-intro"><h2>Ecosystem playground</h2>' +
        '<p>A small woodland food web (grass, shrubs and browse; rabbits, mice, deer and boars; foxes and wolves) where every animal gets hungry, thirsty and ready to breed, and populations rise and fall from what the animals do. Use it to see which rules keep a food web alive and which make it collapse.</p>' +
        '<p class="pg-note">' + escH(NOTE) + '</p></div>') +
      '<div class="pg-try"><span class="pg-small">Try an experiment:</span>' + EXPERIMENTS.map(function(x){ return '<button class="btn" data-exp="' + x.id + '">' + escH(x.label) + '</button>'; }).join("") + '</div>' +
      '<div class="pg-expnote" id="pg-expnote" hidden></div>' +
      '<div class="pg-bar">' +
        '<button class="btn primary" id="pg-play">' + (playing ? "Pause" : "Play") + '</button>' +
        '<button class="btn" id="pg-step" title="Advance one second">Step</button>' +
        '<span class="pg-seg" role="group" aria-label="Speed">' + SPEEDS.map(function(s){ return '<button data-speed="' + s + '" aria-pressed="' + (s === speed) + '">' + s + '×</button>'; }).join("") + '</span>' +
        '<button class="btn" id="pg-ff" title="Run ahead without drawing the map">Fast-forward</button>' +
        '<select id="pg-ffsel" aria-label="Fast-forward length"><option value="600">10 min</option><option value="1800" selected>30 min</option><option value="3600">1 hour</option><option value="7200">2 hours</option></select>' +
        '<button class="btn" id="pg-reset" title="Start a new world with the current settings">New world</button>' +
        '<span class="pg-pending" id="pg-pending" hidden></span>' +
        '<span class="pg-clock" id="pg-clock"></span>' +
      '</div>' +
      '<div class="pg-vh" id="pg-announce" role="status" aria-live="polite"></div>' +
      '<h2 class="pg-vh">The world right now</h2>' +
      '<div class="pg-glance" id="pg-glance" aria-label="Each species at a glance"></div>' +
      '<div class="pg-main">' +
        '<div><div class="pg-maptools"><span class="pg-small" aria-hidden="true">Zoom</span><span class="pg-seg" role="group" aria-label="Map zoom">' +
          [1, 2, 3].map(function(z){ return '<button data-zoom="' + z + '" aria-pressed="' + (z === 1) + '">' + z + '×</button>'; }).join("") + '</span>' +
          '<label class="pg-small">Overlay <select id="pg-overlay"><option value="">None</option><option value="all">Deaths, last 10 min</option>' +
          '<option value="eaten">Killed by predators, last 10 min</option><option value="starve">Starved or thirsty, last 10 min</option></select></label>' +
          '<p class="pg-small">Pick out an animal in the key; hover a creature for a quick look, click or tap it to inspect. Scroll the map when zoomed in.</p></div>' +
          '<div class="pg-map" id="pg-mapwrap"><canvas id="pg-map" role="img" aria-label="Map of the simulated world. Click a creature to inspect it, or use Pick a creature in the Inspector."></canvas><div class="pg-tip" id="pg-maptip" hidden></div></div>' +
          '<div class="pg-legend" id="pg-legend"></div><div id="pg-ffbox"></div></div>' +
        '<div class="pg-side">' +
          '<div class="pg-card pg-web"><h3>Who eats whom</h3><div id="pg-web"></div><div id="pg-plants"></div><p class="pg-env" id="pg-env"></p></div>' +
          '<div class="pg-card"><h3>What just happened</h3><ul class="pg-log" id="pg-log"><li><time></time><span class="pg-small">Nothing yet.</span></li></ul></div>' +
          '<div class="pg-card"><h3>Add animals</h3><div class="pg-inspbar pg-add"><select id="pg-addsp" aria-label="Species to add"></select><input type="number" id="pg-addn" aria-label="How many to add" min="1" max="20" step="1" value="5"><button class="btn sm" id="pg-add">Add</button></div><p class="pg-small">Puts animals into this world on random land, set up like the ones it started with (any age, partly hungry and thirsty). The population cap still applies, and a species that died out comes back.</p></div>' +
          '<div class="pg-card"><h3>Inspector</h3><div class="pg-inspbar"><button class="btn sm" id="pg-pick" title="Select a creature (the picked-out species if there is one); press again for the next">Pick a creature</button><button class="btn sm" id="pg-unpick" hidden>Clear</button></div><div id="pg-insp"><p class="pg-small">Click a creature on the map to see its needs and why it does what it does.</p></div></div>' +
        '</div>' +
      '</div>' +
      '<h2 class="pg-sec">Populations over time</h2>' +
      '<p class="pg-small">The plant panel shows each plant kind as the share of its tiles that are ripe; each animal panel has its own scale; shaded spans are droughts. The phase plot traces predators against their prey: a loop is a cycle, a spiral inwards is settling, and touching an axis is an extinction.</p>' +
      '<div class="pg-charts">' +
        '<div class="pg-fig" id="pg-tsfig"><canvas id="pg-ts" role="img" aria-label="Populations over time: ripe plants, then one panel per species, each with its own scale"></canvas><div class="pg-tip" id="pg-tip" hidden></div></div>' +
        '<div class="pg-fig" id="pg-phfig"><canvas id="pg-ph" role="img" aria-label="Phase plot of all predators against all prey"></canvas></div>' +
      '</div>' +
      '<h2 class="pg-sec">Causes of death</h2>' +
      '<div class="pg-deaths" id="pg-deaths"></div>' +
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
      '<h2 class="pg-sec">Test across seeds</h2>' +
      '<p class="pg-small">One run says little: the same settings can cycle on one seed and collapse on another. These run the settings above on many seeds in the background, without drawing, and stop a run early once a species dies out.</p>' +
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
    '</div>';

  var $ = function(id){ return root.querySelector("#" + id); };
  var mapC = $("pg-map"), tsC = $("pg-ts"), phC = $("pg-ph");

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
    note.innerHTML = '<b>' + escH(title) + '</b>' + escH(text || "") +
      (btns.length ? '<div class="pg-notebtns">' + btns.join("") + '<span class="pg-small pg-linkmsg" role="status"></span></div>' : '');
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
    cancelFF();
    sim = createSim(params); selected = null; acc = 0; dirtyCharts = true;
    events = []; lastState = {}; tileCount = {}; renderLegend(); renderAddOptions(); updatePending();
    sizeMap(); drawAll();
  }

  /* ---- Fast-forward ---- */
  function cancelFF(){ if(ff){ ff = null; $("pg-ffbox").innerHTML = ""; $("pg-ff").textContent = "Fast-forward"; } }
  function startFF(){
    if(ff){ cancelFF(); return; }
    var len = +$("pg-ffsel").value;
    ff = {from: sim.t, to: sim.t + len};
    $("pg-ff").textContent = "Stop";
  }
  function runFF(){
    var t0 = performance.now();
    while(sim.t < ff.to && performance.now() - t0 < 14) step(sim);
    var done = sim.t >= ff.to;
    var pct = Math.min(100, (sim.t - ff.from) / (ff.to - ff.from) * 100);
    $("pg-ffbox").innerHTML = done ? "" : '<div class="pg-progress" style="margin-top:8px"><span class="m"><span style="width:' + pct.toFixed(1) + '%"></span></span><span>' + Math.round(pct) + '%</span></div>';
    dirtyCharts = true;
    if(done) cancelFF();
  }

  /* ---- Map ---- */
  var tile = 8;
  var zoom = 1, focusSp = null, showPlants = true;
  function sizeMap(){
    var w = ($("pg-mapwrap").clientWidth || 600) - 2;
    tile = Math.max(3, w / sim.W) * zoom;
    mapC.style.width = (sim.W * tile) + "px";
    var dpr = window.devicePixelRatio || 1;
    mapC.width = Math.round(sim.W * tile * dpr); mapC.height = Math.round(sim.H * tile * dpr);
    mapC.style.height = (sim.H * tile) + "px";
    mapC.getContext("2d").setTransform(dpr, 0, 0, dpr, 0, 0);
  }
  function colors(){
    var cs = getComputedStyle(root.firstChild);
    var g = function(n){ return cs.getPropertyValue(n).trim(); };
    var out = {plant: g("--pg-plant"), shrub: g("--pg-shrub"), browse: g("--pg-browse"), land: g("--pg-land"), fert: g("--pg-fert"),
      burrow: g("--pg-burrow"), water: g("--water"), ink: g("--ink"), muted: g("--muted"), line: g("--line"), surface: g("--surface"), sunk: g("--sunk"), warn: g("--warn")};
    SPECIES.forEach(function(sp){ out[sp] = g("--pg-" + sp) || g("--muted"); });
    var bg = g("--bg"); out.lines = {};
    SPECIES.concat(["plant", "shrub", "browse"]).forEach(function(k){ out.lines[k] = lineColor(out[k], bg); });
    return out;
  }
  // Faces are drawn once per species, size and colour into small offscreen canvases, then stamped onto the map.
  var spriteCache = {};
  function sprite(sp, r, fill, outline, lw){
    var dpr = window.devicePixelRatio || 1, key = sp + "|" + r.toFixed(2) + "|" + fill + "|" + outline + "|" + lw.toFixed(2) + "|" + dpr;
    if(spriteCache[key]) return spriteCache[key];
    var half = Math.ceil(r * 1.25 + lw + 1), c = document.createElement("canvas");
    c.width = c.height = Math.ceil(half * 2 * dpr);
    var g = c.getContext("2d"); g.setTransform(dpr, 0, 0, dpr, half*dpr, half*dpr);
    drawFace(g, sp, r, fill, outline, lw, r >= 5.5);
    return (spriteCache[key] = {c: c, half: half});
  }
  // HTML face icons, redrawn when the theme's colours change.
  var faceKey = "";
  function refreshFaceIcons(C){
    var key = SPECIES.map(function(sp){ return C[sp]; }).join(",") + C.surface;
    if(key === faceKey) return false;
    faceKey = key;
    SPECIES.forEach(function(sp){
      var c = document.createElement("canvas"); c.width = c.height = 36;
      var g = c.getContext("2d"); g.setTransform(2, 0, 0, 2, 18, 19);
      drawFace(g, sp, 11, C[sp], null, 0, true);
      FACE_URL[sp] = c.toDataURL("image/png");
    });
    return true;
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

  // The map is drawn in two layers: plants as pale ground tints (deeper when ripe, with a mark for ripe shrubs and
  // browse), then animals on top, larger than a tile and outlined so they stand out from the ground.
  function drawMap(C){
    var ctx = mapC.getContext("2d"), W = sim.W, H = sim.H, t = tile;
    ctx.fillStyle = C.land; ctx.fillRect(0, 0, W*t, H*t);
    // Dark theme: tints are toned down and animals get a light outline instead of a surface-coloured one.
    var dark = (function(hex){ var m = /^#?([0-9a-f]{6})$/i.exec(hex || ""); if(!m) return false; var v = parseInt(m[1], 16); return ((v >> 16) + ((v >> 8) & 255) + (v & 255)) / 3 < 110; })(C.land);
    var dimPlants = (focusSp !== null ? 0.5 : 1) * (dark ? 0.65 : 1);
    for(var y = 0; y < H; y++) for(var x = 0; x < W; x++){
      var i = y*W + x;
      if(sim.water[i]){
        // A pond fades as it empties when ponds can run dry.
        if(sim.p.rules.pondsDry){ var pd = sim.ponds[sim.pondOf[i]]; ctx.globalAlpha = 0.2 + 0.8 * Math.max(0, Math.min(1, pd.level / (pd.tiles * sim.p.world.pondWater))); }
        ctx.fillStyle = C.water; ctx.fillRect(x*t, y*t, t + 0.5, t + 0.5); ctx.globalAlpha = 1; continue;
      }
      var kind = sim.fertile[i];
      if(kind && showPlants){
        var g = Math.min(1, sim.plant[i]), col = kind === 3 ? C.browse : kind === 2 ? C.shrub : C.plant;
        ctx.globalAlpha = (0.05 + 0.25 * g) * dimPlants; ctx.fillStyle = col; ctx.fillRect(x*t, y*t, t + 0.5, t + 0.5);
        if(g >= 1 && kind !== 1){
          // Ripe shrubs carry a berry, ripe browse a small tree.
          ctx.globalAlpha = 0.85 * (focusSp !== null ? 0.5 : 1); ctx.fillStyle = col;
          if(kind === 2){ ctx.beginPath(); ctx.arc(x*t + t/2, y*t + t/2, t*0.18, 0, Math.PI*2); ctx.fill(); }
          else { ctx.beginPath(); ctx.moveTo(x*t + t/2, y*t + t*0.25); ctx.lineTo(x*t + t*0.72, y*t + t*0.72); ctx.lineTo(x*t + t*0.28, y*t + t*0.72); ctx.closePath(); ctx.fill(); }
        }
        ctx.globalAlpha = 1;
      }
      if(sim.burrow[i]){ ctx.strokeStyle = C.burrow; ctx.globalAlpha = 0.7; ctx.lineWidth = Math.max(1, t*0.1); ctx.beginPath(); ctx.arc(x*t + t/2, y*t + t/2, t*0.3, 0, Math.PI*2); ctx.stroke(); ctx.globalAlpha = 1; }
    }
    ctx.strokeStyle = C.muted; ctx.lineWidth = Math.max(1, t*0.12);
    sim.carcasses.forEach(function(c){
      var cx = c.x*t + t/2, cy = c.y*t + t/2, r = t*0.22;
      ctx.beginPath(); ctx.moveTo(cx - r, cy - r); ctx.lineTo(cx + r, cy + r); ctx.moveTo(cx + r, cy - r); ctx.lineTo(cx - r, cy + r); ctx.stroke();
    });
    var sel = selected && selected.alive ? selected : null;
    if(sel && sel.act !== "explore" && sel.act !== "hide" && sel.tx >= 0){
      ctx.strokeStyle = C.ink; ctx.globalAlpha = 0.6; ctx.setLineDash([3, 3]); ctx.lineWidth = 1.5;
      ctx.beginPath(); ctx.moveTo(sel.x*t + t/2, sel.y*t + t/2); ctx.lineTo(sel.tx*t + t/2, sel.ty*t + t/2); ctx.stroke();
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
      ctx.fillStyle = C.warn;
      for(var gk = 0; gk < grid.length; gk++) if(grid[gk] >= mx * 0.2){
        ctx.globalAlpha = 0.6 * Math.pow(grid[gk] / mx, 1.5);
        ctx.fillRect((gk % bw) * B * t, ((gk / bw) | 0) * B * t, B * t, B * t);
      }
      ctx.globalAlpha = 1;
    }
    // Small animals first, big ones on top; a focused species is drawn last.
    var order = SPECIES.slice().sort(function(p, q){ return styleOf(p).size - styleOf(q).size; });
    if(focusSp){ order = order.filter(function(sp){ return sp !== focusSp; }); order.push(focusSp); }
    var outline = Math.max(1, Math.min(2, t * 0.12)), oc = dark ? C.ink : C.surface;
    order.forEach(function(sp){
      var st = styleOf(sp), faded = focusSp !== null && sp !== focusSp;
      [false, true].forEach(function(youngPass){
        var r = t*st.size*(youngPass ? 0.72 : 1), spr = sprite(sp, r, C[sp], faded ? null : oc, outline);
        sim.agents.forEach(function(a){
          if(!a.alive || a.sp !== sp || (a.age < sim.p[sp].mature) !== youngPass) return;
          ctx.globalAlpha = faded ? 0.15 : a.act === "hide" ? 0.6 : 1;
          ctx.drawImage(spr.c, a.x*t + t/2 - spr.half, a.y*t + t/2 - spr.half, spr.half*2, spr.half*2);
        });
      });
    });
    ctx.globalAlpha = 1;
    if(sel){
      ctx.strokeStyle = C.ink; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(sel.x*t + t/2, sel.y*t + t/2, t*1.05, 0, Math.PI*2); ctx.stroke();
    }
    drawCredit(ctx, C, W*t, H*t);
  }
  function creatureAt(e, reach){
    var r = mapC.getBoundingClientRect();
    var x = (e.clientX - r.left) / tile - 0.5, y = (e.clientY - r.top) / tile - 0.5, best = null, bd = reach * reach;
    sim.agents.forEach(function(a){
      if(!a.alive || (focusSp && a.sp !== focusSp)) return;
      var d = (a.x-x)*(a.x-x) + (a.y-y)*(a.y-y);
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
  mapC.addEventListener("click", function(e){ selected = creatureAt(e, 1.5); drawAll(); });
  // Keyboard route to the inspector: steps through living creatures (of the picked-out species, if any) by id.
  function pickNext(){
    var pool = sim.agents.filter(function(a){ return a.alive && (!focusSp || a.sp === focusSp); }).sort(function(p, q){ return p.id - q.id; });
    if(!pool.length){ announce("No creatures to pick."); return; }
    var cur = selected && selected.alive ? selected.id : -1;
    selected = pool.filter(function(a){ return a.id > cur; })[0] || pool[0];
    drawAll();
    var wrap = $("pg-mapwrap");
    if(zoom > 1) wrap.scrollTo({left: selected.x * tile - wrap.clientWidth / 2, top: selected.y * tile - wrap.clientHeight / 2});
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
  function renderGlance(){
    $("pg-glance").innerHTML = SPECIES.filter(present).map(function(sp){
      var st = statusOf(sp), tr = st.trend;
      // Arrows only where the status says rising or falling (15% or more); smaller changes are shown as a plain number.
      var pc = tr === null ? 0 : Math.round(tr * 100);
      var arrow = tr === null || sim.hist.t.length < 2 ? "" : tr >= 0.15 ? "▲ " + pc + "%" : tr <= -0.15 ? "▼ " + -pc + "%" : (pc > 0 ? "+" : pc < 0 ? "−" : "±") + Math.abs(pc) + "%";
      return '<div class="pg-tile ' + st.cls + '"><div class="pg-tile-h">' + dotHtml(sp) + DEF[sp].name + '</div>' +
        '<div class="pg-tile-n"><b>' + st.now + '</b><span class="pg-tr" title="Change over the last 2 simulated minutes; steady means within 15%">' + arrow + '</span></div>' +
        spark(sp) + '<span class="pg-chip ' + st.cls + '">' + escH(st.label) + '</span></div>';
    }).join("");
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
      nodes += (st.cls === "bad" ? '<circle cx="' + p[0].toFixed(1) + '" cy="' + p[1] + '" r="16" fill="none" stroke="var(--warn)" stroke-width="2.5"/>' : '') +
        (FACE_URL[sp] ? '<image href="' + FACE_URL[sp] + '" x="' + (p[0] - 14).toFixed(1) + '" y="' + (p[1] - 14) + '" width="28" height="28"/>'
                      : '<circle cx="' + p[0].toFixed(1) + '" cy="' + p[1] + '" r="13" fill="var(--pg-' + sp + ')"/>') +
        '<text x="' + p[0].toFixed(1) + '" y="' + (p[1] - 18) + '" text-anchor="middle" font-size="11" fill="var(--muted)">' + DEF[sp].name + ' <tspan font-weight="700" fill="var(--ink)">' + c[sp] + '</tspan></text>';
    });
    PLANT_INFO.forEach(function(pi){
      var p = pos[pi[0]];
      nodes += '<rect x="' + (p[0] - 13).toFixed(1) + '" y="' + (p[1] - 11) + '" width="26" height="22" rx="4" fill="var(--pg-' + pi[2] + ')"/>' +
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
    var items = SPECIES.filter(present).map(function(sp){
      return '<button data-focus="' + sp + '" aria-pressed="' + (focusSp === sp) + '" title="Pick out ' + DEF[sp].name.toLowerCase() + '">' + dotHtml(sp) + DEF[sp].name + '</button>';
    });
    items.push('<button data-plants="1" class="' + (showPlants ? '' : 'off') + '" aria-pressed="' + showPlants + '" title="Show or hide the plant layer">' +
      '<span class="pg-sw" style="background:var(--pg-plant)"></span><span class="pg-sw" style="background:var(--pg-shrub)"></span><span class="pg-sw" style="background:var(--pg-browse)"></span>Plants: grass, shrubs, browse</button>');
    if(focusSp) items.push('<button data-focus="" aria-pressed="false">Show all</button>');
    items.push('<span><span class="ring"></span>Burrow</span>', '<span>× Carcass</span>', '<span><span class="pg-dot sq" style="background:var(--water)"></span>Water, paler when low</span>',
      '<span>Smaller face: young</span>', '<span>Faded face: hiding</span>');
    // Replacing the buttons drops the keyboard focus, so it goes back to the same one, or to the first if that one is gone.
    var key = $("pg-legend"), had = key.contains(document.activeElement) ? document.activeElement.dataset : null;
    key.innerHTML = items.join("");
    if(had) (key.querySelector(had.plants ? "[data-plants]" : '[data-focus="' + had.focus + '"]') || key.querySelector("button")).focus();
  }
  function renderSide(){
    var c = counts(sim);
    var envBits = [];
    var w = sim.p.world;
    if(sim.p.rules.seasons && w.seasonSwing > 0){
      var ph = (sim.t % w.yearLength) / w.yearLength;
      envBits.push(ph >= 0.125 && ph < 0.375 ? "Summer" : ph >= 0.375 && ph < 0.625 ? "Autumn" : ph >= 0.625 && ph < 0.875 ? "Winter" : "Spring");
    }
    var curD = sim.droughts.length && sim.droughts[sim.droughts.length - 1].to === null;
    if(curD) envBits.push("drought, " + fmtT(Math.max(0, droughtEnd(sim) - sim.t)) + " left");
    $("pg-clock").textContent = "Simulated time " + fmtT(sim.t) + (envBits.length ? " · " + envBits.join(", ") : "");
    var env = ["Plant growth ×" + sim.env.toFixed(2)];
    if(sim.p.rules.pondsDry) env.push("water " + Math.round(waterShare(sim) * 100) + "%");
    if(sim.p.rules.carcasses) env.push(sim.carcasses.length + " carcasses");
    if(sim.capHits) env.push("cap stopped " + sim.capHits + " births");
    $("pg-env").textContent = env.join(" · ");
    renderGlance(); renderWeb(c); watchEvents();
    renderInspector();
  }
  function needRow(label, v){
    var pct = Math.max(0, Math.min(1, v)) * 100;
    return '<div class="pg-need"><span>' + label + '</span><span class="m"><span class="' + (v >= 0.75 ? "hot" : "") + '" style="width:' + pct.toFixed(0) + '%"></span></span><b>' + v.toFixed(2) + '</b></div>';
  }
  function renderInspector(){
    var a = selected, el = $("pg-insp"), pickLabel = a ? "Next creature" : "Pick a creature";
    if($("pg-pick").textContent !== pickLabel) $("pg-pick").textContent = pickLabel;
    $("pg-unpick").hidden = !a;
    if(!a){ if(el.dataset.empty !== "1"){ el.dataset.empty = "1"; el.innerHTML = '<p class="pg-small">Click a creature on the map, or press Pick a creature, to see its needs and why it does what it does.</p>'; } return; }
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

  function renderDeaths(){
    var labels = {hunger: "Hunger", thirst: "Thirst", eaten: "Eaten", age: "Old age"};
    $("pg-deaths").innerHTML = SPECIES.map(function(sp){
      var d = sim.deaths[sp], tot = CAUSES.reduce(function(s, c){ return s + d[c]; }, 0);
      var ate = sim.carrionBy[sp] || 0;
      return '<div class="pg-card"><h3>' + DEF[sp].name + ' <span class="pg-small">' + tot + ' deaths, ' + sim.births[sp] + ' births' +
        (ate ? ', ' + ate + ' carcasses eaten' : '') + '</span></h3>' +
        (!tot ? '<p class="pg-small">No deaths yet.</p>' : '') +
        CAUSES.filter(function(c){ return tot && (DEF[sp].predators.length || c !== "eaten"); }).map(function(c){
          var pct = tot ? d[c] / tot * 100 : 0;
          return '<div class="pg-drow"><span>' + labels[c] + '</span><span class="m"><span style="width:' + pct.toFixed(1) + '%;background:var(--pg-' + sp + ')"></span></span><b>' + Math.round(pct) + '%</b></div>';
        }).join("") + '</div>';
    }).join("");
  }

  var lastSide = 0, lastCharts = 0;
  function drawAll(){
    var C = colors();
    if(refreshFaceIcons(C)){ renderLegend(); renderParams(); }
    drawMap(C); renderSide(); drawSeries(C); drawPhase(C); renderDeaths();
    dirtyCharts = false;
  }

  /* ---- Loop ---- */
  function visible(){ return root.offsetParent !== null && !document.hidden; }
  function frame(now){
    requestAnimationFrame(frame);
    var dt = lastFrame ? Math.min(0.1, (now - lastFrame) / 1000) : 0; lastFrame = now;
    if(!visible()) return;
    var C = null;
    if(ff){ runFF(); }
    else if(playing){
      acc += dt * speed;
      var t0 = performance.now();
      while(acc >= DT && performance.now() - t0 < 14){ step(sim); acc -= DT; dirtyCharts = true; }
      if(acc > DT * 8) acc = 0; // can't keep up: drop time rather than spiral
    }
    if(playing || ff){ C = colors(); if(refreshFaceIcons(C)){ renderLegend(); renderParams(); } drawMap(C); }
    if(now - lastSide > 200){ lastSide = now; renderSide(); }
    if(dirtyCharts && now - lastCharts > (ff ? 120 : 400)){
      lastCharts = now; C = C || colors(); drawSeries(C); drawPhase(C); renderDeaths(); dirtyCharts = false;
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
    var c = $("pg-sw"); if(!c || !sweep) return;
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
    if(!playing && !fromLink){ playing = true; $("pg-play").textContent = "Pause"; }
    renderSide();
  }

  /* ---- Events ---- */
  root.addEventListener("click", function(e){
    var b = e.target.closest("button"); if(!b || !root.contains(b)) return;
    if(b.id === "pg-play"){ playing = !playing; b.textContent = playing ? "Pause" : "Play"; return; }
    if(b.id === "pg-step"){ for(var i = 0; i < 1 / DT; i++) step(sim); dirtyCharts = true; drawAll(); return; }
    if(b.dataset.speed){ speed = +b.dataset.speed; root.querySelectorAll("[data-speed]").forEach(function(x){ x.setAttribute("aria-pressed", x === b); }); return; }
    if(b.id === "pg-ff"){ startFF(); return; }
    if(b.dataset.exp){ runExperiment(b.dataset.exp); return; }
    if(b.dataset.zoom){
      zoom = +b.dataset.zoom; root.querySelectorAll("[data-zoom]").forEach(function(x){ x.setAttribute("aria-pressed", x === b); });
      sizeMap(); drawAll(); return;
    }
    if(b.dataset.focus !== undefined){ focusSp = b.dataset.focus && focusSp !== b.dataset.focus ? b.dataset.focus : null; renderLegend(); drawMap(colors()); return; }
    if(b.dataset.plants){ showPlants = !showPlants; renderLegend(); drawMap(colors()); return; }
    if(b.id === "pg-drought"){ sim.manualDrought = sim.t + params.world.droughtLength; dirtyCharts = true; renderSide(); return; }
    if(b.id === "pg-brun"){ runBatch(); return; }
    if(b.id === "pg-swrun"){ runSweep(); return; }
    if(b.dataset.watch && batch){
      var wp = clone(batch.params); wp.world.seed = +b.dataset.watch;
      replaceParams(wp, "Watching seed " + b.dataset.watch + " with the settings the batch ran", "");
      $("pg-mapwrap").scrollIntoView({behavior: "smooth", block: "center"}); return;
    }
    if(b.id === "pg-restore" && undoParams){
      var back = undoParams; undoParams = null; ownSettings = true; setParams(back, true); showNote("Your settings are back, in a new world.", ""); return;
    }
    if(b.id === "pg-add"){ addFromCard(); return; }
    if(b.id === "pg-pick"){ pickNext(); return; }
    if(b.id === "pg-unpick"){ selected = null; drawAll(); $("pg-pick").focus(); return; }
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
  ro.observe($("pg-mapwrap"));

  // On a phone-width screen the whole map at 1× leaves faces too small to tell apart, so it starts at 2×.
  if(root.clientWidth < 520){ zoom = 2; root.querySelectorAll("[data-zoom]").forEach(function(x){ x.setAttribute("aria-pressed", x.dataset.zoom === "2"); }); }
  renderParams(); renderPresets(); renderSweepOptions(); renderLegend(); renderAddOptions(); sizeMap(); drawAll();
  openFromLink(); window.addEventListener("hashchange", openFromLink);
  requestAnimationFrame(frame);
  root.__pg = {sim: function(){ return sim; }};
  return root.__pg;
}

window.EcoPlayground = {mount: mount};
})();
