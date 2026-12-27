/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of gpl-defrag. It is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================
*/
//
// cg_demo.c -- playing other games' demos: Quake 3 and its mods (OSP, CPMA, Team Arena), Quake Live (.dm_91) and
// QPub (NOTQ3L). The engine reads the wire formats; here their numbers become baseq3's: configstrings, events,
// items, weapons, powerups, stats, means of death, gametypes and server commands.
// A demo is a file from anywhere, so every snapshot is also checked against the limits the rest of cgame relies on.
//
#include "cg_local.h"
#include "../game/bg_demo.h"

#define EVX				-1		// no baseq3 event: dropped
#define DEMO_WEAPONS	15		// Team Arena's three and Quake Live's HMG follow the grapple
#define MAX_DEMO_COORD	1000000.0f

// Quake Live's items. gpl-defrag has no green armor and no Team Arena weapons: the nearest thing is shown
static const char * const qlItems[] = {
	NULL,
	"item_armor_shard", "item_armor_combat", "item_armor_body", "item_armor_combat" /* jacket */,
	"item_health_small", "item_health", "item_health_large", "item_health_mega",
	"weapon_gauntlet", "weapon_shotgun", "weapon_machinegun", "weapon_grenadelauncher",
	"weapon_rocketlauncher", "weapon_lightning", "weapon_railgun", "weapon_plasmagun",
	"weapon_bfg", "weapon_grapplinghook",
	"ammo_shells", "ammo_bullets", "ammo_grenades", "ammo_cells", "ammo_lightning",
	"ammo_rockets", "ammo_slugs", "ammo_bfg",
	"holdable_teleporter", "holdable_medkit",
	"item_quad", "item_enviro", "item_haste", "item_invis", "item_regen", "item_flight",
	"team_CTF_redflag", "team_CTF_blueflag",
	NULL, NULL, NULL,											// kamikaze, portal, invulnerability
	"ammo_cells", "ammo_grenades", "ammo_bullets",				// nails, mines, belt
	NULL, NULL, NULL, NULL,										// scout, guard, doubler, armor regen
	NULL, NULL, NULL,											// neutral flag, cubes
	"weapon_plasmagun", "weapon_grenadelauncher", "weapon_machinegun",	// nailgun, prox launcher, chaingun
	NULL, "weapon_machinegun", "ammo_bullets", NULL,			// spawn armor, HMG and its ammo, ammo pack
	NULL, NULL, NULL											// keys
};

// 1 to 33 are baseq3's in the three below
#define FIRST_OWN_ITEM	34

static const char * const qpubItems[] = {
	NULL, NULL, NULL, NULL,										// coins, silly quad
	"team_CTF_redflag", "team_CTF_blueflag", "item_armor_combat" /* jacket */,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL,					// runes, ammo pack
	NULL, NULL, NULL,											// neutral flag, cubes
	"weapon_plasmagun", "weapon_grenadelauncher", "weapon_machinegun",
	"ammo_cells", "ammo_grenades", "ammo_bullets",
	"weapon_machinegun", "ammo_bullets"							// HMG
};

static const char * const taItems[] = {
	"team_CTF_redflag", "team_CTF_blueflag",
	NULL, NULL, NULL,											// kamikaze, portal, invulnerability
	"ammo_cells", "ammo_grenades", "ammo_bullets",
	NULL, NULL, NULL, NULL, NULL, NULL, NULL,					// persistant powerups, neutral flag, cubes
	"weapon_plasmagun", "weapon_grenadelauncher", "weapon_machinegun"
};

static const char * const cpmaItems[] = {
	"team_CTF_redflag", "team_CTF_blueflag",
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	NULL, NULL, NULL,
	"item_armor_combat"											// jacket
};

// weapons after the grapple: nailgun, prox launcher, chaingun, HMG
static const int demoWeapons[DEMO_WEAPONS - WP_NUM_WEAPONS] = {
	WP_PLASMAGUN, WP_GRENADE_LAUNCHER, WP_MACHINEGUN, WP_MACHINEGUN
};

