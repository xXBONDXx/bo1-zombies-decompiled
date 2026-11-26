#include maps\_utility;
#include common_scripts\utility;

// FREE GUN PACK - not part of the original game (mods/freeguns/mod.cfg).
//
// The guns are made by the engine from mods/freeguns/weaponclones.txt (src/bgame/bg_mod_weapons.cpp): copies of Black
// Ops guns with a free model from this mod's mod.ff. tools/weaponkit makes the models, that list and _list.gsc from
// tools/weaponkit/pack.json; "Build free guns.bat" compiles mod.ff with the Black Ops Mod Tools. Without mod.ff (not
// built yet) the engine makes none of them and nothing is added (modweaponloaded).
//
//   freeguns_box         1: in the Mystery Box (else for Wall weapons only)
//   freeguns_kenney      0: leave out Kenney's blasters
//   freeguns_quaternius  0: leave out Quaternius' guns

kenney()
{
	return " fg_zap_pistol fg_pulse_smg fg_ion_rifle fg_plasma_lmg fg_rail_sniper fg_nova_cannon ";
}


// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::init
main_start()
{
	maps\_modweapons::catalog_init();
	maps\freeguns\_list::add_all();
	in_box = GetDvar( "freeguns_box" ) != "0";
	use_kenney = GetDvar( "freeguns_kenney" ) != "0";
	use_quaternius = GetDvar( "freeguns_quaternius" ) != "0";
	added = "";
	missing = 0;
	names = level.modw_names;
	for ( i = 0; i < names.size; i++ )
	{
		name = names[i];
		if ( GetSubStr( name, 0, 3 ) != "fg_" )
		{
			continue;
		}
		from_kenney = IsSubStr( kenney(), " " + name + " " );
		if ( ( from_kenney && !use_kenney ) || ( !from_kenney && !use_quaternius ) )
		{
			continue;
		}
		if ( maps\_modweapons::request( name, in_box ) )
		{
			added = added + " " + name;
		}
		else
		{
			missing++;
		}
	}
	if ( missing && added == "" )
	{
		LogPrint( "freeguns: no gun was made: mods/freeguns/mod.ff is not built yet (run 'Build free guns' in the game folder)\n" );
		level thread tell_not_built();
	}
	LogPrint( "freeguns: in box " + in_box + ":" + added + "\n" );
}


tell_not_built()
{
	flag_wait( "all_players_spawned" );
	wait 3;
	IPrintLnBold( "Free gun pack: not built yet. Run 'Build free guns' in the game folder (it needs the Black Ops Mod Tools)." );
}
