#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// PACK-A-BOX MOD - not part of the original game (mods/packabox/mod.cfg).
//
// One of the map's Mystery Box locations is taken out of the box's rotation before the retail box code sees it (its
// trigger "treasure_chest_use" is renamed, so maps\_zombiemode_weapons::treasure_chest_init leaves it alone). The spot
// shows its rubble: the box is broken. A player pays packabox_repair to repair it; then each spin costs packabox_cost
// and gives an upgraded wonder weapon (the Pack-a-Punched version), never one the player already has. The box never
// moves and fire sales do not touch it.
//
// The chest pieces follow the retail chain (get_chest_pieces): trigger -> lid -> weapon origin -> box, and the rubble
// is "<script_noteworthy>_rubble" within 100 units.

price( dvar, def )
{
	if ( GetDvar( dvar ) == "" )
	{
		return def;
	}
	return GetDvarInt( dvar );
}


// _zombiemode_ffotd::main_start: before maps\_zombiemode_weapons::treasure_chest_init
main_start()
{
	chests = GetEntArray( "treasure_chest_use", "targetname" );
	if ( chests.size < 2 )
	{
		log( "this map has " + chests.size + " box location(s): no Pack-a-Box (it needs a spare one)" );
		return;
	}
	// the locations the box does not start at (retail init_starting_chest_location: "start_chest" in script_noteworthy)
	spare = [];
	for ( i = 0; i < chests.size; i++ )
	{
		if ( !IsDefined( chests[i].script_noteworthy ) || !IsSubStr( chests[i].script_noteworthy, "start_chest" ) )
		{
			spare[spare.size] = chests[i];
		}
	}
	if ( !spare.size || spare.size == chests.size )
	{
		// no start marker: any location but the first stays the box's
		spare = [];
		for ( i = 1; i < chests.size; i++ )
		{
			spare[spare.size] = chests[i];
		}
	}
	// the box must keep a location it may start at (retail init_starting_chest_location: "start_chest" in the
	// noteworthy, or start_exclude not 1)
	keep = [];
	for ( i = 0; i < spare.size; i++ )
	{
		capable = 0;
		for ( j = 0; j < chests.size; j++ )
		{
			if ( chests[j] != spare[i] && can_start( chests[j] ) )
			{
				capable++;
			}
		}
		if ( capable )
		{
			keep[keep.size] = spare[i];
		}
	}
	spare = keep;
	if ( !spare.size )
	{
		log( "every spare location is one the box needs to start at: no Pack-a-Box" );
		return;
	}
	spot = price( "packabox_spot", 0 );
	if ( spot >= 1 && spot <= spare.size )
	{
		chest = spare[spot - 1];
	}
	else
	{
		chest = spare[RandomInt( spare.size )];
	}
	chest.targetname = "packabox_use";
	level.packabox = chest;
	// the upgraded wonder weapons (mods/wonderweapons requested them and precached the upgrades)
	level.packabox_weapons = [];
	names = maps\_modweapons::loaded_names( "wonder" );
	for ( i = 0; i < names.size; i++ )
	{
		maps\_modweapons::request( names[i], false );
		up = maps\_modweapons::upgrade_of( names[i] );
		if ( IsDefined( up ) && maps\_modweapons::loaded( up ) )
		{
			level.packabox_weapons[level.packabox_weapons.size] = names[i];
		}
	}
	log( "location " + chest.script_noteworthy + " at " + chest.origin + ", " + level.packabox_weapons.size + " wonder weapons" );
}


can_start( chest )
{
	if ( IsDefined( chest.script_noteworthy ) && IsSubStr( chest.script_noteworthy, "start_chest" ) )
	{
		return true;
	}
	return !( IsDefined( chest.start_exclude ) && chest.start_exclude == 1 );
}


// _zombiemode_ffotd::main_end
main_end()
{
	if ( !IsDefined( level.packabox ) )
	{
		return;
	}
	chest = level.packabox;
	chest.chest_lid = GetEnt( chest.target, "targetname" );
	chest.chest_origin = GetEnt( chest.chest_lid.target, "targetname" );
	chest.chest_box = GetEnt( chest.chest_origin.target, "targetname" );
	chest.chest_rubble = [];
	if ( IsDefined( chest.script_noteworthy ) )
	{
		rubble = GetEntArray( chest.script_noteworthy + "_rubble", "script_noteworthy" );
		for ( i = 0; i < rubble.size; i++ )
		{
			if ( DistanceSquared( chest.origin, rubble[i].origin ) < 10000 )
			{
				chest.chest_rubble[chest.chest_rubble.size] = rubble[i];
			}
		}
	}
	chest thread think();
}


set_broken( broken )
{
	if ( broken && self.chest_rubble.size )
	{
		self.chest_lid Hide();
		self.chest_box Hide();
	}
	else
	{
		self.chest_lid Show();
		self.chest_box Show();
	}
	for ( i = 0; i < self.chest_rubble.size; i++ )
	{
		if ( broken )
		{
			self.chest_rubble[i] Show();
		}
		else
		{
			self.chest_rubble[i] Hide();
		}
	}
}


// the next valid player to press use, who pays cost; undefined never (loops until someone pays)
wait_for_buyer( cost )
{
	for ( ;; )
	{
		self waittill( "trigger", player );
		if ( !is_player_valid( player ) || player in_revive_trigger() )
		{
			continue;
		}
		if ( player.score < cost )
		{
			player play_sound_on_ent( "no_purchase" );
			continue;
		}
		if ( cost > 0 )
		{
			player maps\_zombiemode_score::minus_to_player_score( cost );
		}
		return player;
	}
}