static const int qlEvents[] = {
	EV_NONE, EV_FOOTSTEP, EV_FOOTSTEP_METAL, EV_FOOTSPLASH, EV_FOOTWADE, EV_SWIM,
	EV_FALL_SHORT, EV_FALL_MEDIUM, EV_FALL_FAR, EV_JUMP_PAD, EV_JUMP,
	EV_WATER_TOUCH, EV_WATER_LEAVE, EV_WATER_UNDER, EV_WATER_CLEAR,
	EV_ITEM_PICKUP, EV_GLOBAL_ITEM_PICKUP, EV_NOAMMO, EV_CHANGE_WEAPON, EVX /* drop weapon */, EV_FIRE_WEAPON,
	EV_USE_ITEM0, EV_USE_ITEM1, EV_USE_ITEM2, EV_USE_ITEM3, EV_USE_ITEM4, EV_USE_ITEM5, EV_USE_ITEM6, EV_USE_ITEM7,
	EV_USE_ITEM8, EV_USE_ITEM9, EV_USE_ITEM10, EV_USE_ITEM11, EV_USE_ITEM12, EV_USE_ITEM13, EV_USE_ITEM14, EV_USE_ITEM15,
	EV_ITEM_RESPAWN, EV_ITEM_POP, EV_PLAYER_TELEPORT_IN, EV_PLAYER_TELEPORT_OUT, EV_GRENADE_BOUNCE,
	EV_GENERAL_SOUND, EV_GLOBAL_SOUND, EV_GLOBAL_TEAM_SOUND,
	EV_BULLET_HIT_FLESH, EV_BULLET_HIT_WALL, EV_MISSILE_HIT, EV_MISSILE_MISS, EV_MISSILE_MISS_METAL,
	EV_RAILTRAIL, EV_SHOTGUN, EV_BULLET, EV_PAIN, EV_DEATH1, EV_DEATH2, EV_DEATH3, EVX /* drown */, EV_OBITUARY,
	EV_POWERUP_QUAD, EV_POWERUP_BATTLESUIT, EV_POWERUP_REGEN, EVX /* armor regen */, EV_GIB_PLAYER, EV_SCOREPLUM,
	EVX, EVX, EVX, EVX, EVX, EVX, EVX, EVX /* Team Arena's */, EV_STOPLOOPINGSOUND,
	EV_TAUNT, EV_TAUNT_YES, EV_TAUNT_NO, EV_TAUNT_FOLLOWME, EV_TAUNT_GETFLAG, EV_TAUNT_GUARDBASE, EV_TAUNT_PATROL,
	EV_FOOTSTEP /* snow */, EV_FOOTSTEP /* wood */, EV_ITEM_PICKUP /* seen by a spectator */
	// the rest (overtime, awards, thaws, damage plums, race) have no counterpart
};

static const int qlMods[] = {
	MOD_UNKNOWN, MOD_SHOTGUN, MOD_GAUNTLET, MOD_MACHINEGUN, MOD_GRENADE, MOD_GRENADE_SPLASH,
	MOD_ROCKET, MOD_ROCKET_SPLASH, MOD_PLASMA, MOD_PLASMA_SPLASH, MOD_RAILGUN, MOD_LIGHTNING,
	MOD_BFG, MOD_BFG_SPLASH, MOD_WATER, MOD_SLIME, MOD_LAVA, MOD_CRUSH, MOD_TELEFRAG, MOD_FALLING,
	MOD_SUICIDE, MOD_TARGET_LASER, MOD_TRIGGER_HURT, MOD_UNKNOWN /* nail */, MOD_MACHINEGUN /* chaingun */,
	MOD_UNKNOWN /* prox mine */, MOD_SUICIDE /* kamikaze */, MOD_SUICIDE /* juiced */, MOD_GRAPPLE,
	MOD_SUICIDE /* switched teams */, MOD_UNKNOWN /* thaw */, MOD_LIGHTNING /* discharge */,
	MOD_MACHINEGUN /* HMG */, MOD_RAILGUN /* headshot */
};

// Quake Live's powerup numbers; -1 where baseq3 has none
static const int qlPowerups[MAX_POWERUPS] = {
	-1 /* spawn armor */, PW_REDFLAG, PW_BLUEFLAG, PW_NEUTRALFLAG, PW_QUAD, PW_BATTLESUIT, PW_HASTE,
	PW_INVIS, PW_REGEN, PW_FLIGHT, -1, -1, -1, -1, -1, -1
};
#define QL_PW_FROZEN	15

// gametypes in the terms cgame draws them in: free for all, duel, teams, two flags
static const int qlGametypes[] = {
	GT_RUN, GT_TOURNAMENT, GT_RUN /* race */, GT_TEAM, GT_TEAM /* clan arena */, GT_CTF, GT_TEAM /* 1FCTF */,
	GT_TEAM /* obelisk */, GT_TEAM /* harvester */, GT_TEAM /* freeze */, GT_TEAM /* domination */,
	GT_CTF /* attack and defend */, GT_TEAM /* red rover */
};

static const int qpubGametypes[] = {
	GT_RUN, GT_TOURNAMENT, GT_SINGLE_PLAYER, GT_TEAM, GT_CTF, GT_TEAM /* 1FCTF */, GT_TEAM /* obelisk */,
	GT_TEAM /* harvester */, GT_RUN /* portal */, GT_CTF /* attack and defend */, GT_CTF /* classic CTF */,
	GT_TEAM /* arena */, GT_TEAM /* freeze */, GT_RUN /* race */, GT_TEAM /* domination */, GT_TEAM /* red rover */
};

static const int cpmaGametypes[] = {
	GT_RUN, GT_TOURNAMENT, GT_TOURNAMENT /* duel arena */, GT_TEAM, GT_CTF, GT_TEAM /* clan arena */,
	GT_TEAM /* freeze */, GT_CTF /* CTFS */, GT_CTF /* NTF */, GT_TEAM /* 2v2 */
};

static struct {
	int		itemMap[256];	// by the demo's item number: es->modelindex and event parameters are bytes
	int		numInlineModels;
} demo;


