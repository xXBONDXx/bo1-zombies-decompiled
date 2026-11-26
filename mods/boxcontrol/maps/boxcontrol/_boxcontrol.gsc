#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// MYSTERY BOX CONTENTS MOD - not part of the original game (mods/boxcontrol/mod.cfg). The retail box offers the zombie
// weapons whose is_in_box is true (maps\_zombiemode_weapons::treasure_chest_ChooseWeightedRandomWeapon); this mod sets
// that flag for every weapon once the level is set up:
//   boxcontrol_source   map: start from the map's own box list; all: every registered weapon
//   boxcontrol_<kind>   0 takes that kind out (wonder pistol smg shotgun rifle sniper mg launcher special)
//   boxcontrol_only     weapon names (console): exactly those, when loaded
//   boxcontrol_stay     1: the box never moves (magic_chest_movable 0)

main_end()
{
	level thread apply();
}


on( dvar )
{
	return GetDvar( dvar ) != "0";
}


kind( name )
{
	c = maps\_modweapons::weapon_class( name );
	if ( c == "wonder" || c == "wondertac" )
	{
		return "wonder";
	}
	if ( c == "grenade" || c == "other" )
	{
		return "special";
	}
	return c;
}


apply()
{
	// after the first frame: the weapons from other maps' zones are set up after the level's main (their zone hooks)
	wait 0.05;
	if ( GetDvarInt( "boxcontrol_stay" ) )
	{
		SetDvar( "magic_chest_movable", "0" );
		level.chest_min_move_usage = 1000000;
	}
	all = GetDvar( "boxcontrol_source" ) == "all";
	only = [];
	names = StrTok( GetDvar( "boxcontrol_only" ), " " );
	for ( i = 0; i < names.size; i++ )
	{
		only[names[i]] = true;
	}
	keys = GetArrayKeys( level.zombie_weapons );
	count = 0;
	list = "";
	for ( i = 0; i < keys.size; i++ )
	{
		name = keys[i];
		w = level.zombie_weapons[name];
		if ( !IsDefined( w.boxcontrol_original ) )
		{
			w.boxcontrol_original = is_true( w.is_in_box );
		}
		// the retail chooser calls the weapon's weighting function: only a weapon included the retail way has one
		can = IsDefined( level.weapon_weighting_funcs ) && IsDefined( level.weapon_weighting_funcs[name] );
		if ( maps\_modweapons::weapon_class( name ) == "equipment" )
		{
			can = false;
		}
		if ( names.size )
		{
			want = IsDefined( only[name] );
		}
		else
		{
			want = w.boxcontrol_original || all;
			want = want && on( "boxcontrol_" + kind( name ) );
		}
		w.is_in_box = can && want;
		if ( w.is_in_box )
		{
			count++;
			list = list + " " + name;
		}
	}
	if ( !count )
	{
		// an empty box would break the retail chooser: keep the map's own list
		for ( i = 0; i < keys.size; i++ )
		{
			level.zombie_weapons[keys[i]].is_in_box = level.zombie_weapons[keys[i]].boxcontrol_original;
		}
		LogPrint( "boxcontrol: nothing left with these settings, the map's own box list is kept\n" );
		return;
	}
	LogPrint( "boxcontrol: " + count + " weapons in the box:" + list + "\n" );
}
