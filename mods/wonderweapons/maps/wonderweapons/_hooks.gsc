// WONDER WEAPONS PACK - not part of the original game. With +set fs_mods "... wonderweapons" (mods/_stack/maps/_modstack.gsc).

register()
{
	maps\_modstack::add( "_zombiemode_ffotd::main_start", maps\wonderweapons\_wonderweapons::main_start );
	maps\_modstack::add( "_zombiemode_ffotd::main_end", maps\_modweapons::fix_wall_hints );
	// the weapons whose scripts live in another map's zone (mods/_stack/maps/mod_zones/<zone>.gsc names them)
	maps\_modstack::add( "mod_zones/zombie_coast::main", maps\_modweapons::zone_weapons_init );
	maps\_modstack::add( "mod_zones/zombie_temple::main", maps\_modweapons::zone_weapons_init );
	maps\_modstack::add( "mod_zones/zombie_moon::main", maps\_modweapons::zone_weapons_init );
	maps\_modstack::add( "mod_zones/zombie_cosmodrome::main", maps\_modweapons::zone_weapons_init );
}