/*
=================
CG_DemoTypeOf

Whose numbers a gamestate uses
=================
*/
static demoType_t CG_DemoTypeOf( const gameState_t *gs ) {
	const char	*version, *info;

	info = gs->stringData + gs->stringOffsets[CS_SERVERINFO];
	if ( atoi( Info_ValueForKey( info, "protocol" ) ) == QL_DEMO_PROTOCOL_NUM ) {
		return DEMO_QUAKELIVE;
	}
	version = gs->stringData + gs->stringOffsets[CS_GAME_VERSION];
	if ( !Q_stricmpn( version, DEMO_VERSION_CPMA, sizeof( DEMO_VERSION_CPMA ) - 1 ) ) {
		return DEMO_CPMA;
	}
	if ( !Q_stricmpn( version, DEMO_VERSION_QPUB, sizeof( DEMO_VERSION_QPUB ) - 1 ) ) {
		return DEMO_QPUB;
	}
	info = gs->stringData + gs->stringOffsets[CS_SYSTEMINFO];
	if ( !Q_stricmp( Info_ValueForKey( info, "fs_game" ), "missionpack" ) ) {
		return DEMO_TEAMARENA;
	}
	return DEMO_QUAKE3;
}


static int CG_DemoItemByName( const char *classname ) {
	int		i;

	if ( classname ) {
		for ( i = 1 ; i < bg_numItems ; i++ ) {
			if ( bg_itemlist[i].classname && !Q_stricmp( bg_itemlist[i].classname, classname ) ) {
				return i;
			}
		}
	}
	return 0;
}


static void CG_DemoMapItems( demoType_t type ) {
	const char * const	*own;
	int			i, first, count;

	switch ( type ) {
	case DEMO_QUAKELIVE:	own = qlItems; first = 0; count = ARRAY_LEN( qlItems ); break;
	case DEMO_QPUB:			own = qpubItems; first = FIRST_OWN_ITEM; count = ARRAY_LEN( qpubItems ); break;
	case DEMO_TEAMARENA:	own = taItems; first = FIRST_OWN_ITEM; count = ARRAY_LEN( taItems ); break;
	case DEMO_CPMA:			own = cpmaItems; first = FIRST_OWN_ITEM; count = ARRAY_LEN( cpmaItems ); break;
	default:				own = NULL; first = bg_numItems; count = 0; break;
	}

	memset( demo.itemMap, 0, sizeof( demo.itemMap ) );
	for ( i = 1 ; i < first && i < bg_numItems ; i++ ) {
		demo.itemMap[i] = i;
	}
	for ( i = 0 ; i < count && first + i < ARRAY_LEN( demo.itemMap ) ; i++ ) {
		demo.itemMap[first + i] = CG_DemoItemByName( own[i] );
	}
}


static int CG_DemoItem( int num ) {
	return ( num < 0 || num >= ARRAY_LEN( demo.itemMap ) ) ? 0 : demo.itemMap[num];
}


/*
=================
CG_DemoConfigIndex

baseq3's index for one of the demo's configstrings, -1 for one it has no use for
=================
*/
int CG_DemoConfigIndex( int num ) {
	if ( num < 0 || num >= MAX_CONFIGSTRINGS ) {
		return -1;
	}

	switch ( cgs.demoType ) {
	case DEMO_CPMA:
		return num < CS_PARTICLES ? num : -1;

	case DEMO_QPUB:
		// 29 to 32 are the rounds of attack and defend
		return ( num < CS_PARTICLES && ( num <= CS_ITEMS || num > CS_MODELS ) ) ? num : -1;

	case DEMO_QUAKELIVE:
		if ( num < QL_CS_GAME_VERSION ) {
			return num;
		}
		switch ( num ) {
		case QL_CS_GAME_VERSION:		return CS_GAME_VERSION;
		case QL_CS_LEVEL_START_TIME:	return CS_LEVEL_START_TIME;
		case QL_CS_INTERMISSION:		return CS_INTERMISSION;
		case QL_CS_ITEMS:				return CS_ITEMS;
		case QL_CS_FLAGSTATUS:			return CS_FLAGSTATUS;
		case QL_CS_SHADERSTATE:			return CS_SHADERSTATE;
		case QL_CS_ROUND_TIME:			return CS_WARMUP;
		}
		if ( num >= QL_CS_MODELS && num < QL_CS_MODELS + MAX_MODELS ) {
			return CS_MODELS + num - QL_CS_MODELS;
		}
		if ( num >= QL_CS_SOUNDS && num < QL_CS_SOUNDS + MAX_SOUNDS ) {
			return CS_SOUNDS + num - QL_CS_SOUNDS;
		}
		if ( num >= QL_CS_PLAYERS && num < QL_CS_PLAYERS + MAX_CLIENTS ) {
			return CS_PLAYERS + num - QL_CS_PLAYERS;
		}
		if ( num >= QL_CS_LOCATIONS && num < QL_CS_LOCATIONS + MAX_LOCATIONS ) {
			return CS_LOCATIONS + num - QL_CS_LOCATIONS;
		}
		return -1;

	default:
		return num;
	}
}


