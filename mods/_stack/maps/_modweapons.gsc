#include maps\_utility;
#include common_scripts\utility;
#include maps\_zombiemode_utility;

// FS_MODS BASE - not part of the original game. The weapon catalog and helpers the weapon mods share: mods/moreweapons,
// mods/wallguns, mods/boxcontrol, mods/wonderweapons, mods/packabox, and the prices of mods/multiplier.
//
// Every weapon Black Ops zombies ships, on any of its maps, with its upgraded name, a display name, a class (for the
// box filter) and a price (for a wall). A weapon is only usable when its asset is loaded: the level's own zone,
// common_zombie, or another map's zone the mods asked for with bo1_mod_zones (their mod.cfg "zones" lines). loaded()
// asks the engine (modweaponloaded, src/game_mp/g_scr_main_mp.cpp), so a catalog entry the current map cannot provide
// is simply skipped: PrecacheItem of a weapon that is not loaded is a script error.
//
// Timeline (all from the mods' hooks, mods/_stack/maps/_modstack.gsc):
//   _zombiemode_ffotd::main_start   request() - before maps\_zombiemode_weapons::init: include_zombie_weapon (precache)
//   _zombiemode_weapons::init       custom_add_weapons() - chained into level._zombie_custom_add_weapons (the retail
//                                   hook the DLC maps use): registers the requested weapons the map does not know
//   mod_zones/<zone>::main          zone_weapons_init() - the weapon scripts that live in another map's zone
//   _zombiemode_ffotd::main_end     fix_wall_hints() - wall buys selling a weapon the map has no hint text for


// ---------------------------------------------------------------------------------------------------------------
// the catalog
// ---------------------------------------------------------------------------------------------------------------

