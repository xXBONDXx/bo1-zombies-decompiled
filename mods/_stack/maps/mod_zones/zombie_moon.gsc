// FS_MODS BASE - not part of the original game. Run by the engine after the level main only when +set bo1_mod_zones
// loaded zombie_moon.ff (Scr_LoadLevel, g_modZoneLevelScripts). Each stacked mod registers what it starts here in its
// maps\<name>\_hooks.gsc: maps\_modstack::add( "mod_zones/zombie_moon::main", <func> ) (see maps\_modenemy.gsc).

main()
{
	// mods/wonderweapons (maps\_modweapons::zone_weapons_init): Moon's Wave Gun, QED and Gersch Device; the two grenades are
	// given the way zombie_moon.gsc's offhand_weapon_give_override does
	if ( !IsDefined( level.mod_zone_weapon_init ) )
		level.mod_zone_weapon_init = [];
	if ( !IsDefined( level.mod_zone_weapon_give ) )
		level.mod_zone_weapon_give = [];
	level.mod_zone_weapon_init["microwavegundw_zm"] = maps\_zombiemode_weap_microwavegun::init;
	level.mod_zone_weapon_init["zombie_quantum_bomb"] = ::quantum_bomb_init;
	level.mod_zone_weapon_give["zombie_quantum_bomb"] = maps\_zombiemode_weap_quantum_bomb::player_give_quantum_bomb;
	level.mod_zone_weapon_init["zombie_black_hole_bomb"] = maps\_zombiemode_weap_black_hole_bomb::init;
	level.mod_zone_weapon_give["zombie_black_hole_bomb"] = maps\_zombiemode_weap_black_hole_bomb::player_give_black_hole_bomb;
	maps\_modstack::run( "mod_zones/zombie_moon::main" );
}


// Moon calls init_registration (the QED's results table) before maps\_zombiemode::main and init after it. The results
// that the blockers, perks and power-ups register from their own init on Moon are not there on another map: the QED
// picks among the rest.
quantum_bomb_init()
{
	maps\_zombiemode_weap_quantum_bomb::init_registration();
	maps\_zombiemode_weap_quantum_bomb::init();
}
