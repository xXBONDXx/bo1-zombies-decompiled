// FS_MODS BASE - not part of the original game. Run by the engine after the level main only when +set bo1_mod_zones
// loaded zombie_coast.ff (Scr_LoadLevel, g_modZoneLevelScripts). Each stacked mod registers what it starts here in its
// maps\<name>\_hooks.gsc: maps\_modstack::add( "mod_zones/zombie_coast::main", <func> ) (see maps\_modenemy.gsc).

main()
{
	// mods/wonderweapons (maps\_modweapons::zone_weapons_init): Call of the Dead's weapons, set up by zombie_coast.gsc on
	// its own map
	if ( !IsDefined( level.mod_zone_weapon_init ) )
		level.mod_zone_weapon_init = [];
	level.mod_zone_weapon_init["humangun_zm"] = maps\_zombiemode_weap_humangun::init;
	level.mod_zone_weapon_init["sniper_explosive_zm"] = maps\_zombiemode_weap_sniper_explosive::init;
	maps\_modstack::run( "mod_zones/zombie_coast::main" );
}