catalog_init()
{
	if ( IsDefined( level.modw_catalog ) )
	{
		return;
	}
	level.modw_catalog = [];
	level.modw_names = [];
	level.modw_added = [];
	level.modw_plain_hint = [];

	// name, upgraded name, title, class, wall price, vox (the retail weapon_vo category)
	// pistols
	cat_add( "m1911_zm",					"m1911_upgraded_zm",				"M1911",				"pistol",	50,		"pistol" );
	cat_add( "python_zm",					"python_upgraded_zm",				"Python",				"pistol",	2200,	"pistol" );
	cat_add( "cz75_zm",						"cz75_upgraded_zm",					"CZ75",					"pistol",	1000,	"pistol" );
	cat_add( "cz75dw_zm",					"cz75dw_upgraded_zm",				"CZ75 Dual Wield",		"pistol",	1500,	"dualwield" );
	// SMGs
	cat_add( "ak74u_zm",					"ak74u_upgraded_zm",				"AK-74u",				"smg",		1200,	"smg" );
	cat_add( "mp5k_zm",						"mp5k_upgraded_zm",					"MP5K",					"smg",		1000,	"smg" );
	cat_add( "mp40_zm",						"mp40_upgraded_zm",					"MP40",					"smg",		1000,	"smg" );
	cat_add( "mpl_zm",						"mpl_upgraded_zm",					"MPL",					"smg",		1000,	"smg" );
	cat_add( "pm63_zm",						"pm63_upgraded_zm",					"PM63",					"smg",		1000,	"smg" );
	cat_add( "spectre_zm",					"spectre_upgraded_zm",				"Spectre",				"smg",		1500,	"smg" );
	cat_add( "zombie_thompson",				"zombie_thompson_upgraded",			"Thompson",				"smg",		1200,	"mg" );
	cat_add( "zombie_type100_smg",			"zombie_type100_smg_upgraded",		"Type 100",				"smg",		1000,	"mg" );
	// shotguns
	cat_add( "ithaca_zm",					"ithaca_upgraded_zm",				"Stakeout",				"shotgun",	1500,	"shotgun" );
	cat_add( "rottweil72_zm",				"rottweil72_upgraded_zm",			"Olympia",				"shotgun",	500,	"shotgun" );
	cat_add( "spas_zm",						"spas_upgraded_zm",					"SPAS-12",				"shotgun",	2000,	"shotgun" );
	cat_add( "hs10_zm",						"hs10_upgraded_zm",					"HS10",					"shotgun",	2000,	"shotgun" );
	cat_add( "zombie_shotgun",				"zombie_shotgun_upgraded",			"Trench Gun",			"shotgun",	1500,	"shotgun" );
	cat_add( "zombie_doublebarrel",			"zombie_doublebarrel_upgraded",		"Double-Barreled Shotgun",	"shotgun",	1200,	"shotgun" );
	cat_add( "zombie_doublebarrel_sawed",	undefined,							"Sawed-Off Shotgun",	"shotgun",	1200,	"shotgun" );
	// rifles
	cat_add( "m14_zm",						"m14_upgraded_zm",					"M14",					"rifle",	500,	"rifle" );
	cat_add( "m16_zm",						"m16_gl_upgraded_zm",				"M16",					"rifle",	1200,	"burstrifle" );
	cat_add( "g11_lps_zm",					"g11_lps_upgraded_zm",				"G11",					"rifle",	1800,	"burstrifle" );
	cat_add( "famas_zm",					"famas_upgraded_zm",				"FAMAS",				"rifle",	1800,	"burstrifle" );
	cat_add( "aug_acog_zm",					"aug_acog_mk_upgraded_zm",			"AUG",					"rifle",	1800,	"assault" );
	cat_add( "galil_zm",					"galil_upgraded_zm",				"Galil",				"rifle",	1800,	"assault" );
	cat_add( "commando_zm",					"commando_upgraded_zm",				"Commando",				"rifle",	1800,	"assault" );
	cat_add( "fnfal_zm",					"fnfal_upgraded_zm",				"FN FAL",				"rifle",	1800,	"burstrifle" );
	cat_add( "zombie_stg44",				"zombie_stg44_upgraded",			"STG-44",				"rifle",	1200,	"mg" );
	cat_add( "zombie_m1carbine",			"zombie_m1carbine_upgraded",		"M1 Carbine",			"rifle",	600,	"rifle" );
	cat_add( "zombie_m1garand",				"zombie_m1garand_upgraded",			"M1 Garand",			"rifle",	600,	"rifle" );
	cat_add( "zombie_gewehr43",				"zombie_gewehr43_upgraded",			"Gewehr 43",			"rifle",	600,	"rifle" );
	cat_add( "zombie_kar98k",				"zombie_kar98k_upgraded",			"Kar98k",				"rifle",	200,	"rifle" );
	cat_add( "zombie_springfield",			undefined,							"Springfield",			"rifle",	200,	"rifle" );
	cat_add( "zombie_type99_rifle",			undefined,							"Arisaka",				"rifle",	200,	"rifle" );
	// snipers
	cat_add( "dragunov_zm",					"dragunov_upgraded_zm",				"Dragunov",				"sniper",	2500,	"sniper" );
	cat_add( "l96a1_zm",					"l96a1_upgraded_zm",				"L96A1",				"sniper",	2500,	"sniper" );
	cat_add( "kar98k_scoped_zombie",		undefined,							"Scoped Kar98k",		"sniper",	1500,	"sniper" );
	// machine guns
	cat_add( "rpk_zm",						"rpk_upgraded_zm",					"RPK",					"mg",		2500,	"mg" );
	cat_add( "hk21_zm",						"hk21_upgraded_zm",					"HK21",					"mg",		2500,	"mg" );
	cat_add( "zombie_bar",					"zombie_bar_upgraded",				"BAR",					"mg",		1800,	"mg" );
	cat_add( "zombie_fg42",					"zombie_fg42_upgraded",				"FG42",					"mg",		1500,	"mg" );
	// launchers
	cat_add( "m72_law_zm",					"m72_law_upgraded_zm",				"M72 LAW",				"launcher",	2000,	"launcher" );
	cat_add( "china_lake_zm",				"china_lake_upgraded_zm",			"China Lake",			"launcher",	2000,	"launcher" );
	// special
	cat_add( "crossbow_explosive_zm",		"crossbow_explosive_upgraded_zm",	"Crossbow",				"special",	2000,	"crossbow" );
	cat_add( "knife_ballistic_zm",			"knife_ballistic_upgraded_zm",		"Ballistic Knife",		"special",	1000,	"bowie" );
	// lethal grenades (wall buys sell these through weapon_upgrade triggers too)
	cat_add( "frag_grenade_zm",				undefined,							"Frag Grenades",		"grenade",	250,	"grenade" );
	cat_add( "sticky_grenade_zm",			undefined,							"Semtex",				"grenade",	250,	"grenade" );
	cat_add( "stielhandgranate",			undefined,							"Stielhandgranate",		"grenade",	250,	"grenade" );
	// wonder weapons (guns)
	cat_add( "ray_gun_zm",					"ray_gun_upgraded_zm",				"Ray Gun",				"wonder",	10000,	"raygun" );
	cat_add( "thundergun_zm",				"thundergun_upgraded_zm",			"Thundergun",			"wonder",	10000,	"thunder" );
	cat_add( "tesla_gun_zm",				"tesla_gun_upgraded_zm",			"Wunderwaffe DG-2",		"wonder",	10000,	"tesla" );
	cat_add( "freezegun_zm",				"freezegun_upgraded_zm",			"Winter's Howl",		"wonder",	10000,	"freezegun" );
	cat_add( "sniper_explosive_zm",			"sniper_explosive_upgraded_zm",		"Scavenger",			"wonder",	10000,	"ubersniper" );
	cat_add( "humangun_zm",					"humangun_upgraded_zm",				"V-R11",				"wonder",	10000,	"human" );
	cat_add( "shrink_ray_zm",				"shrink_ray_upgraded_zm",			"31-79 JGb215",			"wonder",	10000,	"shrink" );
	cat_add( "microwavegundw_zm",			"microwavegundw_upgraded_zm",		"Wave Gun",				"wonder",	10000,	"microwave" );
	// wonder weapons (tactical grenades: each map gives them with its own function, see zone_weapon_give)
	cat_add( "zombie_cymbal_monkey",		undefined,							"Monkey Bombs",			"wondertac",	2000,	"monkey" );
	cat_add( "zombie_black_hole_bomb",		undefined,							"Gersch Device",		"wondertac",	2000,	"gersh" );
	cat_add( "zombie_nesting_dolls",		undefined,							"Matryoshka Dolls",		"wondertac",	2000,	"dolls" );
	cat_add( "zombie_quantum_bomb",			undefined,							"QED",					"wondertac",	2000,	"quantum" );
	// equipment: placed with their own purchase triggers, not sold by wall buys or the box here
	cat_add( "claymore_zm",					undefined,							"Claymores",			"equipment",	1000,	"grenade" );
	cat_add( "spikemore_zm",				undefined,							"Spikemores",			"equipment",	1000,	"spikemore" );
	cat_add( "mine_bouncing_betty",			undefined,							"Bouncing Betties",		"equipment",	1000,	"grenade" );
}