think()
{
	self SetCursorHint( "HINT_NOICON" );
	self UseTriggerRequireLookAt();
	repair = price( "packabox_repair", 5000 );
	cost = price( "packabox_cost", 2500 );
	if ( !level.packabox_weapons.size )
	{
		self set_broken( true );
		self SetHintString( "The Pack-a-Box has no wonder weapons on this map" );
		log( "no upgraded wonder weapon is loaded" );
		return;
	}

	// broken until someone pays for the repair
	self set_broken( true );
	self SetHintString( "Hold ^3[{+activate}]^7 to repair the Pack-a-Box [Cost: " + repair + "]" );
	player = self wait_for_buyer( repair );
	self set_broken( false );
	if ( IsDefined( level._effect["poltergeist"] ) )
	{
		PlayFX( level._effect["poltergeist"], self.chest_origin.origin );
	}
	self.chest_lid PlaySound( "zmb_box_poof_land" );
	log( player.playername + " repaired it" );
	self thread glow();

	for ( ;; )
	{
		self SetHintString( "Hold ^3[{+activate}]^7 for an upgraded wonder weapon [Cost: " + cost + "]" );
		player = self wait_for_buyer( cost );
		weapon = pick( player );
		if ( !IsDefined( weapon ) )
		{
			if ( cost > 0 )
			{
				player maps\_zombiemode_score::add_to_player_score( cost );
			}
			player IPrintLnBold( "You already have every wonder weapon the Pack-a-Box has" );
			continue;
		}
		self spin( player, weapon );
	}
}


// a wonder weapon the player has neither the normal nor the upgraded version of
pick( player )
{
	choices = [];
	for ( i = 0; i < level.packabox_weapons.size; i++ )
	{
		name = level.packabox_weapons[i];
		if ( !player maps\_zombiemode_weapons::has_weapon_or_upgrade( name ) )
		{
			choices[choices.size] = name;
		}
	}
	if ( !choices.size )
	{
		return undefined;
	}
	return choices[RandomInt( choices.size )];
}


spin( player, weapon )
{
	self SetHintString( "" );
	self.chest_lid RotateRoll( 105, 0.5, 0.25 );
	play_sound_at_pos( "open_chest", self.origin );
	play_sound_at_pos( "music_chest", self.origin );

	// the weapon rises out of the box, cycling through the upgraded wonder weapons, and stops on the player's
	origin = self.chest_origin.origin;
	model = Spawn( "script_model", origin );
	model.angles = self.chest_origin.angles;
	model MoveTo( origin + ( 0, 0, 40 ), 3, 2, 0.9 );
	for ( t = 0; t < 3; t += 0.1 )
	{
		show = level.packabox_weapons[RandomInt( level.packabox_weapons.size )];
		set_model( model, maps\_modweapons::upgrade_of( show ) );
		if ( t < 2 )
		{
			wait 0.05;
		}
		else
		{
			wait 0.2;
		}
	}
	upgrade = maps\_modweapons::upgrade_of( weapon );
	set_model( model, upgrade );

	// 12 seconds for the buyer to take it
	self SetHintString( "Hold ^3[{+activate}]^7 to take the " + maps\_modweapons::weapon_title( weapon ) + " (upgraded)" );
	taken = false;
	while ( IsDefined( player ) && player UseButtonPressed() )
	{
		wait 0.05; // the use press that bought the spin
	}
	end = GetTime() + 12000;
	while ( GetTime() < end && IsDefined( player ) )
	{
		if ( is_player_valid( player ) && player UseButtonPressed() && player IsTouching( self ) && !player is_drinking() )
		{
			taken = true;
			break;
		}
		wait 0.05;
	}
	model Delete();
	if ( taken )
	{
		player give_upgraded( upgrade );
		log( player.playername + " took " + upgrade );
	}
	self.chest_lid RotateRoll( -105, 0.5, 0.25 );
	play_sound_at_pos( "close_chest", self.origin );
	wait 1;
}


set_model( model, weapon )
{
	m = GetWeaponModel( weapon );
	if ( IsDefined( m ) && m != "" )
	{
		model SetModel( m );
		model UseWeaponHideTags( weapon );
	}
}


// like the retail box's give: the gun in the player's hands makes room when the hands are full
give_upgraded( upgrade )
{
	primaries = self GetWeaponsListPrimaries();
	limit = 2;
	if ( self HasPerk( "specialty_additionalprimaryweapon" ) )
	{
		limit = 3;
	}
	if ( primaries.size >= limit )
	{
		current = self GetCurrentWeapon();
		drop = primaries[primaries.size - 1];
		for ( i = 0; i < primaries.size; i++ )
		{
			if ( primaries[i] == current )
			{
				drop = current;
			}
		}
		self TakeWeapon( drop );
	}
	self GiveWeapon( upgrade, 0, self maps\_zombiemode_weapons::get_pack_a_punch_weapon_options( upgrade ) );
	self GiveMaxAmmo( upgrade );
	self SwitchToWeapon( upgrade );
	self play_sound_on_ent( "purchase" );
}


// the Pack-a-Punch look: the box's light, pulsing
glow()
{
	if ( !IsDefined( level._effect["chest_light"] ) )
	{
		return;
	}
	for ( ;; )
	{
		PlayFX( level._effect["chest_light"], self.chest_origin.origin );
		wait 1.5;
	}
}


log( msg )
{
	LogPrint( "packabox: " + msg + "\n" );
}
