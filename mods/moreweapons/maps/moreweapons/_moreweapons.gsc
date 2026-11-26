// MORE WEAPONS MOD - not part of the original game (mods/moreweapons/mod.cfg). Every catalog gun that is loaded
// (mods/_stack/maps/_modweapons.gsc: this map's, common_zombie's, and the zones the mod.cfg asks for: Der Riese, Shi No
// Numa, Verruckt) becomes a zombie weapon of this game, in the Mystery Box unless moreweapons_box is 0. Wonder weapons
// are mods/wonderweapons'; grenades, claymores and the like are not box weapons and are left out.

// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::init
main_start()
{
	in_box = GetDvar( "moreweapons_box" ) != "0";
	// guns only: grenades come from wall buys (mods/wallguns can put any lethal grenade on a grenade wall)
	names = maps\_modweapons::loaded_names( "pistol smg shotgun rifle sniper mg launcher special" );
	count = 0;
	for ( i = 0; i < names.size; i++ )
	{
		if ( maps\_modweapons::request( names[i], in_box ) )
		{
			count++;
		}
	}
	LogPrint( "moreweapons: " + count + " weapons, in box " + in_box + "\n" );
}
