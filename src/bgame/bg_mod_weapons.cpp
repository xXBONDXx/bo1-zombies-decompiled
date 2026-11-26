// mod: weapons the engine makes out of a loaded one - not part of the original game.
//
// A clone is a copy of a loaded weapon's definitions (the variant and its WeaponDef) under a new name, with some values
// changed. It uses the base weapon's models, animations and sounds: no new asset is made or needed. Every weapon lookup
// by name goes through BG_LoadWeaponVariantDef (server and client), which asks BG_ModWeaponClone first, so the clone
// is a weapon of its own everywhere: its own index, ammo pool, PrecacheItem / GiveWeapon / HasWeapon in script.
//
// The Jet Gun (mods/jetgun) is the Death Machine (minigun_zm, common_zombie: on every zombie map) with no bullets,
// unlimited ammo and the engine's own overheating (BG_PlayerWeaponOverheatUpdate, g_weapon.cpp: heat while firing, a
// forced cool-down at 100%). Its pull and shred are scripted (mods/jetgun/maps/jetgun/_jetgun.gsc). The clone is made
// again on every lookup, from the base as it is now: common_zombie can be unloaded and loaded again between levels.

#include "bg_mod_weapons.h"
#include "bg_weapons.h"
#include <database/db_registry.h>
#include <qcommon/threads.h>
#include <universal/q_shared.h>

struct BG_ModWeaponCloneDef
{
    const char *name;
    const char *base;
    const char *displayName;
    float overheatRate; // heat per second while firing (100 = overheated)
    float cooldownRate; // heat lost per second while not firing
    float overheatEndVal; // an overheated weapon fires again at this heat
    WeaponVariantDef variant;
    WeaponDef def;
    const WeaponVariantDef *madeFrom; // the base the copy was made from: made again only when that changed
    const WeaponDef *madeFromDef;
};

static BG_ModWeaponCloneDef s_clones[] = {
    // about 4.5 s of fire to overheat; 3.3 s to cool off completely; fires again once fully cool
    { "jetgun_zm", "minigun_zm", "Jet Gun", 22.0f, 30.0f, 0.0f },
    // Pack-a-Punched: about 8 s of fire, cools faster, fires again at 25%
    { "jetgun_upgraded_zm", "minigun_zm", "Jet Gun (upgraded)", 12.5f, 40.0f, 25.0f },
};

static BG_ModWeaponCloneDef *BG_ModFindClone(const char *name)
{
    if ( !name )
        return 0;
    for ( int i = 0; i < (int)(sizeof(s_clones) / sizeof(s_clones[0])); ++i )
    {
        if ( !I_stricmp(s_clones[i].name, name) )
            return &s_clones[i];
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
    // the base weapon as it is loaded now (zone 0 holds the default assets: not loaded)
    WeaponVariantDef *base = 0;
    Sys_EnterCriticalSection(CRITSECT_DBHASH);
    XAssetEntryPoolEntry *entry = DB_FindXAssetEntry(ASSET_TYPE_WEAPON, c->base);
    if ( entry && entry->entry.zoneIndex )
        base = entry->entry.asset.header.weapon;
    Sys_LeaveCriticalSection(CRITSECT_DBHASH);
    if ( !base || !base->weapDef )
        return 0;
    if ( c->madeFrom == base && c->madeFromDef == base->weapDef )
        return &c->variant;
    c->madeFrom = base;
    c->madeFromDef = base->weapDef;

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
        if ( variant == &s_clones[i].variant || variant->weapDef == &s_clones[i].def )
            return true;
    }
    return false;
}
