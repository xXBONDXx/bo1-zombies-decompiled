// WONDER WEAPONS PACK - not part of the original game (mods/wonderweapons/mod.cfg).
//
// Every wonder weapon in the catalog (mods/_stack/maps/_modweapons.gsc) that is loaded becomes a zombie weapon of this
// game, in the Mystery Box unless wonder_box is 0. The mod.cfg loads each group's home map zone (bo1_mod_zones); a map
// that is not installed (a DLC pack) is left out by the engine, and so are its weapons (modweaponloaded):
//   Kino der Toten (zombie_theater)   Thundergun                       base game
//   Five (zombie_pentagon)            Winter's Howl                    base game
//   Moon (zombie_moon)                Wave Gun, QED, Gersch Device     Rezurrection
//   Call of the Dead (zombie_coast)   Scavenger, V-R11                 Escalation
//   Shangri-La (zombie_temple)        31-79 JGb215                     Annihilation
//   Der Riese (zombie_cod5_factory)   Wunderwaffe DG-2                 Rezurrection
//   Ascension (zombie_cosmodrome)     Matryoshka Dolls (and Gersch)    First Strike (option off by default)
// The Ray Gun and the Monkey Bombs are in common_zombie. Thundergun, Wunderwaffe and Winter's Howl have their scripts in
// common_zombie too (maps\_zombiemode::main starts them when the weapon is included); the others' scripts are in their
// home zone and start from its hook (maps\_modweapons::zone_weapons_init).

// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::init
main_start()
{
	in_box = GetDvar( "wonder_box" ) != "0";
	names = maps\_modweapons::loaded_names( "wonder wondertac" );
	list = "";
	for ( i = 0; i < names.size; i++ )
	{
		if ( maps\_modweapons::request( names[i], in_box ) )
		{
			list = list + " " + names[i];
		}
	}
	LogPrint( "wonderweapons: in box " + in_box + ":" + list + "\n" );
}
