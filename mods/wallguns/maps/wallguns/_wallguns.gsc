#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// WALL WEAPONS MOD - not part of the original game (mods/wallguns/mod.cfg).
//
// A wall buy is a trigger "weapon_upgrade" whose zombie_weapon_upgrade names the weapon, targeting the chalk model
// (maps\_zombiemode_weapons::init_weapon_upgrade). Before that init runs (_zombiemode_ffotd::main_start) the mod points
// the trigger at another weapon and gives the model that weapon's model; retail then sells it like any wall weapon.
//
//   wallguns_mode    saved: the player's layout for this map; random: a random weapon on every wall; original: none
//   wallguns_edit    1: melee at a wall buy picks the next weapon (aim + melee: the previous, crouch + melee: the
//                    original) and saves the layout; it applies from the next game (retail's wall thread has read the
//                    price already)
//   wallguns_wonder  1: wonder weapons may go on walls
// The layout of a map is the dvar wallguns_<mapname>: "<slot>=<weapon> ...", slot = the weapon the map put there and
// the spot (maps\_modweapons::wall_slots). It is saved in the player config by modsetsaveddvar.

layout_dvar()
{
	return "wallguns_" + ToLower( GetDvar( "mapname" ) );
}


// the weapons a wall may sell: loaded guns and lethal grenades (no tactical grenades or equipment: retail wall buys
// cannot give those)
pool()
{
	classes = "pistol smg shotgun rifle sniper mg launcher special grenade";
	if ( GetDvarInt( "wallguns_wonder" ) )
	{
		classes = classes + " wonder";
	}
	return maps\_modweapons::loaded_names( classes );
}


read_layout()
{
	layout = [];
	pairs = StrTok( GetDvar( layout_dvar() ), " " );
	for ( i = 0; i < pairs.size; i++ )
	{
		kv = StrTok( pairs[i], "=" );
		if ( kv.size == 2 )
		{
			layout[kv[0]] = kv[1];
		}
	}
	return layout;
}


save_layout()
{
	s = "";
	slots = maps\_modweapons::wall_slots();
	for ( i = 0; i < slots.size; i++ )
	{
		t = slots[i];
		if ( IsDefined( t.wallguns_next ) && t.wallguns_next != t.modw_original )
		{
			if ( s != "" )
			{
				s = s + " ";
			}
			s = s + t.modw_key + "=" + t.wallguns_next;
		}
	}
	ModSetSavedDvar( layout_dvar(), s );
	log( "saved " + layout_dvar() + " \"" + s + "\"" );
}


// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::init_weapon_upgrade
main_start()
{
	mode = GetDvar( "wallguns_mode" );
	if ( mode == "" )
	{
		mode = "saved";
	}
	edit = GetDvarInt( "wallguns_edit" ) != 0;
	weapons = pool();
	slots = maps\_modweapons::wall_slots();
	layout = read_layout();
	is_pool = [];
	for ( i = 0; i < weapons.size; i++ )
	{
		is_pool[weapons[i]] = true;
	}
	// in edit mode every pool weapon is registered, so the chalk can show any of them now (GetWeaponModel needs a
	// registered weapon once the level runs)
	if ( edit )
	{
		for ( i = 0; i < weapons.size; i++ )
		{
			maps\_modweapons::request( weapons[i], false );
		}
	}
	for ( i = 0; i < slots.size; i++ )
	{
		t = slots[i];
		t.wallguns_next = t.modw_original;
		want = undefined;
		if ( mode == "saved" && IsDefined( layout[t.modw_key] ) )
		{
			want = layout[t.modw_key];
			t.wallguns_next = want;
		}
		else if ( mode == "random" && weapons.size )
		{
			want = random_for( t.modw_original, weapons );
		}
		if ( !IsDefined( want ) || want == t.modw_original )
		{
			continue;
		}
		if ( !IsDefined( is_pool[want] ) || !maps\_modweapons::request( want, false ) )
		{
			log( "wall " + t.modw_key + ": " + want + " is not available on this map, kept " + t.modw_original );
			continue;
		}
		maps\_modweapons::set_wall_weapon( t, want );
	}
	log( "mode " + mode + ", edit " + edit + ", " + slots.size + " wall buys, " + weapons.size + " weapons to choose from" );
}


// a random weapon of the same kind: a grenade wall stays a grenade wall
random_for( original, weapons )
{
	grenade = maps\_modweapons::weapon_class( original ) == "grenade";
	choices = [];
	for ( i = 0; i < weapons.size; i++ )
	{
		if ( ( maps\_modweapons::weapon_class( weapons[i] ) == "grenade" ) == grenade )
		{
			choices[choices.size] = weapons[i];
		}
	}
	if ( !choices.size )
	{
		return original;
	}
	return choices[RandomInt( choices.size )];
}


// _zombiemode_ffotd::main_end
main_end()
{
	maps\_modweapons::fix_wall_hints();
	if ( GetDvarInt( "wallguns_edit" ) )
	{
		level thread edit_mode();
	}
}


edit_mode()
{
	flag_wait( "all_players_spawned" );
	weapons = pool();
	usable = [];
	for ( i = 0; i < weapons.size; i++ )
	{
		if ( IsDefined( level.zombie_weapons[weapons[i]] ) )
		{
			usable[usable.size] = weapons[i];
		}
	}
	level.wallguns_pool = usable;
	players = get_players();
	for ( i = 0; i < players.size; i++ )
	{
		players[i] IPrintLnBold( "Wall weapons edit mode: melee at a wall buy to change it" );
		players[i] thread edit_watch();
	}
}


edit_watch()
{
	self endon( "disconnect" );
	level endon( "end_game" );
	was_down = false;
	for ( ;; )
	{
		wait 0.05;
		down = self MeleeButtonPressed();
		pressed = down && !was_down;
		was_down = down;
		if ( !pressed || !level.wallguns_pool.size )
		{
			continue;
		}
		slots = maps\_modweapons::wall_slots();
		for ( i = 0; i < slots.size; i++ )
		{
			t = slots[i];
			if ( !self IsTouching( t ) )
			{
				continue;
			}
			if ( self GetStance() == "crouch" )
			{
				t.wallguns_next = t.modw_original;
			}
			else
			{
				step = 1;
				if ( self AdsButtonPressed() )
				{
					step = level.wallguns_pool.size - 1;
				}
				t.wallguns_next = level.wallguns_pool[( pool_index( t.wallguns_next ) + step ) % level.wallguns_pool.size];
			}
			show_choice( t );
			save_layout();
			self IPrintLnBold( "Next game this wall sells: " + maps\_modweapons::weapon_title( t.wallguns_next ) );
			break;
		}
	}
}


pool_index( name )
{
	for ( i = 0; i < level.wallguns_pool.size; i++ )
	{
		if ( level.wallguns_pool[i] == name )
		{
			return i;
		}
	}
	return level.wallguns_pool.size - 1; // not in the list (the map's own weapon): the next one is the first
}


// the chalk shows the chosen weapon while editing
show_choice( t )
{
	model = GetEnt( t.target, "targetname" );
	if ( !IsDefined( model ) )
	{
		return;
	}
	m = GetWeaponModel( t.wallguns_next );
	if ( IsDefined( m ) && m != "" )
	{
		model SetModel( m );
		model UseWeaponHideTags( t.wallguns_next );
		model Show();
	}
}


log( msg )
{
	LogPrint( "wallguns: " + msg + "\n" );
}