cat_add( name, upgrade, title, kind, cost, vox )
{
	s = SpawnStruct();
	s.name = name;
	s.upgrade = upgrade;
	s.title = title;
	s.kind = kind;
	s.cost = cost;
	s.vox = vox;
	level.modw_catalog[name] = s;
	level.modw_names[level.modw_names.size] = name;
}


// ---------------------------------------------------------------------------------------------------------------
// lookups
// ---------------------------------------------------------------------------------------------------------------

loaded( name )
{
	if ( !IsDefined( name ) || name == "" )
	{
		return false;
	}
	return ModWeaponLoaded( name ) != 0;
}


weapon_info( name )
{
	catalog_init();
	return level.modw_catalog[name];
}


weapon_title( name )
{
	s = weapon_info( name );
	if ( IsDefined( s ) )
	{
		return s.title;
	}
	return name;
}


// pistol smg shotgun rifle sniper mg launcher special grenade wonder wondertac equipment; "other" for a weapon not in
// the catalog (a map's own weapon)
weapon_class( name )
{
	s = weapon_info( name );
	if ( IsDefined( s ) )
	{
		return s.kind;
	}
	return "other";
}


is_wonder( name )
{
	c = weapon_class( name );
	return c == "wonder" || c == "wondertac";
}


upgrade_of( name )
{
	s = weapon_info( name );
	if ( IsDefined( s ) && IsDefined( s.upgrade ) )
	{
		return s.upgrade;
	}
	if ( IsDefined( level.zombie_weapons ) && IsDefined( level.zombie_weapons[name] ) )
	{
		return level.zombie_weapons[name].upgrade_name;
	}
	return undefined;
}


// the catalog weapons that are loaded, optionally of some classes ("smg rifle" ...; undefined = every class)
loaded_names( classes )
{
	catalog_init();
	out = [];
	for ( i = 0; i < level.modw_names.size; i++ )
	{
		name = level.modw_names[i];
		if ( IsDefined( classes ) && !IsSubStr( " " + classes + " ", " " + weapon_class( name ) + " " ) )
		{
			continue;
		}
		if ( loaded( name ) )
		{
			out[out.size] = name;
		}
	}
	return out;
}


is_included( name )
{
	return IsDefined( level.zombie_include_weapons ) && IsDefined( level.zombie_include_weapons[name] );
}


