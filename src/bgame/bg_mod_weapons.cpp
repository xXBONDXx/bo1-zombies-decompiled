// mod: weapons the engine makes out of a loaded one - not part of the original game.
//
// A clone is a copy of a loaded weapon's definitions (the variant and its WeaponDef) under a new name, with some values
// changed. It uses the base weapon's models, animations and sounds: no new asset is made or needed. Every weapon lookup
// by name goes through BG_LoadWeaponVariantDef (server and client), which asks BG_ModWeaponClone first, so the clone
// is a weapon of its own everywhere: its own index, ammo pool, PrecacheItem / GiveWeapon / HasWeapon in script.
//
// mods/freeguns lists its own clones (weaponclones.txt, BG_ModReadCloneFile): Black Ops guns with a free model from
// the mod's mod.ff in place of theirs.
// The Jet Gun (mods/jetgun) is the Death Machine (minigun_zm, common_zombie: on every zombie map) with no bullets,
// unlimited ammo and the engine's own overheating (BG_PlayerWeaponOverheatUpdate, g_weapon.cpp: heat while firing, a
// forced cool-down at 100%). Its pull and shred are scripted (mods/jetgun/maps/jetgun/_jetgun.gsc). The clone is made
// again on every lookup, from the base as it is now: common_zombie can be unloaded and loaded again between levels.

#include "bg_mod_weapons.h"
#include "bg_weapons.h"
#include <database/db_registry.h>
#include <qcommon/threads.h>
#include <qcommon/common.h>
#include <universal/com_files.h>
#include <universal/q_shared.h>

#include <string.h>

struct BG_ModWeaponCloneDef
{
    const char *name;
    const char *base;
    const char *displayName;
    const char *model; // a model of its own (gun and world), e.g. mods/freeguns; NULL: the base gun's
    bool jetgun; // the Jet Gun's changes (no bullets, overheating, unlimited ammo)
    float overheatRate; // heat per second while firing (100 = overheated)
    float cooldownRate; // heat lost per second while not firing
    float overheatEndVal; // an overheated weapon fires again at this heat
    WeaponVariantDef variant;
    WeaponDef def;
    const WeaponVariantDef *madeFrom; // the base the copy was made from: made again only when that changed
    const WeaponDef *madeFromDef;
    const XModel *madeWithModel;
    XModel *gunModels[16]; // the model arrays (WeaponDef::gunXModel / worldModel hold 16, one per attachment variant)
    XModel *worldModels[16];
};

static BG_ModWeaponCloneDef s_clones[] = {
    // about 4.5 s of fire to overheat; 3.3 s to cool off completely; fires again once fully cool
    { "jetgun_zm", "minigun_zm", "Jet Gun", 0, true, 22.0f, 30.0f, 0.0f },
    // Pack-a-Punched: about 8 s of fire, cools faster, fires again at 25%
    { "jetgun_upgraded_zm", "minigun_zm", "Jet Gun (upgraded)", 0, true, 12.5f, 40.0f, 25.0f },
};

// The clones a mod lists in weaponclones.txt (mods/freeguns: tools/weaponkit makes it), read once through the file
// system (the stacked mods' folders), one per line:   <name> <base weapon> <model> "<display name>"
// The model is an xmodel the mod's mod.ff brings (fs_game: DB_ModFileExists); without it the clone is not made.
#define BG_MOD_FILE_CLONES_MAX 64
static BG_ModWeaponCloneDef *s_fileClones;
static int s_fileCloneCount;
static bool s_fileClonesRead;

