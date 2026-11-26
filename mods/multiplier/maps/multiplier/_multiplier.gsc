#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// MULTIPLIER MOD - not part of the original game (mods/multiplier/mod.cfg). Each dvar is a percentage, 100 = retail:
//   mult_prices        wall weapons and ammo (level.zombie_weapons costs), doors, debris, airlocks, the Mystery Box
//   mult_points        points per hit and kill (level.zombie_vars "zombie_score_*", maps\_zombiemode_score)
//   mult_start_points  the points everyone starts with
//   mult_zombies       zombies per round (level.zombie_total at the round start)
//   mult_health        zombie health (level.zombie_health at the round start)
//   mult_speed         zombie_move_speed_multiplier (round x this = how fast the new zombies move)
//   mult_powerups      power-up drops (zombie_powerup_drop_increment: points between drops; drops per round)
// Perk machines and Pack-a-Punch keep their price: retail keeps it in a local of the machine's think thread
// (maps\_zombiemode_perks::vending_trigger_think), out of a mod's reach.

pct( dvar )
{
	if ( GetDvar( dvar ) == "" )
	{
		return 100;
	}
	v = GetDvarInt( dvar );
	if ( v < 0 )
	{
		v = 0;
	}
	return v;
}


// a price or a number of points, scaled and rounded to 10 (the game's prices all are), at least 10 when it was not 0
scale_price( value, p )
{
	if ( !IsDefined( value ) )
	{
		return value;
	}
	value = int( value );
	if ( value <= 0 || p == 100 )
	{
		return value;
	}
	v = int( value * p / 1000.0 + 0.5 ) * 10;
	if ( v < 10 )
	{
		v = 10;
	}
	return v;
}


scale_int( value, p )
{
	return int( value * p / 100.0 + 0.5 );
}


// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::init and maps\_zombiemode_blockers::init read the prices
main_start()
{
	p = pct( "mult_prices" );
	log( "prices " + p + " points " + pct( "mult_points" ) + " start points " + pct( "mult_start_points" ) + " zombies " + pct( "mult_zombies" )
		+ " health " + pct( "mult_health" ) + " speed " + pct( "mult_speed" ) + " powerups " + pct( "mult_powerups" ) );
	if ( p == 100 )
	{
		return;
	}
	// wall weapons and ammo: once every weapon has its price (end of init_weapons, maps\_modweapons)
	maps\_modweapons::add_price_func( ::scale_weapon_prices );
	// doors, debris, airlocks: the triggers' zombie_cost (retail default 1000). The hint is looked up by price
	// ("default_buy_door_<cost>", maps\_zombiemode_utility::set_hint_string): a price the game has no text for gets one.
	scale_triggers( "zombie_door", "default_buy_door_", "open the door", p );
	scale_triggers( "zombie_airlock_buy", "default_buy_door_", "open the door", p );
	scale_triggers( "zombie_debris", "default_buy_debris_", "clear the debris", p );
	// the Mystery Box: each location's trigger (retail default 950), and the map's own price if it sets one
	chests = GetEntArray( "treasure_chest_use", "targetname" );
	for ( i = 0; i < chests.size; i++ )
	{
		cost = 950;
		if ( IsDefined( chests[i].zombie_cost ) )
		{
			cost = int( chests[i].zombie_cost );
		}
		chests[i].zombie_cost = scale_price( cost, p );
		add_hint( "default_treasure_chest_", chests[i].zombie_cost, "for a random weapon" );
	}
	if ( IsDefined( level.zombie_treasure_chest_cost ) )
	{
		level.zombie_treasure_chest_cost = scale_price( level.zombie_treasure_chest_cost, p );
		add_hint( "default_treasure_chest_", level.zombie_treasure_chest_cost, "for a random weapon" );
	}
}


scale_triggers( targetname, hint_prefix, what, p )
{
	trigs = GetEntArray( targetname, "targetname" );
	for ( i = 0; i < trigs.size; i++ )
	{
		cost = 1000;
		if ( IsDefined( trigs[i].zombie_cost ) )
		{
			cost = int( trigs[i].zombie_cost );
		}
		if ( cost <= 0 )
		{
			continue; // free (an electric door)
		}
		trigs[i].zombie_cost = scale_price( cost, p );
		add_hint( hint_prefix, trigs[i].zombie_cost, what );
	}
}


// a plain hint for a price the game has no text for (retail adds its own in init_strings, after this; a price it has
// keeps the retail text)
add_hint( prefix, cost, what )
{
	if ( !IsDefined( level.zombie_hints ) )
	{
		level.zombie_hints = [];
	}
	if ( !IsDefined( level.zombie_hints[prefix + cost] ) )
	{
		level.zombie_hints[prefix + cost] = "Hold ^3[{+activate}]^7 to " + what + " [Cost: " + cost + "]";
	}
}


