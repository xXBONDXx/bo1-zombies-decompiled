#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// JET GUN MOD - not part of the original game (mods/jetgun/mod.cfg).
//
// The weapons jetgun_zm and jetgun_upgraded_zm are made by the engine (src/bgame/bg_mod_weapons.cpp): copies of the
// Death Machine (minigun_zm) that fire no bullets, never run out of ammo and use the engine's own overheating (heat
// while firing, a forced cool-down at 100%, the heat bar of src/client_mp/cl_scrn_mp.cpp). This script is what the
// trigger does: while the gun fires, the zombies in a cone in front of the player are pulled towards them, and the
// ones that reach the intake are shredded (gibbed and killed, the Thundergun's points). An overheated gun does not
// fire, so it does not pull either.
//
//   jetgun_box     1: in the Mystery Box (and so in the Wonder Weapons Pack's list, and the Pack-a-Box's)
//   jetgun_start   1: every player gets one when the game starts
//   jetgun_power   pull strength in % (reach and speed)

main_start()
{
	// the catalog entry: the Wonder Weapons Pack, Mystery Box contents and the Pack-a-Box see it like any wonder weapon
	maps\_modweapons::catalog_init();
	if ( !IsDefined( level.modw_catalog["jetgun_zm"] ) )
	{
		maps\_modweapons::cat_add( "jetgun_zm", "jetgun_upgraded_zm", "Jet Gun", "wonder", 10000, "raygun" );
	}
	in_box = GetDvar( "jetgun_box" ) != "0";
	if ( !maps\_modweapons::request( "jetgun_zm", in_box ) )
	{
		log( "the engine did not make jetgun_zm (no Death Machine, minigun_zm, loaded?): no Jet Gun" );
		return;
	}
	level.jetgun_on = true;
	level.jetgun_gib_refs = [];
	level.jetgun_gib_refs[0] = "guts";
	level.jetgun_gib_refs[1] = "right_arm";
	level.jetgun_gib_refs[2] = "left_arm";
	log( "Jet Gun ready, in box " + in_box );
}


main_end()
{
	if ( !IsDefined( level.jetgun_on ) )
	{
		return;
	}
	level thread on_player_connect();
	if ( GetDvarInt( "jetgun_start" ) )
	{
		level thread give_at_start();
	}
}


on_player_connect()
{
	for ( ;; )
	{
		level waittill( "connecting", player );
		player thread watch_fire();
	}
}


give_at_start()
{
	flag_wait( "all_players_spawned" );
	wait 2;
	players = get_players();
	for ( i = 0; i < players.size; i++ )
	{
		if ( !players[i] HasWeapon( "jetgun_zm" ) && !players[i] HasWeapon( "jetgun_upgraded_zm" ) )
		{
			players[i] maps\_zombiemode_weapons::weapon_give( "jetgun_zm" );
		}
	}
}


is_jetgun( weapon )
{
	return weapon == "jetgun_zm" || weapon == "jetgun_upgraded_zm";
}


// every shot of the gun (the engine notifies weapon_fired as for any gun) keeps the pull going for 150 ms
watch_fire()
{
	self endon( "disconnect" );
	for ( ;; )
	{
		self waittill( "weapon_fired" );
		weapon = self GetCurrentWeapon();
		if ( !is_jetgun( weapon ) )
		{
			continue;
		}
		self.jetgun_until = GetTime() + 150;
		if ( !IsDefined( self.jetgun_pulling ) )
		{
			self thread pull( weapon == "jetgun_upgraded_zm" );
		}
	}
}


pull( upgraded )
{
	self endon( "disconnect" );
	self.jetgun_pulling = true;
	power = GetDvarInt( "jetgun_power" );
	if ( GetDvar( "jetgun_power" ) == "" || power <= 0 )
	{
		power = 100;
	}
	// the upgraded gun reaches further, pulls faster and has a wider mouth
	reach = 600;
	speed = 14;
	kill_dist = 72;
	cone = 0.82; // cos 35 degrees
	if ( upgraded )
	{
		reach = 900;
		speed = 22;
		kill_dist = 96;
		cone = 0.77; // cos 40 degrees
	}
	reach = reach * power / 100;
	speed = speed * power / 100;
	while ( GetTime() < self.jetgun_until && is_player_valid( self ) && is_jetgun( self GetCurrentWeapon() ) )
	{
		self pull_frame( reach, speed, kill_dist, cone, upgraded );
		wait 0.05;
	}
	self.jetgun_pulling = undefined;
}