static char *BG_ModCopyString(const char *s, int len)
{
    char *out = new char[len + 1];
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static void BG_ModReadCloneFile()
{
    void *buf = 0;

    s_fileClonesRead = true;
    const int len = FS_ReadFile("weaponclones.txt", &buf);
    if ( len <= 0 || !buf )
        return;
    s_fileClones = new BG_ModWeaponCloneDef[BG_MOD_FILE_CLONES_MAX];
    memset(s_fileClones, 0, sizeof(BG_ModWeaponCloneDef) * BG_MOD_FILE_CLONES_MAX);
    const char *p = (const char *)buf;
    const char *end = p + len;
    while ( p < end && s_fileCloneCount < BG_MOD_FILE_CLONES_MAX )
    {
        const char *words[4];
        int lens[4];
        int count = 0;
        while ( p < end && *p != '\n' )
        {
            while ( p < end && (*p == ' ' || *p == '\t' || *p == '\r') )
                ++p;
            if ( p >= end || *p == '\n' || (p[0] == '/' && p + 1 < end && p[1] == '/') )
                break;
            const bool quoted = *p == '"';
            if ( quoted )
                ++p;
            const char *w = p;
            while ( p < end && *p != '\n' && *p != '\r' && (quoted ? *p != '"' : (*p != ' ' && *p != '\t')) )
                ++p;
            if ( count < 4 )
            {
                words[count] = w;
                lens[count++] = (int)(p - w);
            }
            if ( quoted && p < end && *p == '"' )
                ++p;
        }
        while ( p < end && *p != '\n' )
            ++p; // the rest of a comment
        if ( p < end )
            ++p;
        if ( count < 3 )
            continue;
        BG_ModWeaponCloneDef *c = &s_fileClones[s_fileCloneCount++];
        c->name = BG_ModCopyString(words[0], lens[0]);
        c->base = BG_ModCopyString(words[1], lens[1]);
        c->model = BG_ModCopyString(words[2], lens[2]);
        c->displayName = count > 3 ? BG_ModCopyString(words[3], lens[3]) : c->name;
    }
    FS_FreeFile(buf);
    Com_Printf(17, "mod weapons: %d weapons from weaponclones.txt\n", s_fileCloneCount);
}

static BG_ModWeaponCloneDef *BG_ModFindClone(const char *name)
{
    if ( !name )
        return 0;
    for ( int i = 0; i < (int)(sizeof(s_clones) / sizeof(s_clones[0])); ++i )
    {
        if ( !I_stricmp(s_clones[i].name, name) )
            return &s_clones[i];
    }
    if ( !s_fileClonesRead )
        BG_ModReadCloneFile();
    for ( int i = 0; i < s_fileCloneCount; ++i )
    {
        if ( !I_stricmp(s_fileClones[i].name, name) )
            return &s_fileClones[i];
    }
    return 0;
}

bool BG_IsModWeaponCloneName(const char *name)
{
    return BG_ModFindClone(name) != 0;
}

WeaponVariantDef *BG_ModWeaponClone(const char *name)
{
    BG_ModWeaponCloneDef *c = BG_ModFindClone(name);
    if ( !c )
        return 0;
    // the base weapon and the clone's own model as they are loaded now (zone 0 holds the default assets: not loaded)
    WeaponVariantDef *base = 0;
    XModel *model = 0;
    Sys_EnterCriticalSection(CRITSECT_DBHASH);
    XAssetEntryPoolEntry *entry = DB_FindXAssetEntry(ASSET_TYPE_WEAPON, c->base);
    if ( entry && entry->entry.zoneIndex )
        base = entry->entry.asset.header.weapon;
    if ( c->model )
    {
        XAssetEntryPoolEntry *modelEntry = DB_FindXAssetEntry(ASSET_TYPE_XMODEL, c->model);
        if ( modelEntry && modelEntry->entry.zoneIndex )
            model = modelEntry->entry.asset.header.model;
    }
    Sys_LeaveCriticalSection(CRITSECT_DBHASH);
    if ( !base || !base->weapDef || (c->model && !model) )
        return 0;
    if ( c->madeFrom == base && c->madeFromDef == base->weapDef && c->madeWithModel == model )
        return &c->variant;
    c->madeFrom = base;
    c->madeFromDef = base->weapDef;
    c->madeWithModel = model;

    c->variant = *base;
    c->def = *base->weapDef;
    c->variant.weapDef = &c->def;
    c->variant.szInternalName = c->name;
    c->variant.szDisplayName = c->displayName;
    c->variant.szAmmoName = c->name; // an ammo and clip pool of its own (the Death Machine power-up keeps its own)
    c->variant.szClipName = c->name;
    c->variant.szAltWeaponName = "";
    c->variant.altWeaponIndex = 0;

    WeaponDef *d = &c->def;
    if ( model )
    {
        // the new model in the hands and in the world (and in the Mystery Box); the base gun's arms, animations,
        // sounds, effects and numbers stay
        for ( int i = 0; i < 16; ++i )
        {
            c->gunModels[i] = model;
            c->worldModels[i] = model;
        }
        d->gunXModel = c->gunModels;
        d->worldModel = c->worldModels;
    }
    if ( !c->jetgun )
        return &c->variant;
    d->overheatWeapon = 1;
    d->overheatRate = c->overheatRate;
    d->cooldownRate = c->cooldownRate;
    d->overheatEndVal = c->overheatEndVal;
    d->coolWhileFiring = false;
    d->unlimitedAmmo = true;
    d->damage = 0;
    d->playerDamage = 0;
    // no bullets (Bullet_Fire, DrawBulletImpacts: BG_ModWeaponFiresNothing), so no tracers, impacts, flash or gun shots;
    // the spin-up, spin loop and spin-down sounds stay: the turbine
    d->tracerFrequency = 0;
    d->impactType = IMPACT_TYPE_NONE;
    d->viewFlashEffect = 0;
    d->worldFlashEffect = 0;
    d->viewShellEjectEffect = 0;
    d->worldShellEjectEffect = 0;
    d->viewLastShotEjectEffect = 0;
    d->worldLastShotEjectEffect = 0;
    d->fireSound = "";
    d->fireSoundPlayer = "";
    return &c->variant;
}

bool BG_ModWeaponFiresNothing(const WeaponVariantDef *variant)
{
    if ( !variant )
        return false;
    for ( int i = 0; i < (int)(sizeof(s_clones) / sizeof(s_clones[0])); ++i )
    {
        if ( s_clones[i].jetgun && (variant == &s_clones[i].variant || variant->weapDef == &s_clones[i].def) )
            return true;
    }
    return false;
}