// maps\_modweapons::custom_add_weapons, at the end of init_weapons: before init_weapon_upgrade reads the prices
scale_weapon_prices()
{
	p = pct( "mult_prices" );
	keys = GetArrayKeys( level.zombie_weapons );
	for ( i = 0; i < keys.size; i++ )
	{
		w = level.zombie_weapons[keys[i]];
		w.cost = scale_price( w.cost, p );
		w.ammo_cost = scale_price( w.ammo_cost, p );
	}
	log( "weapon prices x" + p + "%, " + keys.size + " weapons" );
}


// _zombiemode_ffotd::main_end: init_levelvars and the powerups' init have set their zombie_vars
main_end()
{
	points = pct( "mult_points" );
	if ( points != 100 )
	{
		keys = GetArrayKeys( level.zombie_vars );
		for ( i = 0; i < keys.size; i++ )
		{
			k = keys[i];
			// kills, hits, bonuses; not the starting points (set again when the players are in) or the penalties
			if ( IsSubStr( k, "zombie_score_" ) && !IsSubStr( k, "zombie_score_start" ) )
			{
				level.zombie_vars[k] = scale_int( level.zombie_vars[k], points );
			}
		}
	}
	speed = pct( "mult_speed" );
	if ( speed != 100 && IsDefined( level.zombie_vars["zombie_move_speed_multiplier"] ) )
	{
		level.zombie_vars["zombie_move_speed_multiplier"] = scale_int( level.zombie_vars["zombie_move_speed_multiplier"], speed );
	}
	drops = pct( "mult_powerups" );
	if ( drops != 100 && IsDefined( level.zombie_vars["zombie_powerup_drop_increment"] ) )
	{
		if ( drops == 0 )
		{
			level.zombie_vars["zombie_powerup_drop_max_per_round"] = 0;
			level.zombie_vars["zombie_powerup_drop_increment"] = 1000000000;
		}
		else
		{
			level.zombie_vars["zombie_powerup_drop_increment"] = int( level.zombie_vars["zombie_powerup_drop_increment"] * 100.0 / drops + 0.5 );
			level.zombie_vars["zombie_powerup_drop_max_per_round"] = int( level.zombie_vars["zombie_powerup_drop_max_per_round"] * drops / 100.0 + 0.99 );
		}
	}
	if ( pct( "mult_start_points" ) != 100 )
	{
		level thread start_points();
	}
	if ( pct( "mult_zombies" ) != 100 || pct( "mult_health" ) != 100 )
	{
		level thread round_watch();
	}
}


// the starting points are given when everyone is in (_zombiemode.gsc post_all_players_connected): scale them then,
// once per player
start_points()
{
	flag_wait( "all_players_spawned" );
	wait 1;
	p = pct( "mult_start_points" );
	players = get_players();
	for ( i = 0; i < players.size; i++ )
	{
		delta = scale_int( players[i].score, p ) - players[i].score;
		if ( delta > 0 )
		{
			players[i] maps\_zombiemode_score::add_to_player_score( delta );
		}
		else if ( delta < 0 )
		{
			players[i] maps\_zombiemode_score::minus_to_player_score( 0 - delta );
		}
		log( "start points " + players[i].score );
	}
}


// Every round start sets level.zombie_health (ai_calculate_health) and level.zombie_total (round_spawning), in the same
// frame, before its first zombie spawns: scale both when they change. Checked every server frame.
round_watch()
{
	level endon( "end_game" );
	zombies = pct( "mult_zombies" );
	health = pct( "mult_health" );
	last_health = -1;
	last_round = -1;
	for ( ;; )
	{
		if ( health != 100 && IsDefined( level.zombie_health ) && level.zombie_health != last_health )
		{
			level.zombie_health = scale_int( level.zombie_health, health );
			if ( level.zombie_health < 1 )
			{
				level.zombie_health = 1;
			}
			last_health = level.zombie_health;
		}
		if ( zombies != 100 && IsDefined( level.round_number ) && level.round_number != last_round && IsDefined( level.zombie_total ) && level.zombie_total > 0 )
		{
			last_round = level.round_number;
			n = scale_int( level.zombie_total, zombies );
			if ( n < 1 )
			{
				n = 1;
			}
			log( "round " + level.round_number + " zombies " + level.zombie_total + " -> " + n + ", health " + level.zombie_health );
			level.zombie_total = n;
		}
		wait 0.05;
	}
}


log( msg )
{
	LogPrint( "multiplier: " + msg + "\n" );
}
