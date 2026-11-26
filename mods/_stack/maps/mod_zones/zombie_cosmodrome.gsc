// FS_MODS BASE - not part of the original game. Run by the engine after the level main only when +set bo1_mod_zones
// loaded zombie_cosmodrome.ff (Scr_LoadLevel, g_modZoneLevelScripts). Each stacked mod registers what it starts here in its
// maps\<name>\_hooks.gsc: maps\_modstack::add( "mod_zones/zombie_cosmodrome::main", <func> ) (see maps\_modenemy.gsc).

main()
{
	// L62: the space monkeys (maps\_modenemies\_monkey links Ascension's monkey AI script), taken from here as Shangri-La's
	if ( !IsDefined( level.mod_zone_enemy_init ) )
		level.mod_zone_enemy_init = [];
	level.mod_zone_enemy_init["monkey"] = maps\_modenemies\_monkey::init;
	// mods/wonderweapons (maps\_modweapons::zone_weapons_init): Ascension's Gersch Device and Matryoshka Dolls, given the way
	// zombie_cosmodrome.gsc's offhand_weapon_give_override does
	if ( !IsDefined( level.mod_zone_weapon_init ) )
		level.mod_zone_weapon_init = [];
	if ( !IsDefined( level.mod_zone_weapon_give ) )
		level.mod_zone_weapon_give = [];
	level.mod_zone_weapon_init["zombie_black_hole_bomb"] = maps\_zombiemode_weap_black_hole_bomb::init;
	level.mod_zone_weapon_give["zombie_black_hole_bomb"] = maps\_zombiemode_weap_black_hole_bomb::player_give_black_hole_bomb;
	level.mod_zone_weapon_init["zombie_nesting_dolls"] = maps\_zombiemode_weap_nesting_dolls::init;
	level.mod_zone_weapon_give["zombie_nesting_dolls"] = maps\_zombiemode_weap_nesting_dolls::player_give_nesting_dolls;
	maps\_modstack::run( "mod_zones/zombie_cosmodrome::main" );
}