// ---------------------------------------------------------------------------------------------------------------
// requesting weapons (main_start: before maps\_zombiemode_weapons::init)
// ---------------------------------------------------------------------------------------------------------------

// Makes a catalog weapon part of this game: included (precached) and, through custom_add_weapons, registered as a
// zombie weapon (wall buys and the box use level.zombie_weapons). in_box: offered by the Mystery Box. A weapon the
// map includes itself keeps the map's choice. Returns false when the weapon is not loaded.
request( name, in_box )
{
	catalog_init();
	install();
	if ( !loaded( name ) )
	{
		return false;
	}
	if ( !is_included( name ) )
	{
		maps\_zombiemode_weapons::include_zombie_weapon( name, in_box );
		level.modw_added[name] = true;
		log( "include " + name + " in box " + in_box );
	}
	// a grenade the map does not have is registered the way its home map does: the retail give code then treats it
	// as an offhand (is_offhand_weapon) and does not take the gun in the player's hands
	kind = weapon_class( name );
	if ( kind == "wondertac" )
	{
		register_tactical_grenade_for_level( name );
	}
	else if ( kind == "grenade" )
	{
		register_lethal_grenade_for_level( name );
	}
	else if ( in_box && IsDefined( level.modw_added[name] ) )
	{
		level.zombie_include_weapons[name] = true;
	}
	up = upgrade_of( name );
	if ( IsDefined( up ) && loaded( up ) && !is_included( up ) )
	{
		PrecacheItem( up ); // Pack-a-Punch and the Pack-a-Box give it
	}
	return true;
}


install()
{
	catalog_init(); // custom_add_weapons reads level.modw_added (mods/multiplier may install without requesting anything)
	if ( IsDefined( level.modw_installed ) )
	{
		return;
	}
	level.modw_installed = true;
	level.modw_prev_custom_add = level._zombie_custom_add_weapons;
	level._zombie_custom_add_weapons = ::custom_add_weapons;
	level.modw_prev_give_override = level.zombiemode_offhand_weapon_give_override;
	level.zombiemode_offhand_weapon_give_override = ::offhand_give_override;
}


// level._zombie_custom_add_weapons: the end of maps\_zombiemode_weapons::init_weapons, before the wall buys and the box
// read the prices
custom_add_weapons()
{
	if ( IsDefined( level.modw_prev_custom_add ) )
	{
		[[ level.modw_prev_custom_add ]]();
	}
	// a hint string the game already has: the wall buys selling these get a plain one at main_end (fix_wall_hints)
	hint = undefined;
	keys = GetArrayKeys( level.zombie_weapons );
	if ( IsDefined( level.zombie_weapons["m1911_zm"] ) )
	{
		hint = level.zombie_weapons["m1911_zm"].hint;
	}
	else if ( keys.size )
	{
		hint = level.zombie_weapons[keys[0]].hint;
	}
	added = GetArrayKeys( level.modw_added );
	for ( i = 0; i < added.size; i++ )
	{
		name = added[i];
		if ( IsDefined( level.zombie_weapons[name] ) )
		{
			continue; // in the retail list (maps\_zombiemode_weapons::init_weapons): registered with its own hint
		}
		s = level.modw_catalog[name];
		maps\_zombiemode_weapons::add_zombie_weapon( name, s.upgrade, hint, s.cost, s.vox, "", undefined );
		level.modw_plain_hint[name] = true;
		log( "register " + name + " cost " + s.cost );
	}
	// the other mods' price changes (mods/multiplier), now that every weapon has its price
	if ( IsDefined( level.modw_price_funcs ) )
	{
		for ( i = 0; i < level.modw_price_funcs.size; i++ )
		{
			[[ level.modw_price_funcs[i] ]]();
		}
	}
}


add_price_func( func )
{
	install();
	if ( !IsDefined( level.modw_price_funcs ) )
	{
		level.modw_price_funcs = [];
	}
	level.modw_price_funcs[level.modw_price_funcs.size] = func;
}


// ---------------------------------------------------------------------------------------------------------------
// wall buys
// ---------------------------------------------------------------------------------------------------------------

// the wall buys in a fixed order with a key that stays the same between games: the weapon the map put there and the
// spot ("m14_zm@-1440_2008")
wall_slots()
{
	if ( IsDefined( level.modw_wall_slots ) )
	{
		return level.modw_wall_slots;
	}
	level.modw_wall_slots = [];
	trigs = GetEntArray( "weapon_upgrade", "targetname" );
	for ( i = 0; i < trigs.size; i++ )
	{
		t = trigs[i];
		if ( !IsDefined( t.zombie_weapon_upgrade ) || !IsDefined( t.target ) )
		{
			continue;
		}
		if ( !IsDefined( t.modw_original ) )
		{
			t.modw_original = t.zombie_weapon_upgrade;
		}
		t.modw_key = t.modw_original + "@" + int( t.origin[0] ) + "_" + int( t.origin[1] );
		level.modw_wall_slots[level.modw_wall_slots.size] = t;
	}
	return level.modw_wall_slots;
}