static void CG_DemoSetString( gameState_t *gs, int index, const char *s ) {
	const int	len = strlen( s );

	if ( !len || gs->dataCount + len + 1 > MAX_GAMESTATE_CHARS ) {
		return;
	}
	gs->stringOffsets[index] = gs->dataCount;
	memcpy( gs->stringData + gs->dataCount, s, len + 1 );
	gs->dataCount += len + 1;
}


static int CG_DemoGametype( int num ) {
	const int	*types;
	int			count;

	switch ( cgs.demoType ) {
	case DEMO_QUAKELIVE:	types = qlGametypes; count = ARRAY_LEN( qlGametypes ); break;
	case DEMO_QPUB:			types = qpubGametypes; count = ARRAY_LEN( qpubGametypes ); break;
	case DEMO_CPMA:
		if ( num == -1 ) {
			return GT_TOURNAMENT;	// hoonymode
		}
		types = cpmaGametypes; count = ARRAY_LEN( cpmaGametypes ); break;
	case DEMO_TEAMARENA:
		if ( num > GT_CTF && num <= GT_CTF + 3 ) {
			return GT_TEAM;			// one flag, overload, harvester
		}
		// fall through
	default:
		return ( num >= 0 && num < GT_MAX_GAME_TYPE ) ? num : GT_RUN;
	}
	return ( num >= 0 && num < count ) ? types[num] : GT_RUN;
}


static void CG_DemoServerInfo( gameState_t *out, const char *raw, const char *match ) {
	static char	info[BIG_INFO_STRING];
	char		value[16];
	int			gametype, limit;

	Q_strncpyz( info, raw, sizeof( info ) );
	gametype = atoi( Info_ValueForKey( info, "g_gametype" ) );
	if ( match[0] ) {
		// CPMA: old versions have no g_gametype, and the limits are the match's
		Q_strncpyz( value, Info_ValueForKey( match, "t" ), sizeof( value ) );
		if ( value[0] ) {
			gametype = atoi( value );
		}
		limit = atoi( Info_ValueForKey( match, "tl" ) );
		Info_SetValueForKey_Big( info, "timelimit", va( "%i", limit ) );
		limit = atoi( Info_ValueForKey( match, "sl" ) );
		Info_SetValueForKey_Big( info, "fraglimit", va( "%i", limit ) );
		Info_SetValueForKey_Big( info, "capturelimit", va( "%i", limit ) );
	}
	Info_SetValueForKey_Big( info, "g_gametype", va( "%i", CG_DemoGametype( gametype ) ) );
	CG_DemoSetString( out, CS_SERVERINFO, info );
}


// the items a map has: a string of 0 and 1, by the demo's item numbers
static void CG_DemoItemString( gameState_t *out, const char *raw ) {
	char	items[MAX_ITEMS + 1];
	int		i;

	memset( items, '0', sizeof( items ) );
	items[bg_numItems] = '\0';
	for ( i = 1 ; raw[0] && raw[i] && i < ARRAY_LEN( demo.itemMap ) ; i++ ) {
		if ( raw[i] == '1' && demo.itemMap[i] ) {
			items[demo.itemMap[i]] = '1';
		}
	}
	CG_DemoSetString( out, CS_ITEMS, items );
}


/*
=================
CG_DemoGameState

Called with every gamestate the engine hands over while a demo plays: one with
other numbers is rewritten in place
=================
*/
void CG_DemoGameState( gameState_t *gs ) {
	static gameState_t	out;
	const char	*s, *match, *score;
	int			i, j, start;

	if ( !cgs.demoFile ) {
		return;
	}
	cgs.demoType = CG_DemoTypeOf( gs );
	CG_DemoMapItems( cgs.demoType );
	if ( cgs.demoType == DEMO_QUAKE3 ) {
		return;
	}

#define RAW( n )	( gs->stringData + gs->stringOffsets[n] )

	match = cgs.demoType == DEMO_CPMA ? RAW( CPMA_CS_GAMESTATE ) : "";

	memset( &out, 0, sizeof( out ) );
	out.dataCount = 1;
	CG_DemoServerInfo( &out, RAW( CS_SERVERINFO ), match );
	CG_DemoItemString( &out, RAW( cgs.demoType == DEMO_QUAKELIVE ? QL_CS_ITEMS : CS_ITEMS ) );

	if ( match[0] ) {
		score = RAW( CPMA_CS_SCORES );
		if ( !score[0] ) {
			score = match;
		}
		CG_DemoSetString( &out, CS_SCORES1, Info_ValueForKey( score, "sr" ) );
		CG_DemoSetString( &out, CS_SCORES2, Info_ValueForKey( score, "sb" ) );
		CG_DemoSetString( &out, CS_WARMUP, Info_ValueForKey( match, "tw" ) );
		start = (int)( (unsigned)atoi( Info_ValueForKey( match, "ts" ) ) + (unsigned)atoi( Info_ValueForKey( match, "td" ) ) );
		CG_DemoSetString( &out, CS_LEVEL_START_TIME, va( "%i", start ) );
	} else if ( cgs.demoType == DEMO_QUAKELIVE ) {
		// the match's warmup, or a round's countdown in the round based games
		s = RAW( QL_CS_ROUND_TIME );
		if ( atoi( s ) <= 0 ) {
			s = Info_ValueForKey( RAW( CS_WARMUP ), "time" );
		}
		CG_DemoSetString( &out, CS_WARMUP, s );
	}

	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ ) {
		j = CG_DemoConfigIndex( i );
		// what was set above stays
		if ( j < 0 || j == CS_SERVERINFO || j == CS_ITEMS || out.stringOffsets[j]
			|| ( cgs.demoType == DEMO_QUAKELIVE && j == CS_WARMUP ) ) {
			continue;
		}
		CG_DemoSetString( &out, j, RAW( i ) );
	}