pull_frame( reach, speed, kill_dist, cone, upgraded )
{
	eye = self GetEye();
	fwd = AnglesToForward( self GetPlayerAngles() );
	fwd = VectorNormalize( ( fwd[0], fwd[1], 0 ) );
	zombies = GetAiSpeciesArray( "axis", "all" );
	for ( i = 0; i < zombies.size; i++ )
	{
		z = zombies[i];
		if ( !IsAlive( z ) || IsDefined( z.jetgun_shredded ) || !can_pull( z ) )
		{
			continue;
		}
		to = z.origin - self.origin;
		flat = ( to[0], to[1], 0 );
		d = Length( flat );
		if ( d > reach || abs( to[2] ) > 160 )
		{
			continue;
		}
		dir = VectorNormalize( flat );
		if ( d > 32 && VectorDot( dir, fwd ) < cone )
		{
			continue;
		}
		if ( !BulletTracePassed( eye, z.origin + ( 0, 0, 48 ), false, z ) )
		{
			continue; // behind a wall
		}
		if ( d <= kill_dist )
		{
			z thread shred( self, upgraded );
			continue;
		}
		// the pull is stronger the closer the zombie is to the intake
		step = speed * ( 1.6 - d / reach );
		if ( step > d - kill_dist + 8 )
		{
			step = d - kill_dist + 8;
		}
		to_pos = z.origin - dir * step;
		// along the floor, never through a wall: a clear path at waist height, then the floor under the new spot
		if ( !BulletTracePassed( z.origin + ( 0, 0, 30 ), to_pos + ( 0, 0, 30 ), false, z ) )
		{
			continue;
		}
		trace = BulletTrace( to_pos + ( 0, 0, 40 ), to_pos - ( 0, 0, 80 ), false, z );
		if ( trace["fraction"] >= 1 )
		{
			continue; // no floor there (a ledge): leave it
		}
		z ForceTeleport( trace["position"], z.angles );
	}
}


// only zombies walking in the play area: not one climbing through a window, rising, or a boss
can_pull( z )
{
	if ( !IsDefined( z.completed_emerging_into_playable_area ) || !z.completed_emerging_into_playable_area )
	{
		return false;
	}
	if ( IsDefined( z.in_the_ground ) && z.in_the_ground )
	{
		return false;
	}
	if ( IsDefined( z.animname ) && ( z.animname == "director_zombie" || z.animname == "astro_zombie" || z.animname == "thief_zombie" ) )
	{
		return false;
	}
	return true;
}


// into the intake: gibbed, killed, flung (the Thundergun's way, maps\_zombiemode_weap_thundergun::thundergun_fling_zombie)
shred( player, upgraded )
{
	self endon( "death" );
	if ( IsDefined( self.jetgun_shredded ) )
	{
		return;
	}
	self.jetgun_shredded = true;
	if ( IsDefined( self.a ) && !( IsDefined( self.isdog ) && self.isdog ) )
	{
		self.a.gib_ref = level.jetgun_gib_refs[RandomInt( level.jetgun_gib_refs.size )];
		self thread animscripts\zombie_death::do_gib();
	}
	fling = VectorNormalize( player.origin - self.origin ) * 60 + ( 0, 0, 80 );
	self DoDamage( self.health + 666, player.origin, player );
	if ( self.health <= 0 )
	{
		if ( !( IsDefined( self.isdog ) && self.isdog ) )
		{
			player maps\_zombiemode_score::player_add_points( "thundergun_fling", maps\_zombiemode_score::get_zombie_death_player_points() );
		}
		self StartRagdoll();
		self LaunchRagdoll( fling );
	}
}


log( msg )
{
	LogPrint( "jetgun: " + msg + "\n" );
}
