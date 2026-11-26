// Checks the Mods menu's manifest code (src/qcommon/mod_manifest.cpp + mods/*/mod.cfg) against the + commands the old
// launcher builds (tools/horde_flags.js, tools/nightmare_flags.js: the lines every mod was tested with).
//
//   g++ -std=c++17 -o modtest tools/modtest/modtest.cpp src/qcommon/mod_manifest.cpp
//   node tools/modtest/check.mjs ./modtest
//
// For every combination it writes a selection, asks modtest for its + commands and for bo1_mod_zones on the map, and
// compares the dvars with the launcher's. Differences that change nothing in the game are taken out first (below).
import { execFileSync } from "node:child_process";
import { createRequire } from "node:module";
import { mkdirSync, mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { dirname, join } from "node:path";
import { fileURLToPath } from "node:url";

const require = createRequire(import.meta.url);
const root = join(dirname(fileURLToPath(import.meta.url)), "..", "..");
const hordeFlags = require(join(root, "tools", "horde_flags.js"));
const nightmareFlags = require(join(root, "tools", "nightmare_flags.js"));
const modtest = process.argv[2];
if (!modtest) { console.error("usage: node tools/modtest/check.mjs <modtest binary>"); process.exit(2); }
const mods = join(root, "mods");
const stateFile = join(mkdtempSync(join(tmpdir(), "modtest-")), "state.cfg");
const run = (...a) => execFileSync(modtest, [mods, ...a], { encoding: "utf8" }).trim();

// "+set a 1 +set fs_mods x y" -> { a: "1", fs_mods: "x y" }
function dvars(line) {
  const d = {};
  for (const part of line.split("+").map(s => s.trim()).filter(Boolean)) {
    const m = /^set (\S+) (.*)$/.exec(part);
    if (!m) throw new Error("not a +set: '" + part + "' in: " + line);
    d[m[1]] = m[2].trim();
  }
  return d;
}

// the launcher's mod part of the command line (tools/mod-launcher.hta args(), without paths, window and +devmap)
function launcher(o) {
  let a = "";
  if (o.mapkit) {
    if (o.horde) a = hordeFlags(o.hordeOpts).replace("+set fs_mods ", "+set fs_mods mapkit ") + " +set bo1_mod_mapkit " + o.mapkit;
    else {
      a = "+set fs_game mods/mapkit +set bo1_mod_mapkit " + o.mapkit;
      if (o.zinfo || o.noperks) a += " +set fs_mods mapkit" + (o.zinfo ? " zinfo" : "") + (o.noperks ? " noperks +set noperks 1" : "");
    }
  } else if (o.horde) a = hordeFlags(o.hordeOpts);
  else if (o.zinfo || o.noperks) a = "+set fs_mods" + (o.zinfo ? " zinfo" : "") + (o.noperks ? " noperks +set noperks 1" : "");
  if (!o.mapkit && (o.map == "zombie_pentagon" || o.map == "zombie_theater")) a = nightmareFlags(o.nightmare, a, o.map);
  return a;
}

function state(o) {
  let s = "";
  const h = o.hordeOpts;
  if (o.mapkit) s += "on mapkit\nopt mapkit bo1_mod_mapkit " + o.mapkit + "\n";
  if (o.horde) {
    s += "on horde\nopt horde horde_max_zombies " + h.n + "\nopt horde horde_start_round " + h.round + "\n";
    s += "opt horde horde_enemy_napalm " + (h.napalm ? 1 : 0) + "\nopt horde horde_enemy_sonic " + (h.sonic ? 1 : 0) + "\n";
    s += "opt horde horde_spawn_all " + (h.spawnAll ? 1 : 0) + "\nopt horde horde_unjam " + (h.unjam ? 1 : 0) + "\n";
    s += "opt horde horde_carryover " + (h.carryover ? 1 : 0) + "\n";
  }
  if (o.nightmare) s += "on nightmare\nopt nightmare nightmare_level " + o.nightmare + "\n";
  if (o.zinfo) s += "on zinfo\n";
  if (o.noperks) s += "on noperks\n";
  return s;
}

let cases = 0, failed = 0, longest = 0;
function check(o) {
  ++cases;
  // the launcher only offers napalm / shrieker on Five and Kino, and nightmare there without a mapkit map
  const specials = o.map == "zombie_pentagon" || o.map == "zombie_theater";
  const ho = o.hordeOpts = { n: o.n, round: o.round, napalm: o.napalm && specials && !o.mapkit, sonic: o.sonic && specials && !o.mapkit,
    zinfo: o.zinfo, spawnAll: o.spawnAll, unjam: o.unjam, noperks: o.noperks, carryover: o.carryover };
  const want = dvars(launcher(o));
  // the menu keeps the player's napalm / shrieker ticks on every map
  writeFileSync(stateFile, state({ ...o, hordeOpts: { ...ho, napalm: o.napalm, sonic: o.sonic } }));
  const line = run("args", stateFile);
  if (line.startsWith("ERROR")) { ++failed; console.log("FAIL (no line) " + JSON.stringify(o) + ": " + line); return; }
  longest = Math.max(longest, line.length);
  const got = dvars(line);
  const zones = run("zones", o.map, stateFile);
  // 1. bo1_mod_zones: the menu's line says "auto=<the most zones any map gets>" and the engine fills in the map's own
  //    zones when it loads. The engine sizes its memory from the number of names on the command line
  //    (physicalmemory.cpp), so that number must be the launcher's on the map that needs most (Kino, else Five), and
  //    never less than this map needs.
  const words = l => (l || "").split(" ").filter(Boolean).length;
  if (/^auto=/.test(got.bo1_mod_zones || "")) {
    const most = words(got.bo1_mod_zones.slice(5));
    const launcherMost = Math.max(...["zombie_pentagon", "zombie_theater"].map(map => {
      const sel = { ...o, map, hordeOpts: { ...ho, napalm: o.napalm && !o.mapkit, sonic: o.sonic && !o.mapkit } };
      return words(dvars(launcher(sel)).bo1_mod_zones);
    }));
    if (most < words(zones) || (!o.mapkit && most != launcherMost)) {
      ++failed; console.log("FAIL (memory) " + JSON.stringify(o) + ": command line names " + most + " zones, the launcher " + launcherMost + ", this map " + words(zones));
    }
    if (zones) got.bo1_mod_zones = zones; else delete got.bo1_mod_zones;
  }
  else if (zones) got.bo1_mod_zones = "(zones without auto) " + zones;
  // 2. the menu's own marker, and the shared player config the launcher always passes outside its mod part
  delete got.bo1_modargs; delete got.bo1_mod_sharedconfig;
  // 3. horde_enemy_napalm / _sonic 0 is the scripts' default (mods/_stack/maps/_modenemies/_napalm.gsc), and without
  //    zombie_temple loaded nothing reads them at all (the modules start from that zone's hook)
  for (const k of ["horde_enemy_napalm", "horde_enemy_sonic"]) {
    if (got[k] == "0" || !/zombie_temple/.test(got.bo1_mod_zones || "")) delete got[k];
    if (!/zombie_temple/.test(want.bo1_mod_zones || "")) delete want[k];
  }
  // 4. zinfo 1 is the counter's default (mods/zinfo/maps/zinfo/_hooks.gsc)
  if (got.zinfo == "1") delete got.zinfo;
  if (want.zinfo == "1") delete want.zinfo;
  // 5. a mapkit map alone: the launcher loads it as fs_game only, the menu always stacks it (fs_mods mapkit), which is
  //    what the launcher does as soon as the counter or no-perks is ticked
  if (o.mapkit && !want.fs_mods) want.fs_mods = "mapkit";
  // 6. nightmare on a map it does not list (mods/nightmare/mod.cfg "maps"): the menu's line still names it, since the
  //    map is picked later, and the engine leaves its hooks and zones out for that map (ModManifest_SupportsMap in
  //    Scr_ReadFile and ModManifest_ZonesForMap), which is the launcher not offering it there. Its folder as fs_game
  //    only moves the logs.
  if (o.nightmare && !specials) {
    got.fs_mods = (got.fs_mods || "").split(" ").filter(m => m != "nightmare").join(" ");
    if (!got.fs_mods) delete got.fs_mods;
    delete got.nightmare_level;
    if (got.fs_game == "mods/nightmare") delete got.fs_game;
  }
  const keys = [...new Set([...Object.keys(want), ...Object.keys(got)])].sort();
  const diff = keys.filter(k => want[k] !== got[k]).map(k => k + ": launcher '" + want[k] + "' menu '" + got[k] + "'");
  if (diff.length) { ++failed; if (failed <= 6) console.log("FAIL " + JSON.stringify(o) + "\n  " + diff.join("\n  ")); }
}

const base = { horde: false, n: 128, round: 1, napalm: true, sonic: true, zinfo: false, spawnAll: false, unjam: true,
  noperks: false, carryover: true, nightmare: 0, mapkit: "", map: "zombie_pentagon" };
const mapsToTry = ["zombie_pentagon", "zombie_theater", "zombie_cosmodrome", "zombie_temple"];
// every zombie limit the menu can set, on each map, with and without nightmare
for (let n = 24; n <= 1024; n += 8)
  for (const map of mapsToTry)
    for (const nightmare of [0, 1, 2])
      check({ ...base, horde: true, n, map, nightmare });
// every on/off combination at three sizes
for (const n of [24, 128, 600, 1000])
  for (let bits = 0; bits < 128; ++bits)
    for (const map of ["zombie_pentagon", "zombie_theater", "zombie_moon"])
      for (const nightmare of [0, 2])
        check({ ...base, horde: true, n, map, nightmare, napalm: !!(bits & 1), sonic: !!(bits & 2), zinfo: !!(bits & 4),
          spawnAll: !!(bits & 8), unjam: !!(bits & 16), noperks: !!(bits & 32), carryover: !!(bits & 64), round: bits & 8 ? 30 : 1 });
// without horde
for (const map of mapsToTry)
  for (const nightmare of [0, 1, 2])
    for (const zinfo of [false, true])
      for (const noperks of [false, true])
        check({ ...base, map, nightmare, zinfo, noperks });
// mapkit maps (Five), alone and under horde
for (const mapkit of ["aldric_sanatorium", "sluice_works", "relay_station", "mapkit_room", "mapkit_test"])
  for (const horde of [false, true])
    for (const zinfo of [false, true])
      for (const noperks of [false, true])
        check({ ...base, mapkit, horde, zinfo, noperks });

// The weapon mods (no launcher to compare with): the manifest features they rely on.
const expect = (what, cond, detail) => { ++cases; if (!cond) { ++failed; console.log("FAIL " + what + (detail ? ": " + detail : "")); } };
const sel = s => { writeFileSync(stateFile, s); return { args: run("args", stateFile), state: run("state", stateFile),
  zones: map => run("zones", map, stateFile) }; };
{ // requires: ticking Pack-a-Box ticks the Wonder Weapons Pack; its zones then follow the pack's options' defaults
  const r = sel("on packabox\n");
  expect("requires", /^on wonderweapons$/m.test(r.state) && /^on packabox$/m.test(r.state), r.state);
  expect("pack zones on Five", r.zones("zombie_pentagon") == "zombie_theater zombie_moon zombie_coast zombie_temple zombie_cod5_factory", r.zones("zombie_pentagon"));
  expect("pack zones on Kino", r.zones("zombie_theater") == "zombie_pentagon zombie_moon zombie_coast zombie_temple zombie_cod5_factory", r.zones("zombie_theater"));
  expect("pack zones elsewhere", r.zones("zombie_cod5_prototype").split(" ").length == 6, r.zones("zombie_cod5_prototype"));
  expect("pack memory names", /bo1_mod_zones auto=(\S+ ){5}\S+$/.test(r.args), r.args);
}
{ // an option at its default is not on the command line, and its zone rule still counts (manifest default)
  const r = sel("on wonderweapons\nopt wonderweapons wonder_coast 0\n");
  expect("default not written", !/wonder_moon|wonder_wavegun|wonder_dolls/.test(r.args) && /wonder_coast 0/.test(r.args), r.args);
  expect("option off drops its zone", !/zombie_coast/.test(r.zones("zombie_pentagon")) && /zombie_moon/.test(r.zones("zombie_pentagon")), r.zones("zombie_pentagon"));
}
{ // a default of a mod that is off counts for nothing (horde's specials stay off a map-kit map only when mapkit is on)
  const r = sel("on horde\n");
  expect("other mod's default ignored", r.zones("zombie_pentagon") == "zombie_temple", r.zones("zombie_pentagon"));
  const k = sel("on horde\non mapkit\n");
  expect("unless", k.zones("zombie_pentagon") == "", k.zones("zombie_pentagon"));
}
{ // every map the weapon mods can borrow from at once: 9, within the engine's 10
  const r = sel("on wonderweapons\nopt wonderweapons wonder_dolls 1\non moreweapons\nopt moreweapons moreweapons_waw2 1\non nightmare\n");
  expect("nine maps allowed", !/^ERROR/.test(r.args) && /auto=(\S+ ){8}\S+$/.test(r.args), r.args);
  expect("nine maps on Nacht", r.zones("zombie_cod5_prototype").split(" ").length == 9, r.zones("zombie_cod5_prototype"));
}
{ // more than ten is refused with a message (a mod of its own here: the shipped ones cannot reach eleven)
  const dir = mkdtempSync(join(tmpdir(), "modtest-cap-"));
  mkdirSync(join(dir, "big"));
  writeFileSync(join(dir, "big", "mod.cfg"), "zones * " + Array.from({ length: 11 }, (_, i) => "zone" + i).join(" ") + "\n");
  writeFileSync(stateFile, "on big\n");
  const out = execFileSync(modtest, [dir, "args", stateFile], { encoding: "utf8" }).trim();
  expect("zone cap", /^ERROR .*need 11 .*can load 10/.test(out), out);
}
{ // unticking the pack unticks Pack-a-Box
  writeFileSync(stateFile, "on packabox\n");
  expect("state round trip", /^on packabox$/m.test(run("state", stateFile)));
}
{ // every new mod together fits the command line
  const r = sel("on multiplier\nopt multiplier mult_prices 200\non moreweapons\non wallguns\non boxcontrol\non wonderweapons\non packabox\non zinfo\non quickrestart\n");
  expect("weapon mods together", !/^ERROR/.test(r.args), r.args);
}

console.log(cases + " combinations, " + failed + " differ from the launcher; longest mod command line " + longest + " characters");
process.exit(failed ? 1 : 0);