#undef RAW

	*gs = out;
}


static int CG_DemoMod( int mod ) {
	switch ( cgs.demoType ) {
	case DEMO_QUAKELIVE:
		return ( mod >= 0 && mod < ARRAY_LEN( qlMods ) ) ? qlMods[mod] : MOD_UNKNOWN;
	case DEMO_TEAMARENA:
		if ( mod > MOD_TRIGGER_HURT && mod <= MOD_TRIGGER_HURT + 6 ) {
			return qlMods[mod];		// Quake Live kept Team Arena's
		}
		break;
	case DEMO_QPUB:
		if ( mod == MOD_GRAPPLE + 8 || mod == MOD_GRAPPLE + 10 ) {
			return MOD_MACHINEGUN;	// chaingun, HMG
		}
		break;
	default:
		break;
	}
	return ( mod >= 0 && mod <= MOD_GRAPPLE ) ? mod : MOD_UNKNOWN;
}


/*
=================
CG_DemoEvent

baseq3's number for an event, EV_NONE for one it has no use for or whose
parameters are out of range. es is the entity it is about, NULL for a player's own
=================
*/
static int CG_DemoEvent( int event, int *parm, const entityState_t *es ) {
	switch ( cgs.demoType ) {
	case DEMO_QUAKELIVE:
		event = ( event >= 0 && event < ARRAY_LEN( qlEvents ) ) ? qlEvents[event] : EVX;
		break;
	case DEMO_QPUB:
		if ( event == EV_GLOBAL_TEAM_SOUND + 1 ) {
			event = EVX;			// thirty seconds left in the round
		} else if ( event > EV_GLOBAL_TEAM_SOUND ) {
			event--;
		}
		break;
	case DEMO_CPMA:
		if ( event == 78 ) {
			event = EV_TAUNT;
		} else if ( event >= EV_PROXIMITY_MINE_STICK ) {
			event = EVX;
		} else if ( event >= EV_USE_ITEM1 && event <= EV_USE_ITEM15 ) {
			// its first three holdables are its own
			event = event >= EV_USE_ITEM4 ? event - 3 : EVX;
		}
		break;
	default:
		break;
	}

	if ( event <= EV_NONE || event > EV_TAUNT || event == EV_BULLET || event == EV_DEBUG_LINE ) {
		return EV_NONE;
	}
	if ( event >= EV_PROXIMITY_MINE_STICK && event <= EV_LIGHTNINGBOLT ) {
		return EV_NONE;
	}

	switch ( event ) {
	case EV_ITEM_PICKUP:
	case EV_GLOBAL_ITEM_PICKUP:
		*parm = CG_DemoItem( *parm );
		break;
	case EV_OBITUARY:
		if ( !es || es->otherEntityNum < 0 || es->otherEntityNum >= MAX_CLIENTS ) {
			return EV_NONE;
		}
		*parm = CG_DemoMod( *parm );
		break;
	case EV_GENERAL_SOUND:
	case EV_GLOBAL_SOUND:
		if ( *parm < 0 || *parm >= MAX_SOUNDS ) {
			return EV_NONE;
		}
		break;
	case EV_GLOBAL_TEAM_SOUND:
		if ( cgs.demoType == DEMO_CPMA && *parm >= GTS_REDOBELISK_ATTACKED ) {
			*parm += 2;				// it has no obelisk sounds
		}
		break;
	default:
		break;
	}
	return event;
}


static int CG_DemoWeapon( int weapon ) {
	if ( weapon >= WP_NUM_WEAPONS && weapon < DEMO_WEAPONS ) {
		return demoWeapons[weapon - WP_NUM_WEAPONS];
	}
	return ( weapon >= WP_NONE && weapon < WP_NUM_WEAPONS ) ? weapon : WP_NONE;
}


static int CG_DemoPowerupBits( int bits ) {
	int		i, out;

	if ( cgs.demoType == DEMO_QPUB ) {
		return bits & ( ( 1 << PW_NUM_POWERUPS ) - 1 );	// without the spawn protection
	}
	if ( cgs.demoType != DEMO_QUAKELIVE ) {
		return bits;
	}
	out = 0;
	for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
		if ( ( bits & ( 1 << i ) ) && qlPowerups[i] >= 0 ) {
			out |= 1 << qlPowerups[i];
		}
	}
	return out;
}