// main_start only: the wall buy sells another weapon (the weapon must be requested first)
set_wall_weapon( trig, name )
{
	if ( trig.zombie_weapon_upgrade == name )
	{
		return;
	}
	trig.zombie_weapon_upgrade = name;
	model = GetEnt( trig.target, "targetname" );
	if ( IsDefined( model ) )
	{
		m = GetWeaponModel( name );
		if ( IsDefined( m ) && m != "" )
		{
			model SetModel( m );
		}
	}
	log( "wall " + trig.modw_key + " sells " + name );
}


// main_end: a wall buy selling a weapon the map has no hint text for shows a plain one with the price
fix_wall_hints()
{
	slots = wall_slots();
	for ( i = 0; i < slots.size; i++ )
	{
		t = slots[i];
		name = t.zombie_weapon_upgrade;
		if ( !IsDefined( level.modw_plain_hint ) || !IsDefined( level.modw_plain_hint[name] ) || !IsDefined( level.zombie_weapons[name] ) )
		{
			continue;
		}
		t SetHintString( "Hold ^3[{+activate}]^7 for " + weapon_title( name ) + " [Cost: " + level.zombie_weapons[name].cost + "]" );
	}
}


// ---------------------------------------------------------------------------------------------------------------
// weapons whose scripts live in another map's zone (mods/_stack/maps/mod_zones/<zone>.gsc fills these in)
// ---------------------------------------------------------------------------------------------------------------

// level.mod_zone_weapon_init[name]: the weapon script's init; level.mod_zone_weapon_give[name]: how a tactical grenade
// is given (the map's own offhand_weapon_give_override does it on its home map). Runs the inits of the weapons this
// game requested, once each.
zone_weapons_init()
{
	if ( !IsDefined( level.mod_zone_weapon_init ) )
	{
		return;
	}
	if ( !IsDefined( level.modw_zone_inited ) )
	{
		level.modw_zone_inited = [];
	}
	names = GetArrayKeys( level.mod_zone_weapon_init );
	for ( i = 0; i < names.size; i++ )
	{
		name = names[i];
		if ( IsDefined( level.modw_zone_inited[name] ) || !IsDefined( level.modw_added ) || !IsDefined( level.modw_added[name] ) )
		{
			continue;
		}
		if ( !IsDefined( level.zombie_weapons ) || !IsDefined( level.zombie_weapons[name] ) )
		{
			continue;
		}
		level.modw_zone_inited[name] = true;
		// the 31-79's gib flag is a Shangri-La client flag (zombie_temple.gsc sets it before the weapon's init)
		if ( name == "shrink_ray_zm" && !IsDefined( level._CF_ACTOR_RAGDOLL_IMPACT_GIB ) )
		{
			level._CF_ACTOR_RAGDOLL_IMPACT_GIB = 6;
		}
		[[ level.mod_zone_weapon_init[name] ]]();
		log( "weapon script init " + name );
	}
}


// level.zombiemode_offhand_weapon_give_override (retail weapon_give asks it first): a tactical grenade from another
// map's zone, given the way its home map does (zombie_cosmodrome.gsc offhand_weapon_give_override)
offhand_give_override( weapon )
{
	if ( IsDefined( level.mod_zone_weapon_give ) && IsDefined( level.mod_zone_weapon_give[weapon] )
		&& IsDefined( level.modw_zone_inited ) && IsDefined( level.modw_zone_inited[weapon] ) )
	{
		tac = self get_player_tactical_grenade();
		if ( IsDefined( tac ) && tac != weapon )
		{
			self SetWeaponAmmoClip( tac, 0 );
			self TakeWeapon( tac );
		}
		self [[ level.mod_zone_weapon_give[weapon] ]]();
		return true;
	}
	if ( IsDefined( level.modw_prev_give_override ) )
	{
		return self [[ level.modw_prev_give_override ]]( weapon );
	}
	return false;
}


// ---------------------------------------------------------------------------------------------------------------

log( msg )
{
	LogPrint( "modweapons: " + msg + "\n" );
}
