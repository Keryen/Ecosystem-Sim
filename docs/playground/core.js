/* EcoSim ecosystem playground: simulation core.
   Part of EcoSim by Enrique Gonzalez Rodriguez, https://github.com/Keryen/Ecosystem-Sim
   License: not chosen yet; until one is added, all rights are reserved.

   Plain JavaScript with no dependencies and no DOM, so the same code runs on the page, in the Web Workers that
   run batch tests, and in Node. ecoCore() returns the simulation API; ui.js builds the page on top of it.
   The animals' decision-making here is deliberately simple and is not EcoSim's planner. */
function ecoCore(){
"use strict";

var DT = 0.25; // seconds per simulation step

var DEFAULTS = {
  world: {w: 72, h: 44, ponds: 7, burrows: 50, fertile: 0.24, plantRegrow: 55, shrubs: 0.12, shrubRegrow: 60, browse: 0.08, browseRegrow: 80, seed: 1, cap: 1500,
          // Environment: seasons scale plant growth and pond refill; a drought cuts both for a while.
          yearLength: 1200, seasonSwing: 0.4, droughtAt: 300, droughtEvery: 2400, droughtLength: 240, droughtSeverity: 0.6,
          pondWater: 6, pondRefill: 120, spreadFloor: 0.3, carcassTime: 40,
          switchShare: 0.25, lonelyTime: 60, fatMax: 0.5, disperseTime: 20},
  // Mechanics that can be switched off to see what each one does (1 = on).
  rules: {refuge: 1, hungryBreedSlower: 1, chaseGiveUp: 1, pondsDry: 1, plantsSpread: 1, carcasses: 1, seasons: 1, droughts: 1, territories: 1, preySwitching: 1, lonelySearch: 1, fatReserves: 1, dispersal: 1, waterMemory: 1},
  // meal: hunger one plant removes (plant eaters); bite: share of the plant one meal eats. meat: hunger this animal removes when eaten, as prey or carcass.
  rabbit: {on: 1, start: 60, hunger: 80, thirst: 120, urge: 85, actAt: 0.3, gestation: 25, litterMin: 2, litterMax: 4,
           mature: 30, lifespan: 300, speed: 1.8, vision: 5, mateRange: 12, meal: 0.35, bite: 1, meat: 0.35},
  mouse: {on: 1, start: 60, hunger: 90, thirst: 200, urge: 80, actAt: 0.3, gestation: 20, litterMin: 1, litterMax: 4,
          mature: 30, lifespan: 220, speed: 1.5, vision: 4, mateRange: 8, meal: 0.35, bite: 0.4, meat: 0.12},
  deer: {on: 1, start: 20, hunger: 200, thirst: 150, urge: 100, actAt: 0.35, gestation: 60, litterMin: 1, litterMax: 2,
         mature: 100, lifespan: 900, speed: 1.7, vision: 8, mateRange: 20, meal: 0.25, bite: 1, meat: 1},
  wolf: {on: 1, start: 8, hunger: 200, thirst: 140, urge: 140, actAt: 0.5, gestation: 45, litterMin: 1, litterMax: 3,
         mature: 150, lifespan: 1200, speed: 1.8, vision: 8, mateRange: 24, meat: 0.8, giveUp: 6, territory: 14},
  boar: {on: 1, start: 10, hunger: 150, thirst: 120, urge: 180, actAt: 0.35, gestation: 60, litterMin: 2, litterMax: 3,
         mature: 150, lifespan: 900, speed: 1.4, vision: 6, mateRange: 18, meal: 0.4, bite: 0.3, meat: 0.9},
  fox: {on: 1, start: 8, hunger: 130, thirst: 180, urge: 100, actAt: 0.5, gestation: 35, litterMin: 1, litterMax: 2,
        mature: 110, lifespan: 600, speed: 1.6, vision: 7, mateRange: 14, meat: 0.5, giveUp: 9, territory: 11}
};
// What each species is, as data: what it eats and where it shelters from predators (burrows, or a plant kind such as
// browse thickets). Predators come from diets.
// prefers: hunt the first prey in the diet list that is in sight, rather than the nearest of any.
// scavenges: also eats carcasses of any other species, when one is nearer than its other food.
var SPECIES_DEFS = [
  {id: "rabbit", name: "Rabbits", one: "Rabbit", diet: ["grass"], shelter: "burrows"},
  {id: "mouse", name: "Mice", one: "Mouse", diet: ["shrubs"], shelter: "burrows"},
  {id: "deer", name: "Deer", one: "Deer", diet: ["browse"], shelter: "browse"},
  {id: "boar", name: "Boars", one: "Boar", diet: ["browse"], shelter: "browse", scavenges: true},
  {id: "fox", name: "Foxes", one: "Fox", diet: ["rabbit", "mouse"]},
  {id: "wolf", name: "Wolves", one: "Wolf", diet: ["deer", "boar", "rabbit"], prefers: true}
];
var SPECIES = SPECIES_DEFS.map(function(d){ return d.id; });
var DEF = {};
// Plant kinds on fertile tiles: 1 grass, 2 seed-bearing shrubs, 3 browse (young trees and bushes).
var PLANT_KINDS = {grass: 1, shrubs: 2, browse: 3};
SPECIES_DEFS.forEach(function(d){
  DEF[d.id] = d; d.predators = [];
  d.kinds = d.diet.filter(function(f){ return PLANT_KINDS[f]; }).map(function(f){ return PLANT_KINDS[f]; });
  d.plants = d.kinds.length > 0;
});
SPECIES_DEFS.forEach(function(d){ d.diet.forEach(function(f){ if(DEF[f]) DEF[f].predators.push(d.id); }); });
var CAUSES = ["hunger", "thirst", "eaten", "age"];

function mulberry(seed){
  var a = seed >>> 0;
  return function(){
    a = (a + 0x6D2B79F5) | 0;
    var t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}
function clone(o){ return JSON.parse(JSON.stringify(o)); }

var N8 = [[1,0],[-1,0],[0,1],[0,-1],[1,1],[1,-1],[-1,1],[-1,-1]];
var BUCKET = 8;

function createSim(params){
  var p = clone(params), W = p.world.w, H = p.world.h;
  var rnd = mulberry(p.world.seed);
  var sim = {p: p, rnd: rnd, W: W, H: H, t: 0, nextId: 1, agents: [], byId: new Map(),
    water: new Uint8Array(W*H), burrow: new Uint8Array(W*H), shore: new Uint8Array(W*H), fertile: new Uint8Array(W*H), plant: new Float32Array(W*H),
    bw: Math.ceil(W/BUCKET), bh: Math.ceil(H/BUCKET), buckets: null,
    hist: {t: [], plants: [], shrubs: [], browse: [], env: [], water: []}, every: 1, nextSample: 0,
    pondOf: new Int16Array(W*H).fill(-1), shorePond: new Int16Array(W*H).fill(-1), ponds: [],
    carcasses: [], carrionEaten: 0, carrionBy: {}, manualDrought: null, droughts: [], env: 1,
    deaths: {},
    births: {}, capHits: 0, extinct: {}, deathLog: [], birthLog: [],
    // Kills: totals per predator and prey, the first one, and the last 12 with where each animal stood.
    kills: {}, firstKill: null, killLog: []};
  SPECIES.forEach(function(sp){ sim.deaths[sp] = {hunger: 0, thirst: 0, eaten: 0, age: 0}; sim.births[sp] = 0; sim.extinct[sp] = null; sim.hist[sp] = []; sim.kills[sp] = {}; });
  CAUSES.forEach(function(c){ sim.hist["died:" + c] = []; });
  // Ponds: overlapping discs.
  for(var k = 0; k < p.world.ponds; k++){
    var cx = 4 + rnd()*(W-8), cy = 4 + rnd()*(H-8), r = 1.6 + rnd()*2.6;
    for(var y = 0; y < H; y++) for(var x = 0; x < W; x++){
      var dx = x-cx, dy = (y-cy)*1.2;
      if(dx*dx + dy*dy <= r*r) sim.water[y*W+x] = 1;
    }
  }
  for(var i = 0; i < W*H; i++){
    if(sim.water[i]) continue;
    var x0 = i % W, y0 = (i / W) | 0;
    for(var n = 0; n < 4; n++){
      var nx = x0 + N8[n][0], ny = y0 + N8[n][1];
      if(nx >= 0 && ny >= 0 && nx < W && ny < H && sim.water[ny*W+nx]){ sim.shore[i] = 1; break; }
    }
    var fr = rnd();
    if(fr < p.world.fertile){ sim.fertile[i] = 1; sim.plant[i] = rnd() < 0.6 ? 1 : rnd(); }
    else if(fr < p.world.fertile + p.world.shrubs){ sim.fertile[i] = 2; sim.plant[i] = rnd() < 0.6 ? 1 : rnd(); }
    else if(fr < p.world.fertile + p.world.shrubs + p.world.browse){ sim.fertile[i] = 3; sim.plant[i] = rnd() < 0.6 ? 1 : rnd(); }
  }
  // Ponds as connected bodies of water, each with its own level, and which pond each shore tile drinks from.
  for(var wi = 0; wi < W*H; wi++){
    if(!sim.water[wi] || sim.pondOf[wi] >= 0) continue;
    var id = sim.ponds.length, stack = [wi], tiles = 0;
    sim.pondOf[wi] = id;
    while(stack.length){
      var ci = stack.pop(), cx0 = ci % W, cy0 = (ci / W) | 0; tiles++;
      for(var q = 0; q < 4; q++){
        var qx = cx0 + N8[q][0], qy = cy0 + N8[q][1], qi = qy*W + qx;
        if(qx >= 0 && qy >= 0 && qx < W && qy < H && sim.water[qi] && sim.pondOf[qi] < 0){ sim.pondOf[qi] = id; stack.push(qi); }
      }
    }
    sim.ponds.push({tiles: tiles, level: tiles * p.world.pondWater});
  }
  for(var si = 0; si < W*H; si++){
    if(!sim.shore[si]) continue;
    var sx = si % W, sy = (si / W) | 0;
    for(var sq = 0; sq < 4; sq++){
      var tx0 = sx + N8[sq][0], ty0 = sy + N8[sq][1];
      if(tx0 >= 0 && ty0 >= 0 && tx0 < W && ty0 < H && sim.water[ty0*W+tx0]){ sim.shorePond[si] = sim.pondOf[ty0*W+tx0]; break; }
    }
  }
  // Fertile tiles and their same-kind neighbours, for fast regrowth.
  sim.fertList = []; sim.fertNb = [];
  for(var fi = 0; fi < W*H; fi++){
    if(!sim.fertile[fi]) continue;
    var nb = [], fx = fi % W, fy = (fi / W) | 0;
    for(var fk = 0; fk < 8; fk++){
      var gx = fx + N8[fk][0], gy = fy + N8[fk][1];
      if(gx >= 0 && gy >= 0 && gx < W && gy < H && sim.fertile[gy*W+gx] === sim.fertile[fi]) nb.push(gy*W+gx);
    }
    sim.fertList.push(fi); sim.fertNb.push(nb);
  }
  // Burrows: rabbit refuges that foxes can't see into.
  for(var bI = 0; bI < p.world.burrows; bI++){ var bp = randomLand(sim); sim.burrow[bp[1]*W + bp[0]] = 1; }
  SPECIES.forEach(function(sp){
    if(p[sp].on === 0) return;
    for(var c = 0; c < p[sp].start; c++) spawnSettled(sim, sp);
  });
  sample(sim);
  return sim;
}
function randomLand(sim){
  for(;;){
    var x = (sim.rnd()*sim.W)|0, y = (sim.rnd()*sim.H)|0;
    if(!sim.water[y*sim.W+x]) return [x, y];
  }
}
function spawn(sim, sp, x, y){
  var s = sim.p[sp], r = sim.rnd;
  var a = {id: sim.nextId++, sp: sp, x: x, y: y, female: r() < 0.5, age: 0, life: s.lifespan*(0.85 + r()*0.3),
    hunger: 0.15, thirst: 0.15, urge: 0, preg: -1, alive: true,
    act: "explore", tx: -1, ty: -1, tid: 0, busy: 0, busyKind: "", think: 0,
    dx: r() < 0.5 ? 1 : -1, dy: r() < 0.5 ? 1 : -1, mv: r(), chase: 0, memWater: null, why: "", scores: null,
    fat: 0, lonely: 0, disperse: 0, seen: {}};
  sim.agents.push(a); sim.byId.set(a.id, a);
  return a;
}
// An animal on a random land tile, set up like the world's starting animals: any age up to twice maturity, partly hungry and thirsty.
function spawnSettled(sim, sp){
  var pos = randomLand(sim), a = spawn(sim, sp, pos[0], pos[1]);
  a.age = sim.rnd() * sim.p[sp].mature * 2;
  a.hunger = sim.rnd()*0.4; a.thirst = sim.rnd()*0.4;
  return a;
}
// Adds up to n animals of a species to a running world, within the population cap, and returns how many were added.
// A species that had died out counts as present again. The history gets a sample at once, so the change shows while paused.
function addAnimals(sim, sp, n){
  var alive = 0;
  sim.agents.forEach(function(a){ if(a.alive) alive++; });
  var added = Math.max(0, Math.min(n, sim.p.world.cap - alive));
  for(var i = 0; i < added; i++) spawnSettled(sim, sp);
  if(added > 0){ sim.extinct[sp] = null; sample(sim); }
  return added;
}
function canMate(sim, a){
  var s = sim.p[a.sp];
  return a.alive && a.age >= s.mature && !(a.female && a.preg >= 0);
}
// The living animals by species and by 8-tile square of the map, so a search only looks at the species it is after.
function rebuildBuckets(sim){
  var b = {};
  SPECIES.forEach(function(sp){ b[sp] = []; for(var i = 0; i < sim.bw*sim.bh; i++) b[sp].push([]); });
  sim.agents.forEach(function(a){ if(a.alive) b[a.sp][((a.y/BUCKET)|0)*sim.bw + ((a.x/BUCKET)|0)].push(a); });
  sim.buckets = b;
}
// The nearest living animal of the given species within r tiles that passes pred (any, when pred is left out).
function nearestAgent(sim, a, r, species, pred){
  var best = null, bd = 1e9;
  var bx0 = Math.max(0, ((a.x-r)/BUCKET)|0), bx1 = Math.min(sim.bw-1, ((a.x+r)/BUCKET)|0);
  var by0 = Math.max(0, ((a.y-r)/BUCKET)|0), by1 = Math.min(sim.bh-1, ((a.y+r)/BUCKET)|0);
  for(var k = 0; k < species.length; k++) for(var by = by0; by <= by1; by++) for(var bx = bx0; bx <= bx1; bx++){
    var list = sim.buckets[species[k]][by*sim.bw+bx];
    for(var i = 0; i < list.length; i++){
      var o = list[i];
      if(o === a || !o.alive || (pred && !pred(o))) continue;
      var dx = o.x-a.x, dy = o.y-a.y, d = dx*dx + dy*dy;
      if(d <= r*r && (d < bd || (d === bd && o.id < best.id))){ bd = d; best = o; }
    }
  }
  return best;
}
// Tile offsets sorted by distance (row-major within a distance), so the first match is the nearest.
var OFFSETS = (function(){
  var R = 16, list = [];
  for(var dy = -R; dy <= R; dy++) for(var dx = -R; dx <= R; dx++) list.push([dx, dy, dx*dx + dy*dy]);
  list = list.filter(function(o){ return o[2] <= R*R; });
  list.forEach(function(o, k){ o.push(k); });
  list.sort(function(p, q){ return p[2] - q[2] || p[3] - q[3]; });
  return list;
})();
function nearestTile(sim, a, r, pred){
  var W = sim.W, H = sim.H, r2 = r*r;
  for(var k = 0; k < OFFSETS.length; k++){
    var o = OFFSETS[k];
    if(o[2] > r2) break;
    var x = a.x + o[0], y = a.y + o[1];
    if(x < 0 || y < 0 || x >= W || y >= H) continue;
    if(pred(y*W + x)) return y*W + x;
  }
  return -1;
}
function present(sim, sp){ return sim.p[sp].on !== 0 && sim.p[sp].start > 0; }
// A prey animal sheltering in a burrow can't be seen by predators.
// True when tile i is shelter for species sp.
function isShelter(sim, sp, i){
  var sh = DEF[sp].shelter;
  return sh === "burrows" ? sim.burrow[i] === 1 : sh ? sim.fertile[i] === PLANT_KINDS[sh] : false;
}
function hidden(sim, o){ return sim.p.rules.refuge && DEF[o.sp].shelter && isShelter(sim, o.sp, o.y*sim.W + o.x); }
// Prey switching: how often each prey species has been in sight lately (decays by half in about a minute).
function updateSightings(sim, a, s){
  var seen = a.seen, prey = DEF[a.sp].diet.filter(function(sp){ return DEF[sp]; });
  prey.forEach(function(sp){ seen[sp] = (seen[sp] || 0) * 0.99; });
  var r = s.vision, bx0 = Math.max(0, ((a.x-r)/BUCKET)|0), bx1 = Math.min(sim.bw-1, ((a.x+r)/BUCKET)|0);
  var by0 = Math.max(0, ((a.y-r)/BUCKET)|0), by1 = Math.min(sim.bh-1, ((a.y+r)/BUCKET)|0);
  for(var k = 0; k < prey.length; k++) for(var by = by0; by <= by1; by++) for(var bx = bx0; bx <= bx1; bx++){
    var list = sim.buckets[prey[k]][by*sim.bw+bx];
    for(var i = 0; i < list.length; i++){
      var o = list[i];
      if(!o.alive) continue;
      var dx = o.x - a.x, dy = o.y - a.y;
      if(dx*dx + dy*dy <= r*r) seen[o.sp] += 0.1;
    }
  }
}
// The prey species this predator is currently hunting: all of its diet, or with prey switching only those that
// make up at least switchShare of what it has been seeing (a rare prey drops out of its search image).
function huntable(sim, a){
  var def = DEF[a.sp];
  var animals = def.diet.filter(function(sp){ return DEF[sp]; });
  if(!sim.p.rules.preySwitching || animals.length < 2) return animals;
  var tot = 0; animals.forEach(function(sp){ tot += a.seen[sp] || 0; });
  if(tot <= 0) return animals;
  var keep = animals.filter(function(sp){ return (a.seen[sp] || 0) / tot >= sim.p.world.switchShare; });
  return keep.length ? keep : animals;
}
// Lonely search: an adult that hasn't found a partner for a while searches further, up to three times as far.
function mateRangeOf(sim, a){
  var s = sim.p[a.sp];
  if(!sim.p.rules.lonelySearch) return s.mateRange;
  return s.mateRange * (1 + Math.min(2, a.lonely / sim.p.world.lonelyTime));
}
function names(list){ return list.map(function(id){ return DEF[id] ? DEF[id].one.toLowerCase() : id; }).join(" or "); }
// A shore tile is drinkable unless ponds can run dry and its pond is empty.
function canDrink(sim, i){ return sim.shore[i] && (!sim.p.rules.pondsDry || sim.ponds[sim.shorePond[i]].level >= 1); }
// Scheduled droughts start at droughtAt and repeat every droughtEvery seconds (0: only once).
function scheduledDroughtEnd(sim){
  var w = sim.p.world, t = sim.t;
  if(!sim.p.rules.droughts || w.droughtAt <= 0 || t < w.droughtAt) return -1;
  var since = w.droughtEvery > 0 ? (t - w.droughtAt) % w.droughtEvery : t - w.droughtAt;
  return since < w.droughtLength ? t - since + w.droughtLength : -1;
}
function droughtEnd(sim){
  var e = scheduledDroughtEnd(sim);
  if(sim.manualDrought !== null && sim.t < sim.manualDrought) e = Math.max(e, sim.manualDrought);
  return e;
}
function inDrought(sim){ return droughtEnd(sim) > sim.t; }
// Growth multiplier from the season and any drought: scales plant regrowth and pond refill.
function envFactor(sim){
  var w = sim.p.world, f = 1;
  if(sim.p.rules.seasons && w.seasonSwing > 0) f *= Math.max(0, 1 + w.seasonSwing * Math.sin(2 * Math.PI * sim.t / w.yearLength));
  if(inDrought(sim)) f *= 1 - w.droughtSeverity;
  return f;
}
function nearestCarcass(sim, a, r){
  var best = null, bd = r*r + 1, diet = DEF[a.sp].diet;
  for(var i = 0; i < sim.carcasses.length; i++){
    var c = sim.carcasses[i], dx = c.x - a.x, dy = c.y - a.y, d = dx*dx + dy*dy;
    if(DEF[a.sp].scavenges ? c.sp === a.sp : diet.indexOf(c.sp) < 0) continue;
    if(d < bd){ bd = d; best = c; }
  }
  return best ? {c: best, d2: bd} : null;
}
function dist(a, x, y){ return Math.max(Math.abs(a.x-x), Math.abs(a.y-y)); }

/* The naive brain: flee if a predator is in sight, otherwise the most urgent need wins.
   This is a stand-in, not EcoSim's goal selection (no weights, no hysteresis, no planner). */
function decide(sim, a){
  var s = sim.p[a.sp], W = sim.W, def = DEF[a.sp];
  if(def.predators.length){
    // A desperate animal (hunger or thirst at 0.8 or more) only reacts to a predator that is very close.
    var desperate = Math.max(a.hunger, a.thirst) >= 0.8;
    var pr = nearestAgent(sim, a, desperate ? 2 : s.vision, def.predators);
    if(pr){
      var d = dist(a, pr.x, pr.y), who = DEF[pr.sp].one + " in sight at " + d + " tiles";
      var refuge = sim.p.rules.refuge && def.shelter, place = def.shelter === "burrows" ? "a burrow" : "the " + def.shelter;
      if(refuge && isShelter(sim, a.sp, a.y*W + a.x)){ a.act = "hide"; a.why = who + "; hiding in " + place; return; }
      var bt = refuge ? nearestTile(sim, a, s.vision, function(i){ return isShelter(sim, a.sp, i); }) : -1;
      if(bt >= 0){ a.act = "burrow"; a.tx = bt % W; a.ty = (bt / W)|0; a.why = who + "; running to " + place; return; }
      a.act = "flee"; a.tid = pr.id; a.tx = pr.x; a.ty = pr.y; a.why = who + (refuge ? "; no shelter in sight" : ""); return;
    }
  }
  var urge = canMate(sim, a) ? a.urge : 0;
  // Fat reserves: a plant eater with ripe food right beside it eats a little early to build a reserve.
  if(sim.p.rules.fatReserves && def.plants && a.fat < sim.p.world.fatMax && a.hunger >= 0.1 && a.hunger < s.actAt){
    var near = nearestTile(sim, a, 1, function(i){ return def.kinds.indexOf(sim.fertile[i]) >= 0 && sim.plant[i] >= 1; });
    if(near >= 0){ a.act = "food"; a.tx = near % W; a.ty = (near / W)|0; a.why = "Food right here; eating to build a reserve"; return; }
  }
  // Dispersal: a young adult leaves where it was born before settling, unless a need is pressing.
  if(a.disperse > 0 && Math.max(a.hunger, a.thirst) < 0.6){
    a.act = "disperse"; a.why = "Young adult leaving home to find its own range"; return;
  }
  var sc = [["food", a.hunger], ["water", a.thirst], ["mate", urge]];
  a.scores = sc;
  var top = sc[0];
  for(var i = 1; i < 3; i++) if(sc[i][1] > top[1]) top = sc[i];
  if(top[1] < s.actAt){ a.act = "explore"; a.why = "No need is above " + s.actAt + ", so it wanders"; return; }
  var need = top[0];
  if(need === "water"){
    var t = nearestTile(sim, a, s.vision, function(i){ return canDrink(sim, i); });
    if(t >= 0){ a.memWater = [t % W, (t / W)|0]; }
    if(t < 0 && sim.p.rules.waterMemory && a.memWater){ t = a.memWater[1]*W + a.memWater[0]; a.why = "Thirst wins; going to water seen before"; }
    else a.why = "Thirst wins" + (t >= 0 ? "" : sim.p.rules.pondsDry && nearestTile(sim, a, s.vision, function(i){ return sim.shore[i]; }) >= 0 ? "; the pond in sight is dry" : "; no water in sight");
    if(t >= 0){ a.act = "water"; a.tx = t % W; a.ty = (t / W)|0; return; }
  } else if(need === "food"){
    if(def.plants){
      var pt = nearestTile(sim, a, s.vision, function(i){ return def.kinds.indexOf(sim.fertile[i]) >= 0 && sim.plant[i] >= 1; });
      var sc2 = def.scavenges && sim.p.rules.carcasses ? nearestCarcass(sim, a, s.vision) : null;
      if(sc2 && (pt < 0 || sc2.d2 <= Math.pow(pt % W - a.x, 2) + Math.pow(((pt / W)|0) - a.y, 2))){
        a.act = "carrion"; a.tid = sc2.c.id; a.tx = sc2.c.x; a.ty = sc2.c.y; a.why = "Hunger wins; a carcass is the nearest food"; return;
      }
      a.why = "Hunger wins" + (pt >= 0 ? "" : "; no ripe " + def.diet.join(" or ") + " in sight");
      if(pt >= 0){ a.act = "food"; a.tx = pt % W; a.ty = (pt / W)|0; return; }
    } else {
      var prey = null, hunt = huntable(sim, a);
      if(def.prefers){
        for(var di = 0; di < hunt.length && !prey; di++){
          prey = nearestAgent(sim, a, s.vision, [hunt[di]], function(o){ return !hidden(sim, o); });
        }
      } else prey = nearestAgent(sim, a, s.vision, hunt, function(o){ return !hidden(sim, o); });
      var cc = sim.p.rules.carcasses ? nearestCarcass(sim, a, s.vision) : null;
      if(cc && (!prey || cc.d2 <= (prey.x-a.x)*(prey.x-a.x) + (prey.y-a.y)*(prey.y-a.y))){
        a.act = "carrion"; a.tid = cc.c.id; a.tx = cc.c.x; a.ty = cc.c.y; a.why = "Hunger wins; a carcass is the nearest food"; return;
      }
      var ignored = def.diet.filter(function(sp){ return DEF[sp] && hunt.indexOf(sp) < 0; });
      a.why = "Hunger wins" + (prey ? "; hunting the nearest " + DEF[prey.sp].one.toLowerCase() : "; no " + names(hunt) + (sim.p.rules.carcasses ? " or carcass" : "") + " in sight") +
        (ignored.length ? "; ignoring " + names(ignored) + ", seen too rarely lately" : "");
      if(prey){ if(a.act !== "food" || a.tid !== prey.id) a.chase = 0; a.act = "food"; a.tid = prey.id; a.tx = prey.x; a.ty = prey.y; return; }
    }
  } else {
    var mate = nearestAgent(sim, a, mateRangeOf(sim, a), [a.sp], function(o){ return o.female !== a.female && canMate(sim, o) && o.urge >= s.actAt; });
    a.why = "Mating urge wins" + (mate ? "" : "; no willing partner within " + Math.round(mateRangeOf(sim, a)) + " tiles");
    if(mate){ a.act = "mate"; a.tid = mate.id; a.tx = mate.x; a.ty = mate.y; return; }
  }
  a.act = "explore";
}

function walkable(sim, x, y){ return x >= 0 && y >= 0 && x < sim.W && y < sim.H && !sim.water[y*sim.W+x]; }
function stepToward(sim, a, tx, ty, away){
  var best = null, bd = away ? -1 : 1e9, cur = (a.x-tx)*(a.x-tx) + (a.y-ty)*(a.y-ty);
  var off = (sim.rnd()*8)|0;
  for(var k = 0; k < 8; k++){
    var n = N8[(k+off) & 7], nx = a.x+n[0], ny = a.y+n[1];
    if(!walkable(sim, nx, ny)) continue;
    var d = (nx-tx)*(nx-tx) + (ny-ty)*(ny-ty);
    if(away ? d > bd : d < bd){ bd = d; best = n; }
  }
  if(!best) return;
  if(!away && bd >= cur){ explore(sim, a); return; } // blocked by water: wander a step
  a.x += best[0]; a.y += best[1];
}
function explore(sim, a){
  if(sim.rnd() < 0.15 || !walkable(sim, a.x+a.dx, a.y+a.dy)){
    for(var tries = 0; tries < 8; tries++){
      var n = N8[(sim.rnd()*8)|0];
      if(walkable(sim, a.x+n[0], a.y+n[1])){ a.dx = n[0]; a.dy = n[1]; break; }
    }
  }
  if(walkable(sim, a.x+a.dx, a.y+a.dy)){ a.x += a.dx; a.y += a.dy; }
}
function byId(sim, id){ return sim.byId.get(id) || null; }
function kill(sim, a, cause){
  if(!a.alive) return;
  a.alive = false; a.cause = cause; sim.byId.delete(a.id);
  sim.deaths[a.sp][cause]++;
  sim.deathLog.push({t: sim.t, sp: a.sp, cause: cause, x: a.x, y: a.y});
  if(sim.deathLog.length > 6000) sim.deathLog.splice(0, 1000);
  if(sim.p.rules.carcasses && cause !== "eaten") sim.carcasses.push({id: a.id, sp: a.sp, x: a.x, y: a.y, meat: sim.p[a.sp].meat, until: sim.t + sim.p.world.carcassTime});
}
// Notes a kill for the page to show. Nothing in the simulation reads these, so they can't change a run.
function noteKill(sim, a, prey){
  var n = sim.kills[a.sp], k = {t: sim.t, by: a.sp, byId: a.id, byYoung: a.age < sim.p[a.sp].mature, byX: a.x, byY: a.y,
    sp: prey.sp, id: prey.id, young: prey.age < sim.p[prey.sp].mature, x: prey.x, y: prey.y};
  n[prey.sp] = (n[prey.sp] || 0) + 1;
  if(!sim.firstKill) sim.firstKill = k;
  sim.killLog.push(k); if(sim.killLog.length > 12) sim.killLog.shift();
}

function step(sim){
  var p = sim.p, W = sim.W, H = sim.H, rnd = sim.rnd, env = envFactor(sim);
  var rates = [0, DT / p.world.plantRegrow * env, DT / p.world.shrubRegrow * env, DT / p.world.browseRegrow * env];
  sim.env = env;
  var dr = inDrought(sim), lastD = sim.droughts[sim.droughts.length - 1];
  if(dr && (!lastD || lastD.to !== null)) sim.droughts.push({from: sim.t, to: null});
  if(!dr && lastD && lastD.to === null) lastD.to = sim.t;
  rebuildBuckets(sim);
  if(p.rules.plantsSpread){
    // Regrowth needs ripe plants nearby: bare patches recover slowly, from their edges.
    var floor = p.world.spreadFloor, fl = sim.fertList, plant = sim.plant;
    for(var q = 0; q < fl.length; q++){
      var i = fl[q];
      if(plant[i] >= 1) continue;
      var nb = sim.fertNb[q], nr = 0;
      for(var k = 0; k < nb.length; k++) if(plant[nb[k]] >= 1) nr++;
      var g = nb.length ? floor + (1 - floor) * nr / nb.length : 1;
      plant[i] = Math.min(1, plant[i] + rates[sim.fertile[i]] * g);
    }
  } else {
    for(var q2 = 0; q2 < sim.fertList.length; q2++){ var i2 = sim.fertList[q2]; if(sim.plant[i2] < 1) sim.plant[i2] = Math.min(1, sim.plant[i2] + rates[sim.fertile[i2]]); }
  }
  if(p.rules.pondsDry){
    for(var pi = 0; pi < sim.ponds.length; pi++){
      var pd = sim.ponds[pi], cap = pd.tiles * p.world.pondWater;
      pd.level = Math.min(cap, pd.level + cap / p.world.pondRefill * DT * env);
    }
  }
  if(sim.carcasses.length) sim.carcasses = sim.carcasses.filter(function(c){ return c.until > sim.t; });
  var alive = 0;
  sim.agents.forEach(function(a){ if(a.alive) alive++; });
  var list = sim.agents.slice();
  for(var j = 0; j < list.length; j++){
    var a = list[j];
    if(!a.alive) continue;
    var s = p[a.sp];
    var wasYoung = a.age < s.mature;
    a.age += DT;
    if(wasYoung && a.age >= s.mature && p.rules.dispersal){
      a.disperse = p.world.disperseTime;
      var dir = N8[(rnd()*8)|0]; a.dx = dir[0]; a.dy = dir[1];
    }
    if(a.disperse > 0) a.disperse -= DT;
    // Fat is burned before hunger rises.
    if(p.rules.fatReserves && a.fat > 0) a.fat = Math.max(0, a.fat - DT / s.hunger);
    else a.hunger += DT / s.hunger;
    a.thirst += DT / s.thirst;
    // Time an adult ready to mate has gone without seeing a willing partner.
    if(canMate(sim, a) && a.urge >= s.actAt) a.lonely += DT; else a.lonely = 0;
    // Hungry animals breed less: the urge grows more slowly as hunger rises.
    // In territorial species it stops growing while a same-sex adult rival is inside the territory.
    var rival = p.rules.territories && s.territory > 0 && canMate(sim, a) &&
      nearestAgent(sim, a, s.territory, [a.sp], function(o){ return o.female === a.female && o.age >= s.mature; });
    if(canMate(sim, a) && !rival) a.urge = Math.min(1, a.urge + DT / s.urge * (p.rules.hungryBreedSlower ? 1 - a.hunger : 1));
    if(a.hunger >= 1){ kill(sim, a, "hunger"); continue; }
    if(a.thirst >= 1){ kill(sim, a, "thirst"); continue; }
    if(a.age >= a.life){ kill(sim, a, "age"); continue; }
    if(a.female && a.preg >= 0){
      a.preg -= DT;
      if(a.preg < 0){
        var n = s.litterMin + ((rnd()*(s.litterMax - s.litterMin + 1))|0);
        for(var c = 0; c < n; c++){
          if(alive >= p.world.cap){ sim.capHits++; break; }
          spawn(sim, a.sp, a.x, a.y); alive++; sim.births[a.sp]++;
          sim.birthLog.push({t: sim.t, sp: a.sp}); if(sim.birthLog.length > 6000) sim.birthLog.splice(0, 1000);
        }
      }
    }
    if(a.busy > 0){
      a.busy -= DT;
      if(a.busy <= 0){
        if(a.busyKind === "eat"){
          var left = a.busyMeal - a.hunger;
          a.hunger = Math.max(0, a.hunger - a.busyMeal);
          if(p.rules.fatReserves && left > 0) a.fat = Math.min(p.world.fatMax, a.fat + left);
        }
        if(a.busyKind === "drink") a.thirst = 0;
        a.act = "explore"; a.think = 0;
      }
      continue;
    }
    a.think -= DT;
    // Re-decide once a second; a rabbit also re-decides at once when a fox comes into sight.
    var def = DEF[a.sp];
    if(a.think <= 0 && !def.plants && p.rules.preySwitching) updateSightings(sim, a, s);
    if(a.think <= 0 || (def.predators.length && a.act !== "flee" && a.act !== "burrow" && a.act !== "hide" &&
        nearestAgent(sim, a, Math.max(a.hunger, a.thirst) >= 0.8 ? 2 : s.vision, def.predators))){ decide(sim, a); a.think = 1; }
    // Moving targets: refresh position, drop dead ones.
    if(a.act === "food" && !def.plants || a.act === "mate" || a.act === "flee"){
      var o = byId(sim, a.tid);
      if(!o || !o.alive || dist(a, o.x, o.y) > (a.act === "mate" ? mateRangeOf(sim, a) : s.vision) + 1 ||
         (a.act === "food" && hidden(sim, o))){ a.act = "explore"; a.think = 0; }
      else { a.tx = o.x; a.ty = o.y; }
      if(a.act === "food"){
        a.chase += DT;
        if(p.rules.chaseGiveUp && a.chase > s.giveUp){ a.act = "explore"; a.think = 2; a.why = "Gave up the chase after " + s.giveUp + " s"; }
      }
    }
    // Arrival.
    if(a.act === "food" && def.plants && a.x === a.tx && a.y === a.ty){
      var ti = a.ty*W + a.tx;
      if(sim.plant[ti] >= 1){ sim.plant[ti] = 1 - s.bite; a.busy = 1; a.busyKind = "eat"; a.busyMeal = s.meal; a.why = "Eating a plant"; continue; }
      a.act = "explore"; a.think = 0;
    }
    if(a.act === "carrion" && dist(a, a.tx, a.ty) <= 1){
      var cidx = -1;
      for(var ci2 = 0; ci2 < sim.carcasses.length; ci2++) if(sim.carcasses[ci2].id === a.tid){ cidx = ci2; break; }
      if(cidx >= 0){ var cm = sim.carcasses[cidx].meat; sim.carcasses.splice(cidx, 1); sim.carrionEaten++; sim.carrionBy[a.sp] = (sim.carrionBy[a.sp] || 0) + 1; a.busy = 2; a.busyKind = "eat"; a.busyMeal = cm; a.why = "Eating a carcass"; continue; }
      a.act = "explore"; a.think = 0;
    }
    if(a.act === "food" && !def.plants && dist(a, a.tx, a.ty) <= 1){
      var prey = byId(sim, a.tid);
      kill(sim, prey, "eaten"); noteKill(sim, a, prey); a.busy = 2; a.busyKind = "eat"; a.busyMeal = p[prey.sp].meat; a.why = "Eating a " + DEF[prey.sp].one.toLowerCase(); continue;
    }
    if(a.act === "water" && sim.shore[a.y*W + a.x]){
      var wi2 = a.y*W + a.x;
      if(canDrink(sim, wi2)){
        if(p.rules.pondsDry) sim.ponds[sim.shorePond[wi2]].level -= 1;
        a.memWater = [a.x, a.y]; a.busy = 1.5; a.busyKind = "drink"; a.why = "Drinking"; continue;
      }
      if(a.x === a.tx && a.y === a.ty){ a.memWater = null; a.act = "explore"; a.think = 0; a.why = "The pond here is dry"; }
    }
    if(a.act === "water" && a.x === a.tx && a.y === a.ty){ a.memWater = null; a.act = "explore"; a.think = 0; }
    if(a.act === "mate" && dist(a, a.tx, a.ty) <= 1){
      var m = byId(sim, a.tid);
      if(m && canMate(sim, m) && canMate(sim, a)){
        var f = a.female ? a : m;
        f.preg = s.gestation; a.urge = 0; m.urge = 0; a.lonely = 0; m.lonely = 0;
        a.act = "explore"; m.act = "explore"; a.think = 0; m.think = 0;
        continue;
      }
    }
    // Movement.
    a.mv += s.speed * DT;
    while(a.mv >= 1){
      a.mv -= 1;
      if(a.act === "hide") break;
      if(a.act === "burrow" && a.x === a.tx && a.y === a.ty){ a.act = "hide"; break; }
      if(a.act === "disperse"){
        if(walkable(sim, a.x + a.dx, a.y + a.dy)){ a.x += a.dx; a.y += a.dy; } else explore(sim, a);
        continue;
      }
      if(a.act === "explore") explore(sim, a);
      else if(a.act === "flee") stepToward(sim, a, a.tx, a.ty, true);
      else stepToward(sim, a, a.tx, a.ty, false);
    }
  }
  sim.t += DT;
  if(sim.t >= sim.nextSample) sample(sim);
  // Drop the dead now and then.
  if(sim.agents.length > 64 && ((sim.t / DT) | 0) % 20 === 0) sim.agents = sim.agents.filter(function(a){ return a.alive; });
}
function counts(sim){
  var c = {plants: 0, shrubs: 0, browse: 0};
  SPECIES.forEach(function(sp){ c[sp] = 0; });
  sim.agents.forEach(function(a){ if(a.alive) c[a.sp]++; });
  for(var i = 0; i < sim.plant.length; i++) if(sim.plant[i] >= 1){ if(sim.fertile[i] === 1) c.plants++; else if(sim.fertile[i] === 2) c.shrubs++; else if(sim.fertile[i] === 3) c.browse++; }
  return c;
}
function sample(sim){
  var c = counts(sim), h = sim.hist;
  h.t.push(sim.t); h.plants.push(c.plants); h.shrubs.push(c.shrubs); h.browse.push(c.browse); h.env.push(+sim.env.toFixed(3));
  h.water.push(Math.round((sim.p.rules.pondsDry ? waterShare(sim) : 1) * 100));
  // Deaths so far by cause, all species together.
  CAUSES.forEach(function(c){ h["died:" + c].push(SPECIES.reduce(function(n, sp){ return n + sim.deaths[sp][c]; }, 0)); });
  SPECIES.forEach(function(sp){
    h[sp].push(c[sp]);
    if(c[sp] === 0 && sim.extinct[sp] === null && present(sim, sp)) sim.extinct[sp] = sim.t;
  });
  if(h.t.length > 3000){
    Object.keys(h).forEach(function(k){ h[k] = h[k].filter(function(_, i){ return i % 2 === 0; }); });
    sim.every *= 2;
  }
  sim.nextSample = sim.t + sim.every;
}

function waterShare(sim){
  var lv = 0, cap = 0;
  sim.ponds.forEach(function(pd){ lv += Math.max(0, pd.level); cap += pd.tiles * sim.p.world.pondWater; });
  return cap ? lv / cap : 1;
}

/* ---------------- Run summaries (used by batch runs and sweeps) ---------------- */
function statsFrom(arr, from){
  var mn = Infinity, mx = -Infinity, sum = 0, n = 0;
  for(var i = from; i < arr.length; i++){ var v = arr[i]; if(v < mn) mn = v; if(v > mx) mx = v; sum += v; n++; }
  return n ? {min: mn, max: mx, mean: sum / n} : {min: 0, max: 0, mean: 0};
}
// Cycle length from upward crossings of the mean, with a band so noise doesn't count as a cycle.
function estimatePeriod(t, v){
  var start = Math.floor(v.length * 0.1), st = statsFrom(v, start), band = (st.max - st.min) * 0.15;
  if(st.max - st.min < st.mean * 0.25) return {kind: "steady"};
  var below = false, ups = [];
  for(var i = start; i < v.length; i++){
    if(v[i] < st.mean - band) below = true;
    else if(below && v[i] > st.mean + band){ ups.push(t[i]); below = false; }
  }
  if(ups.length < 2) return {kind: "short"};
  return {kind: "cycle", period: (ups[ups.length-1] - ups[0]) / (ups.length - 1), cycles: ups.length - 1};
}
// A short account of how a species died out: its last five minutes of deaths and births, its food, its predators and
// any recent drought. Built from the run's own logs, so batch workers can send it back as text.
function extinctionStory(sim, sp){
  var te = sim.extinct[sp]; if(te === null) return "";
  var from = te - 300, def = DEF[sp], h = sim.hist, k = h.t.length - 1;
  while(k > 0 && h.t[k] > te) k--;
  var deaths = sim.deathLog.filter(function(d){ return d.sp === sp && d.t >= from && d.t <= te; });
  var born = sim.birthLog.filter(function(b){ return b.sp === sp && b.t >= from && b.t <= te; }).length;
  var by = {}; deaths.forEach(function(d){ by[d.cause] = (by[d.cause] || 0) + 1; });
  var words = {eaten: "eaten", hunger: "starved", thirst: "died of thirst", age: "old age"};
  var parts = Object.keys(by).sort(function(a, b){ return by[b] - by[a]; }).map(function(c){ return Math.round(by[c] / deaths.length * 100) + "% " + words[c]; });
  var lines = [def.name + " died out at " + fmtClock(te) + ". In their last 5 minutes " + deaths.length + " died" + (parts.length ? " (" + parts.join(", ") + ")" : "") + " and " + born + " were born."];
  var ctx = [];
  if(def.plants){
    var tiles = 0, kind = def.kinds[0], key = kind === 1 ? "plants" : kind === 2 ? "shrubs" : "browse";
    for(var i = 0; i < sim.fertile.length; i++) if(sim.fertile[i] === kind) tiles++;
    ctx.push(def.diet[0] + " " + Math.round(h[key][k] / Math.max(1, tiles) * 100) + "% ripe");
  } else def.diet.forEach(function(f){ if(DEF[f]) ctx.push(DEF[f].name.toLowerCase() + " " + h[f][k]); });
  def.predators.forEach(function(p){ ctx.push(DEF[p].name.toLowerCase() + " " + h[p][k]); });
  var dr = sim.droughts.filter(function(d){ return d.from <= te && (d.to === null || d.to >= from); })[0];
  if(dr) ctx.push(dr.to === null || dr.to >= te ? "during a drought" : "a drought ended " + Math.round((te - dr.to) / 60) + " min earlier");
  if(ctx.length) lines.push("At the end: " + ctx.join(", ") + ".");
  return lines.join(" ");
}
function fmtClock(t){ t = Math.floor(t); var m = Math.floor(t / 60), s2 = t % 60; return m + ":" + (s2 < 10 ? "0" : "") + s2; }
function anyExtinct(sim){ return SPECIES.some(function(sp){ return sim.extinct[sp] !== null; }); }
function summarize(sim, T){
  var h = sim.hist, n = h.t.length, half = 0;
  while(half < n - 1 && h.t[half] < sim.t / 2) half++;
  // Cycles are measured on all plant eaters together.
  var herb = h.t.map(function(_, i){ return SPECIES.reduce(function(sum, sp){ return sum + (DEF[sp].plants ? h[sp][i] : 0); }, 0); });
  var r = {seed: sim.p.world.seed, t: sim.t, T: T, survived: !anyExtinct(sim) && sim.t >= T,
    extinct: clone(sim.extinct), capHits: sim.capHits, carrion: sim.carrionEaten,
    plants: statsFrom(h.plants, half), period: estimatePeriod(h.t, herb), present: SPECIES.filter(function(sp){ return present(sim, sp); }),
    story: SPECIES.filter(function(sp){ return sim.extinct[sp] !== null; }).map(function(sp){ return extinctionStory(sim, sp); }).join(" ")};
  SPECIES.forEach(function(sp){ r[sp] = statsFrom(h[sp], half); });
  return r;
}
// Runs one seed to time T, stopping early once a species has died out.
function runSummary(params, seed, T){
  var p = clone(params); p.world.seed = seed;
  var sim = createSim(p);
  while(sim.t < T && !anyExtinct(sim)) step(sim);
  return summarize(sim, T);
}

return {createSim: createSim, step: step, addAnimals: addAnimals, counts: counts, summarize: summarize, runSummary: runSummary, clone: clone, DEFAULTS: DEFAULTS, SPECIES: SPECIES, SPECIES_DEFS: SPECIES_DEFS, DEF: DEF, CAUSES: CAUSES, DT: DT, waterShare: waterShare, droughtEnd: droughtEnd, inDrought: inDrought, extinctionStory: extinctionStory};
}

if(typeof module !== "undefined") module.exports = ecoCore;