static int CG_DemoAnim( int anim, int fallback ) {
	return ( anim & ~ANIM_TOGGLEBIT ) >= 0 && ( anim & ~ANIM_TOGGLEBIT ) < MAX_TOTALANIMATIONS ? anim : fallback;
}


// no infinities, no NaNs and nothing far outside of any map
static void CG_DemoVector( vec3_t v ) {
	int		i;

	for ( i = 0 ; i < 3 ; i++ ) {
		if ( !( v[i] > -MAX_DEMO_COORD && v[i] < MAX_DEMO_COORD ) ) {
			v[i] = 0;
		}
	}
}


static void CG_DemoTrajectory( trajectory_t *tr ) {
	CG_DemoVector( tr->trBase );
	CG_DemoVector( tr->trDelta );
	if ( (unsigned)tr->trType > TR_GRAVITY || ( tr->trType == TR_SINE && tr->trDuration <= 0 ) ) {
		tr->trType = TR_STATIONARY;
	}
}


static void CG_DemoEntity( entityState_t *es ) {
	int		event;

	if ( (unsigned)es->eType >= ET_EVENTS ) {
		event = CG_DemoEvent( ( es->eType - ET_EVENTS ) & ~EV_EVENT_BITS, &es->eventParm, es );
		es->eType = event ? ET_EVENTS + event : ET_INVISIBLE;
		es->event = 0;
	} else if ( es->event ) {
		event = CG_DemoEvent( es->event & ~EV_EVENT_BITS, &es->eventParm, es );
		es->event = event | ( es->event & EV_EVENT_BITS );
	}

	if ( es->eType == ET_PLAYER && cgs.demoType == DEMO_QUAKELIVE && ( es->powerups & ( 1 << QL_PW_FROZEN ) ) ) {
		es->powerups = CG_DemoPowerupBits( es->powerups ) | ( 1 << PW_BATTLESUIT );	// a frozen body
		es->weapon = WP_NONE;
	} else {
		es->powerups = CG_DemoPowerupBits( es->powerups );
	}

	es->weapon = CG_DemoWeapon( es->weapon );
	if ( es->eType == ET_ITEM ) {
		es->modelindex = CG_DemoItem( es->modelindex );
	} else if ( (unsigned)es->modelindex >= MAX_MODELS
		|| ( es->solid == SOLID_BMODEL && es->modelindex >= demo.numInlineModels ) ) {
		// another version of the map
		es->modelindex = 0;
		es->solid = 0;
	}
	if ( (unsigned)es->modelindex2 >= MAX_MODELS ) {
		es->modelindex2 = 0;
	}
	if ( (unsigned)es->loopSound >= MAX_SOUNDS ) {
		es->loopSound = 0;
	}
	if ( es->eType == ET_SPEAKER ) {	// its clientNum is a random time, and sounds its only events
		event = es->event & ~EV_EVENT_BITS;
		if ( event != EV_GENERAL_SOUND && event != EV_GLOBAL_SOUND ) {
			es->event = 0;
		}
	} else if ( (unsigned)es->clientNum >= MAX_CLIENTS ) {
		if ( es->eType == ET_PLAYER ) {
			es->eType = ET_INVISIBLE;
		}
		es->clientNum = 0;
	}

	es->legsAnim = CG_DemoAnim( es->legsAnim, LEGS_IDLE );
	es->torsoAnim = CG_DemoAnim( es->torsoAnim, TORSO_STAND );
	if ( es->eType == ET_PLAYER && !( es->angles2[YAW] >= 0 && es->angles2[YAW] < 8 ) ) {
		es->angles2[YAW] = 0;		// the movement direction
	}

	CG_DemoTrajectory( &es->pos );
	CG_DemoTrajectory( &es->apos );
	CG_DemoVector( es->origin );
	CG_DemoVector( es->origin2 );
	CG_DemoVector( es->angles );
	CG_DemoVector( es->angles2 );
}


// the weapon bits and the ammo, with the stand-ins for the weapons gpl-defrag lacks
static void CG_DemoWeapons( playerState_t *ps ) {
	int		i, bits, weapon;

	bits = ps->stats[STAT_WEAPONS];
	for ( i = WP_NUM_WEAPONS ; i < DEMO_WEAPONS ; i++ ) {
		weapon = demoWeapons[i - WP_NUM_WEAPONS];
		if ( ps->weapon == i || ( ( bits & ( 1 << i ) ) && !( ps->stats[STAT_WEAPONS] & ( 1 << weapon ) ) ) ) {
			ps->stats[STAT_WEAPONS] |= 1 << weapon;
			ps->ammo[weapon] = ps->ammo[i];
		}
	}
	ps->stats[STAT_WEAPONS] &= ( 1 << WP_NUM_WEAPONS ) - 1;
	ps->weapon = CG_DemoWeapon( ps->weapon );
}


