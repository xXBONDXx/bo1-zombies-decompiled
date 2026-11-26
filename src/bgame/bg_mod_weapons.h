#pragma once

// mod: weapons the engine makes out of a loaded one - not part of the original game. See bg_mod_weapons.cpp.

struct WeaponVariantDef;

// the clone of that name, (re)made from its base weapon; NULL: not a clone name, or its base weapon is not loaded
WeaponVariantDef *BG_ModWeaponClone(const char *name);
bool BG_IsModWeaponCloneName(const char *name);
// the clone's trigger fires no bullets (its effect is scripted)
bool BG_ModWeaponFiresNothing(const WeaponVariantDef *variant);
