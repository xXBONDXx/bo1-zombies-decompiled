#pragma once

// mod: mod manifests (mods/<name>/mod.cfg) - not part of the original game.
//
// A manifest tells the game's Mods menu (src/ui/ui_modmenu.cpp) what a mod is called, which maps it works on, which
// options it has and which + commands start it. This file and mod_manifest.cpp are plain C++ with no engine includes:
// the menu, the start-up relaunch (win_main.cpp) and tools/modtest (a native test, see tools/modtest/README.md) share
// them. The manifest format is documented in mods/README.md.

#define MODM_MAX_MODS 24
#define MODM_MAX_OPTIONS 12
#define MODM_MAX_CHOICES 12
#define MODM_MAX_SETS 8
#define MODM_MAX_MAPS 12
#define MODM_MAX_ZONE_RULES 8
#define MODM_MAX_STACKS 4
#define MODM_MAX_IFS 4
#define MODM_NAME 64
#define MODM_DVAR 48

// the engine's command line: sys_cmdline holds 1024 characters and Com_ParseCommandLine 64 '+' lines (win_main.cpp,
// common.cpp); the mod part must leave room for the launcher's own settings (paths, window)
#define MODM_ARGS_MAX_CHARS 860
#define MODM_ARGS_MAX_LINES 48
// the engine loads at most this many bo1_mod_zones zones (BO1_MOD_ZONES_MAX, db_registry.h)
#define MODM_MAX_EXTRA_ZONES 10
// more than this many is more than the engine was measured with (L62: six on Kino): the menu says so
#define MODM_TESTED_EXTRA_ZONES 6

enum ModOptionType
{
    MODOPT_BOOL,
    MODOPT_INT,
    MODOPT_CHOICE,
};

struct ModChoice
{
    char value[MODM_DVAR];
    char text[64];
};

struct ModOption
{
    char dvar[MODM_DVAR];
    int type;
    char label[64];
    char hint[192];
    int def; // bool / int: the default value; choice: the default's index
    char defValue[MODM_DVAR]; // choice: the default as the option line names it
    int min;
    int max;
    int step;
    bool always; // write the dvar on the command line even at its default
    bool capacity; // int: size the engine's limits for this many zombies (ModManifest_BuildArgs)
    int choiceCount;
    ModChoice choices[MODM_MAX_CHOICES];
    int value; // the menu's state: bool / int value, or the picked choice's index
};

struct ModSet
{
    char dvar[MODM_DVAR];
    char value[64];
};

struct ModZoneRule
{
    char map[MODM_DVAR]; // a map name, or "*"
    char zones[256]; // space separated
    int ifCount; // the rule counts when any of these dvars is on: set, and not "0" (none listed: always)
    char ifDvars[MODM_MAX_IFS][MODM_DVAR];
    int unlessCount; // ... and none of these is on
    char unlessDvars[MODM_MAX_IFS][MODM_DVAR];
};

struct ModInfo
{
    char name[MODM_NAME]; // the folder: mods/<name>
    char title[64];
    char description[256];
    char mapsLabel[64]; // shown in the menu, e.g. "Five and Kino"
    int order; // place in fs_mods (lower first)
    int gamedir; // > 0: may be fs_game (logs and saves in mods/<name>); the lowest number among the enabled mods wins
    bool nostack; // only sets dvars: not put in fs_mods
    int mapCount; // 0 = every map
    char maps[MODM_MAX_MAPS][MODM_DVAR];
    int setCount;
    ModSet sets[MODM_MAX_SETS];
    int offSetCount; // set when the mod is stacked by another mod ("stack") but not enabled itself
    ModSet offSets[MODM_MAX_SETS];
    int stackCount; // mods put in fs_mods together with this one
    char stacks[MODM_MAX_STACKS][MODM_NAME];
    int needCount; // zones (maps) that must be installed, with the pack that has them: the menu refuses the mod without
    char needZones[MODM_MAX_STACKS][MODM_DVAR];
    char needPacks[MODM_MAX_STACKS][64];
    int requireCount; // mods that must be on whenever this one is (ModManifest_SetEnabled)
    char required[MODM_MAX_STACKS][MODM_NAME];
    int conflictCount; // mods that cannot be on together with this one (ModManifest_SetEnabled)
    char conflicts[MODM_MAX_STACKS][MODM_NAME];
    int optionCount;
    ModOption options[MODM_MAX_OPTIONS];
    int zoneRuleCount;
    ModZoneRule zoneRules[MODM_MAX_ZONE_RULES];
    bool enabled; // the menu's state
};

// a dvar's state: 1 set to something other than "0", 0 set to "0", -1 not set (the option's default in its manifest
// counts then: an option at its default is not on the command line)
typedef int (*ModDvarOnFn)(const char *dvar);

bool ModManifest_ValidName(const char *name);
void ModManifest_Init(ModInfo *mod, const char *name);
// text: the contents of mod.cfg. false: err says what is wrong (the mod is then left out of the menu)
bool ModManifest_Parse(ModInfo *mod, const char *text, char *err, int errSize);
void ModManifest_Sort(ModInfo *mods, int count);
const ModInfo *ModManifest_Find(const ModInfo *mods, int count, const char *name);
bool ModManifest_SupportsMap(const ModInfo *mod, const char *mapName);
// turns a mod on or off. On: also the mods it requires ("requires", and theirs), and off the mods any of those conflict
// with ("conflicts", from either side). Off: also the mods that require it.
void ModManifest_SetEnabled(ModInfo *mods, int count, int index, bool enabled);

// the saved selection (players/bo1_mods.cfg): "on <mod>" and "opt <mod> <dvar> <value>" lines
void ModManifest_ApplyState(ModInfo *mods, int count, const char *stateText);
int ModManifest_WriteState(const ModInfo *mods, int count, char *out, int size);

// the + commands for the enabled mods ("" when none is enabled). false: err (too long for the command line)
bool ModManifest_BuildArgs(const ModInfo *mods, int count, char *out, int size, char *err, int errSize);

// a zone's file is installed (a DLC map pack may not be): zones that are not are left out of every list below, and so
// do not count towards MODM_MAX_EXTRA_ZONES. Not set: every zone counts as installed (tools/modtest).
typedef bool (*ModZoneInstalledFn)(const char *zone);
void ModManifest_SetZoneInstalled(ModZoneInstalledFn fn);
// the number of other maps' zones the selection loads at most on one map (the names after "auto=" in its + commands)
int ModManifest_ArgsZoneCount(const char *args);

// bo1_mod_zones for a map (the command line says "auto=..."): the zone rules of the stacked mods (fs_mods order)
// that support the map
void ModManifest_ZonesForMap(const ModInfo *mods, int count, const char (*stack)[MODM_NAME], int stackCount,
    const char *mapName, ModDvarOnFn dvarOn, char *out, int size);