static void CG_DemoPlayerState( playerState_t *ps ) {
	int		stats[MAX_STATS], pers[MAX_PERSISTANT], powerups[MAX_POWERUPS];
	int		i, event, item;

	switch ( cgs.demoType ) {
	case DEMO_QUAKELIVE:
		memcpy( stats, ps->stats, sizeof( stats ) );
		memcpy( pers, ps->persistant, sizeof( pers ) );
		memcpy( powerups, ps->powerups, sizeof( powerups ) );
		memset( ps->stats, 0, sizeof( ps->stats ) );
		memset( ps->powerups, 0, sizeof( ps->powerups ) );

		ps->stats[STAT_HEALTH] = stats[0];
		ps->stats[STAT_HOLDABLE_ITEM] = stats[1];
		ps->stats[STAT_WEAPONS] = stats[3];
		ps->stats[STAT_ARMOR] = stats[4];
		ps->stats[STAT_CLIENTS_READY] = stats[6];
		ps->stats[STAT_MAX_HEALTH] = stats[7];

		ps->persistant[PERS_KILLED] = pers[7];
		ps->persistant[PERS_IMPRESSIVE_COUNT] = pers[8];
		ps->persistant[PERS_EXCELLENT_COUNT] = pers[9];
		ps->persistant[PERS_DEFEND_COUNT] = pers[10];
		ps->persistant[PERS_ASSIST_COUNT] = pers[11];
		ps->persistant[PERS_GAUNTLET_FRAG_COUNT] = pers[12];
		ps->persistant[PERS_CAPTURES] = pers[13];
		ps->persistant[PERS_ATTACKEE_ARMOR] = pers[14];

		for ( i = 0 ; i < MAX_POWERUPS ; i++ ) {
			if ( qlPowerups[i] >= 0 ) {
				ps->powerups[qlPowerups[i]] = powerups[i];
			}
		}
		if ( powerups[QL_PW_FROZEN] ) {
			ps->weapon = WP_NONE;
		}
		ps->pm_flags &= ( PMF_INVULEXPAND << 1 ) - 1;
		break;

	case DEMO_TEAMARENA:	// one more, after the holdable item
		for ( i = STAT_WEAPONS ; i < MAX_STATS - 1 ; i++ ) {
			ps->stats[i] = ps->stats[i + 1];
		}
		ps->stats[MAX_STATS - 1] = 0;
		break;

	case DEMO_QPUB:			// its own from here on
		for ( i = STAT_MAX_HEALTH + 1 ; i < MAX_STATS ; i++ ) {
			ps->stats[i] = 0;
		}
		ps->powerups[PW_NUM_POWERUPS] = 0;
		break;

	default:
		break;
	}

	CG_DemoWeapons( ps );

	item = CG_DemoItem( ps->stats[STAT_HOLDABLE_ITEM] );
	ps->stats[STAT_HOLDABLE_ITEM] = bg_itemlist[item].giType == IT_HOLDABLE ? item : 0;

	for ( i = 0 ; i < MAX_PS_EVENTS ; i++ ) {
		event = CG_DemoEvent( ps->events[i] & ~EV_EVENT_BITS, &ps->eventParms[i], NULL );
		ps->events[i] = event | ( ps->events[i] & EV_EVENT_BITS );
	}
	if ( ps->externalEvent ) {
		event = CG_DemoEvent( ps->externalEvent & ~EV_EVENT_BITS, &ps->externalEventParm, NULL );
		ps->externalEvent = event | ( ps->externalEvent & EV_EVENT_BITS );
	}

	if ( (unsigned)ps->clientNum >= MAX_CLIENTS ) {
		ps->clientNum = 0;
	}
	if ( (unsigned)ps->persistant[PERS_TEAM] >= TEAM_NUM_TEAMS ) {
		ps->persistant[PERS_TEAM] = TEAM_FREE;
	}
	if ( (unsigned)ps->loopSound >= MAX_SOUNDS ) {
		ps->loopSound = 0;
	}
	if ( (unsigned)ps->movementDir > 7 ) {
		ps->movementDir = 0;
	}
	ps->legsAnim = CG_DemoAnim( ps->legsAnim, LEGS_IDLE );
	ps->torsoAnim = CG_DemoAnim( ps->torsoAnim, TORSO_STAND );
	CG_DemoVector( ps->origin );
	CG_DemoVector( ps->velocity );
	CG_DemoVector( ps->viewangles );
	CG_DemoVector( ps->grapplePoint );
}


/*
=================
CG_DemoSnapshot

Every snapshot of a demo passes here before the rest of cgame sees it
=================
*/
void CG_DemoSnapshot( snapshot_t *snap ) {
	int		i;

	if ( !cgs.demoFile ) {
		return;
	}
	demo.numInlineModels = cgs.numInlineModels > MAX_MODELS ? MAX_MODELS : cgs.numInlineModels;
	CG_DemoPlayerState( &snap->ps );
	for ( i = 0 ; i < snap->numEntities ; i++ ) {
		CG_DemoEntity( &snap->entities[i] );
	}
}


static int CG_DemoArg( int base, int offset ) {
	return offset ? atoi( CG_Argv( base + offset ) ) : 0;
}


static void CG_DemoScores( const demoScores_t *def ) {
	int		i, base, count, client;
	score_t	*score;

	count = atoi( CG_Argv( def->count ) );
	if ( count < 0 || count > MAX_CLIENTS || trap_Argc() < def->base + count * def->stride ) {
		return;
	}
	if ( def->teamScores ) {
		cg.teamScores[0] = atoi( CG_Argv( def->teamScores ) );
		cg.teamScores[1] = atoi( CG_Argv( def->teamScores + 1 ) );
	}

	memset( cg.scores, 0, sizeof( cg.scores ) );
	cg.numScores = 0;
	for ( i = 0 ; i < count ; i++ ) {
		base = def->base + i * def->stride;
		client = atoi( CG_Argv( base ) );
		if ( client < 0 || client >= MAX_CLIENTS ) {
			continue;
		}
		score = &cg.scores[cg.numScores++];
		score->client = client;
		score->team = def->team ? CG_DemoArg( base, def->team ) : cgs.clientinfo[client].team;
		score->score = CG_DemoArg( base, def->score );
		score->ping = CG_DemoArg( base, def->ping );
		score->time = CG_DemoArg( base, def->time );
		score->accuracy = CG_DemoArg( base, def->accuracy );
		score->impressiveCount = CG_DemoArg( base, def->impressive );
		score->excellentCount = CG_DemoArg( base, def->excellent );
		score->gauntletCount = CG_DemoArg( base, def->gauntlet );
		score->defendCount = CG_DemoArg( base, def->defend );
		score->assistCount = CG_DemoArg( base, def->assist );
		score->captures = CG_DemoArg( base, def->captures );
		cgs.clientinfo[client].score = score->score;
	}
}


/*
=================
CG_DemoCommand

A server command of a demo. qtrue: it was handled here or means nothing to
gpl-defrag; the ones with baseq3's meaning go on to CG_ServerCommand
=================
*/
qboolean CG_DemoCommand( const char *cmd ) {
	static const char * const baseq3[] = { "cp", "print", "chat", "tchat", "map_restart", "remapShader", "tinfo",
		"loaddeferred", "loaddefered" };
	int		i, num;

	if ( !cgs.demoFile || cgs.demoType == DEMO_QUAKE3 || !strcmp( cmd, "clientLevelShot" ) ) {
		return qfalse;
	}

	if ( !strcmp( cmd, "cs" ) ) {
		num = atoi( CG_Argv( 1 ) );
		if ( cgs.demoType == DEMO_CPMA && ( num == CPMA_CS_GAMESTATE || num == CPMA_CS_SCORES ) ) {
			if ( num == CPMA_CS_GAMESTATE ) {
				CG_ConfigStringModified( CS_SERVERINFO );
				CG_ConfigStringModified( CS_WARMUP );
				CG_ConfigStringModified( CS_LEVEL_START_TIME );
			}
			CG_ConfigStringModified( CS_SCORES1 );
			CG_ConfigStringModified( CS_SCORES2 );
			return qtrue;
		}
		num = CG_DemoConfigIndex( num );
		if ( num >= 0 ) {
			CG_ConfigStringModified( num );
		}
		return qtrue;
	}

	if ( cgs.demoType == DEMO_QUAKELIVE ) {
		for ( i = 0 ; i < ARRAY_LEN( qlScores ) ; i++ ) {
			if ( !Q_stricmp( cmd, qlScores[i].name ) ) {
				CG_DemoScores( &qlScores[i] );
				return qtrue;
			}
		}
	} else if ( !strcmp( cmd, "scores" ) ) {
		return qfalse;				// baseq3's layout
	} else if ( cgs.demoType == DEMO_CPMA && !strcmp( cmd, cpmaScores.name ) ) {
		CG_DemoScores( &cpmaScores );
		return qtrue;
	}

	for ( i = 0 ; i < ARRAY_LEN( baseq3 ) ; i++ ) {
		if ( !Q_stricmp( cmd, baseq3[i] ) ) {
			return qfalse;
		}
	}
	return qtrue;
}


/*
=================
CG_DemoCheckMap

A demo plays on the player's own copy of its map
=================
*/
void CG_DemoCheckMap( void ) {
	fileHandle_t	f;
	int				len;

	if ( !cgs.demoFile ) {
		return;
	}
	len = trap_FS_FOpenFile( cgs.mapname, &f, FS_READ );
	if ( f ) {
		trap_FS_FCloseFile( f );
	}
	if ( len <= 0 ) {
		CG_Error( "This demo needs %s, which is not installed.%s", cgs.mapname, cgs.demoType == DEMO_QUAKELIVE ?
			" Add Quake Live's baseq3 folder to fs_mapspath to play its demos." : "" );
	}
}


/*
=================
CG_RunName

GT_RUN's name: it has free for all's number, which is what it is in another game's demo
=================
*/
const char *CG_RunName( void ) {
	const char	*game;

	if ( cgs.demoFile ) {
		game = Info_ValueForKey( CG_ConfigString( CS_SERVERINFO ), "gamename" );
		if ( cgs.demoType != DEMO_QUAKE3 || ( game[0] && Q_stricmp( game, "defrag" ) && Q_stricmp( game, "gpl-defrag" ) ) ) {
			return "Free for All";
		}
	}
	return "Defrag Race";
}
