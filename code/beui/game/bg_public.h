/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Foobar; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
//
// bg_public.h -- definitions shared by both the server game and client game modules

// because games can change separately from the main system version, we need a
// second version that must match between game and cgame

#define	GAME_VERSION		"baseq3-1"

/* OSP2-BE protocol values read by the be_ui menu and cgame (code/be_ui, from OSP2-BE) */
#define DEFAULT_PLAYER_MODEL "doom/black"
/* CS 807 (CS_OSP_CUSTOM_CLIENT) and CS 874 (CS_OSP_CUSTOM_CLIENT2) bits */
#define OSP_CUSTOM_CLIENT_ALT_WEAPON_FLAG      0x04
#define OSP_CUSTOM_CLIENT_OSP_HUD_FLAG         0x08
#define OSP_CUSTOM_CLIENT_TIMER_FLAG           0x10
#define OSP_CUSTOM_CLIENT_MAXFPS_FLAG          0x20
#define OSP_CUSTOM_CLIENT_2_ENABLE_DMG_INFO    0x01
#define OSP_CUSTOM_CLIENT_2_MAXFPS_RESTRICTED  0x02
#define CS_OSP2BE_TOURNEY_RESTRICTIONS          889
#define CS_OSP2BE_ITEM_CATALOG0                890
#define CS_OSP2BE_ITEM_CATALOG_COUNT           20
#define CS_OSP2BE_ITEM_CATALOG_LAST            (CS_OSP2BE_ITEM_CATALOG0 + CS_OSP2BE_ITEM_CATALOG_COUNT - 1)
#define CS_OSP2BE_PREDICT                      910  /* was CS_OSP2BE_MISSILE_PREDICT */
#define CS_OSP2BE_HITBOX                       911
#define CS_OSP2BE_MOVEMENT_LOCK                912  /* FPS lock: 0=off, >0=q3msk-style velocity quantize */
#define CS_OSP2BE_QL_PMOVEINFO                 940
#define CS_OSP2BE_QL_WEAPONINFO                941
#define DF_INSTANT_WEAPON_CHANGE    256
#define DF_NO_BUNNY                 512
#define RAT_EASYPICKUP          (1 << 0)
#define RAT_POWERUPGLOWS        (1 << 1)
#define RAT_SCREENSHAKE         (1 << 2)
#define RAT_PREDICTMISSILES     (1 << 3)
#define RAT_FASTSWITCH          (1 << 4)
#define RAT_FASTWEAPONS         (1 << 5)
#define RAT_RAMPJUMP            (1 << 7)
#define RAT_ALLOWFORCEDMODELS   (1 << 8)
#define RAT_FRIENDSWALLHACK     (1 << 9)
#define RAT_SPECSHOWZOOM        (1 << 10)
#define RAT_BRIGHTSHELL         (1 << 11)
#define RAT_NEWSHOTGUN          (1 << 12)
#define RAT_ADDITIVEJUMP        (1 << 13)
#define RAT_NOTIMENUDGE         (1 << 14)
#define RAT_FLAGINDICATOR       (1 << 15)
#define RAT_REGULARFOOTSTEPS    (1 << 16)
#define RAT_NOINVISWALLS        (1 << 17)
#define RAT_NOBOBUP             (1 << 18)
#define RAT_FASTSWIM            (1 << 19)
#define RAT_SWINGGRAPPLE        (1 << 20)
#define RAT_BRIGHTOUTLINE       (1 << 21)
#define RAT_BRIGHTMODEL         (1 << 22)
#define RAT_SMOOTHSTAIRS        (1 << 23)
#define RAT_NOOVERBOUNCE        (1 << 24)
#define RAT_FREEZETAG           (1 << 25)
#define RAT_CROUCHSLIDE         (1 << 26)
#define RAT_SLIDEMODE           (1 << 27)
#define RAT_FORCETAUNTS         (1 << 28)
#define RAT_PASSENEMIES         (1 << 29)   /* g_passPlayers & 1 */
#define RAT_PASSALLIES          (1 << 30)   /* g_passPlayers & 2 */
/* Server settings flags, read by cgame and by the server info screen of ui */
/* CS 888 (CS_OSP2BE_DISABLED_FEATURES), names: CG_PrintDisabledFeatures, beui_serverinfo.c */
#define CG_BE_TEAM_FOE_WH       (1 << 0) // 1
#define CG_BE_MODELSOUND        (1 << 1) // 2
#define CG_BE_ALT_GRENADES      (1 << 2) // 4
#define CG_BE_ENEMYLIGHTNING    (1 << 3) // 8
#define CG_BE_MARK_TEAMMATE     (1 << 4) // 16
#define CG_BE_ALT_SHADOW        (1 << 5) // 32
#define CG_BE_ALT_BLOOD         (1 << 6) // 64
#define CG_BE_PLASMAGUN_COLOR     (1 << 7) // 128
#define CG_BE_OUTLINE           (1 << 8) // 256
#define CG_BE_TEAM_INDICATOR    (1 << 9) // 512
#define CG_BE_DAMAGEINFO        (1 << 10) // 1024
#define CG_BE_FULLBRIGHT        (1 << 11) // 2048
#define CG_BE_TEAMTASKS         (1 << 12) // 4096
#define CG_BE_NO_EXPLOSIONS     (1 << 13) // 8192
#define CG_BE_TEAM_FROZEN       (1 << 14) // 16384
#define CG_BE_HUD_MARKERS       (1 << 15) // 32768
#define CG_BE_METAL_FOOTSTEPS   (1 << 16) // 65536
#define CG_BE_AUTOJUMP          (1 << 17) // 131072
#define CG_BE_HITBOX            (1 << 18) // 262144
#define CG_BE_KILLCAM           (1 << 19) // 524288

/* CS 889 (CS_OSP2BE_TOURNEY_RESTRICTIONS) */
#define OSP2BE_TOURNEY_MODE_FPS_LOCK              (1 << 0) // 1 - com_maxfps 125/250, locked during match

/* CS 806 (CS_OSP_SERVER_MODE) */
#define  OSP_SERVER_MODE_VQ3      0
#define  OSP_SERVER_MODE_PROMODE  1
#define  OSP_SERVER_MODE_CQ3      2
#define  OSP_SERVER_MODE_CPMA     4
#define  OSP_SERVER_MODE_PROMODE_OPT1      0x11
#define  OSP_SERVER_MODE_PROMODE_OPT2      0x21




#define	DEFAULT_GRAVITY		800
#define	GIB_HEALTH			-40
#define	ARMOR_PROTECTION	0.66

#define	HEALTH_SOFT_LIMIT	100
#define	AMMO_HARD_LIMIT		200

#define	MAX_ITEMS			256

#define	RANK_TIED_FLAG		0x4000

#define DEFAULT_SHOTGUN_SPREAD	700
#define DEFAULT_SHOTGUN_COUNT	11

#define	ITEM_RADIUS			15		// item sizes are needed for client side pickup detection

#define	LIGHTNING_RANGE		768

#define	SCORE_NOT_PRESENT	-9999	// for the CS_SCORES[12] when only one player is present
#define	SCORE_FORFEIT		-999	// NOTQL: the score of a duellist or team that forfeited

#define	VOTE_TIME			30000	// 30 seconds before vote times out

#define	DROPPED_TIME		30000   // 30 seconds before removing  dropped items

#define	MINS_Z				-24
#define	DEFAULT_VIEWHEIGHT	26
#define CROUCH_VIEWHEIGHT	12
#define	DEAD_VIEWHEIGHT		-16

#define	PM_STEP_HEIGHT		18

//
// config strings are a general means of communicating variable length strings
// from the server to all connected clients.
//

// CS_SERVERINFO and CS_SYSTEMINFO are defined in q_shared.h
#define	CS_MUSIC				2
#define	CS_MESSAGE				3		// from the map worldspawn's message field
#define	CS_MOTD					4		// g_motd string for server message of the day
#define	CS_WARMUP				5		// server time when the match will be restarted
#define	CS_SCORES1				6
#define	CS_SCORES2				7
#define CS_VOTE_TIME			8
#define CS_VOTE_STRING			9
#define	CS_VOTE_YES				10
#define	CS_VOTE_NO				11

#define CS_TEAMVOTE_TIME		12
#define CS_TEAMVOTE_STRING		14
#define	CS_TEAMVOTE_YES			16
#define	CS_TEAMVOTE_NO			18

#define	CS_GAME_VERSION			20
#define	CS_LEVEL_START_TIME		21		// so the timer only shows the current level
#define	CS_INTERMISSION			22		// when 1, fraglimit/timelimit has been hit and intermission will start in a second or two
										// 2: Threewave top-ten screen (g_highscoresIntermission)

// Threewave top ten: "highscores<1..TOPTEN_CATEGORIES>" server command, TOPTEN_ENTRIES rows
#define	TOPTEN_CATEGORIES		3
#define	TOPTEN_ENTRIES			10
#define CS_FLAGSTATUS			23		// string indicating flag status in CTF
#define CS_SHADERSTATE			24
#define CS_BOTINFO				25

#define	CS_ITEMS				27		// string of 0's and 1's that tell which items are present

#define CS_ATD_ROUNDSCORES		29		// GT_CTFS: space-delimited red/blue score pairs per completed half-round
#define CS_ATD_ROUNDSTART		30		// GT_CTFS: server time (ms) when the current round went live; "0" if not active
#define CS_ATD_RESPAWNED		31		// GT_CTFS: epoch when players were respawned to spawns; "0" otherwise
#define CS_ATD_ACCUMULATED		32		// GT_CTFS: total play time (ms) accumulated from completed rounds; "0" otherwise

#define MAX_ATD_ROUNDS_STORED	500		// max half-rounds stored server-side (250 display rounds)
#define MAX_ATD_ROUNDS_WINDOW	22		// half-rounds transmitted in CS sliding window (11 display rounds)
#define MAX_ATD_ROUNDS			MAX_ATD_ROUNDS_STORED	// backward-compat alias

#define	CS_MODELS				32
#define	CS_SOUNDS				(CS_MODELS+MAX_MODELS)
#define	CS_PLAYERS				(CS_SOUNDS+MAX_SOUNDS)
#define CS_LOCATIONS			(CS_PLAYERS+MAX_CLIENTS)
#define CS_PARTICLES			(CS_LOCATIONS+MAX_LOCATIONS)

#define CS_MAX					(CS_PARTICLES+MAX_LOCATIONS)

// Portal configstrings — 64 slots, one per portal map slot (portals 1..64)
#define CS_PORTALS				(CS_MAX)
#define CS_PORTAL_TRANSITION	(CS_PORTALS + 64)	// serverTime when portal vote transition ends; "0" = inactive
#define CS_PORTAL_MINIGAME		(CS_PORTALS + 65)	// info string: g = mini-game (-1 none), n = name, r = scoring rules, e = vote end time
#define MAX_PORTAL_MINIGAMES	5

#if (CS_PORTAL_MINIGAME) >= MAX_CONFIGSTRINGS
#error overflow: CS_PORTAL_MINIGAME >= MAX_CONFIGSTRINGS
#endif

// Portal slots 65..128 (q3start128: gates 9-16) use two otherwise free configstring
// ranges, around the OSP2-BE ones (889-912, 940-941). Map a portal number to its
// configstring with BG_PortalConfigstring(), never by adding to CS_PORTALS.
#define MAX_PORTAL_SLOTS		128
#define PORTAL_SLOTS_HUB64		64		// q3start: gates 1-8
#define CS_PORTALS2				913		// portals 65..91
#define CS_PORTALS2_COUNT		27
#define CS_PORTALS3				942		// portals 92..128
#define CS_PORTALS3_COUNT		37

// Admin pause (g_pause.c): "<pause level.time> <resume level.time>", empty when
// the match runs. The resume time is 0 until an unpause countdown starts.
#define CS_PAUSE				979

// End-of-match map vote (g_mappool.c): "map_0\..\title_0\..\gt_0\..\e\<end level.time>" for up to three
// pool entries, empty when there is none; CS_ENDVOTE_COUNTS "0\<votes>\1\<votes>\2\<votes>".
#define CS_ENDVOTE				980
#define CS_ENDVOTE_COUNTS		981
#define ENDVOTE_TIME			20000

#if CS_ENDVOTE_COUNTS >= MAX_CONFIGSTRINGS
#error the end vote configstrings are past MAX_CONFIGSTRINGS
#endif
#if (CS_PORTALS2 + CS_PORTALS2_COUNT) > 940 || (CS_PORTALS3 + CS_PORTALS3_COUNT) > CS_PAUSE
#error portal configstrings overlap the OSP2-BE / XQ3E / pause ones
#endif
#if (PORTAL_SLOTS_HUB64 + CS_PORTALS2_COUNT + CS_PORTALS3_COUNT) != MAX_PORTAL_SLOTS
#error portal configstring ranges must cover MAX_PORTAL_SLOTS
#endif

int BG_PortalConfigstring( int portalNum );	// configstring of portal 1..MAX_PORTAL_SLOTS, -1 if out of range
int BG_PortalForConfigstring( int num );	// portal number of a configstring, 0 if none

//CPM
#define CS_PROMODE             16

// OSP2-BE configstrings
#define CS_OSP_SERVER_MODE                        806
#define CS_OSP_CUSTOM_CLIENT                      807
#define CS_OSP_ALLOW_PMOVE                        809
#define CS_OSP_MAXPACKETS_MIN                     810
#define CS_OSP_MAXPACKETS_MAX                     811
#define CS_OSP_TIMENUDGE_MIN                      812
#define CS_OSP_TIMENUDGE_MAX                      813
#define CS_OSP_VERSION_STR                        814
#define CS_OSP_CLAN_BASE_TEAM_DM                  815
#define CS_OSP_MOTD0                              816
#define CS_OSP_MOTD1                              817
#define CS_OSP_MOTD2                              818
#define CS_OSP_MOTD3                              819
#define CS_OSP_MOTD4                              820
#define CS_OSP_MOTD5                              821
#define CS_OSP_MOTD6                              822
#define CS_OSP_MOTD7                              823
#define CS_OSP_CUSTOM_GFX                         824
#define CS_OSP_DECALS                             840
#define CS_OSP_AUTH                               872
#define CS_OSP_FREEZE_GAME_TYPE                   873
#define CS_OSP_CUSTOM_CLIENT2                     874
#define CS_OSP2BE_SUPPORTED                       887
#define CS_OSP2BE_DISABLED_FEATURES               888
#define XQ3E_ALLOW_FEATURES                       1000

#if (CS_MAX) > MAX_CONFIGSTRINGS
#error overflow: (CS_MAX) > MAX_CONFIGSTRINGS
#endif

typedef enum {
	// Threewave CTF 1.7's numbering (qagame name table: ffa tournament single
	// team ctf oneflag obelisk harvester portal capturestrike cctf arena).
	// Never renumber: server configs, votes, portal p_gtPortal## and demos use it.
	GT_FFA,				// 0: free for all
	GT_TOURNAMENT,		// 1: one on one tournament
	GT_SINGLE_PLAYER,	// 2: single player ffa

	//-- team games go after this --

	GT_TEAM,			// 3: team deathmatch
	GT_CTF,				// 4: capture the flag
	GT_1FCTF,			// 5: One Flag CTF ("oneflag")
	GT_OBELISK,			// 6: Overload ("obelisk")
	GT_HARVESTER,		// 7: Harvester ("harvester")
	GT_PORTAL,			// 8: Threewave portal: G_InitGame runs it as GT_FFA + p_enablePortal 1
	GT_CTFS,			// 9: Attack & Defend (Threewave CaptureStrike)
	GT_CCTF,			// 10: Threewave Classic CTF: G_InitGame runs it as GT_CTF + g_runes 1
	GT_CA,				// 11: Threewave Arena
	GT_FREEZE,			// 12: Freeze Tag (notql)
	GT_RACE,			// 13: Race (notql), everyone for himself
	GT_DOMINATION,		// 14: Domination (notql)
	GT_REDROVER,		// 15: Red Rover (notql): teams, but each player's own score
	GT_MAX_GAME_TYPE
} gametype_t;

#define GT_IS_TEAM(gt)			( (gt) >= GT_TEAM && (gt) != GT_RACE )
// Played to a capturelimit (or a limit of its own), not to a fraglimit.
#define GT_IS_OBJECTIVE(gt)		( (gt) >= GT_CTF && (gt) != GT_RACE )

// Round-based elimination modes (Threewave Arena, Attack & Defend): the dead
// spectate until the round ends, their real team travels as "rt".
#define GT_IS_ROUND_ELIM(gt)	( (gt) == GT_CA || (gt) == GT_CTFS )
// Team Arena objective modes (neutral flag, obelisks, skulls).
#define GT_IS_TA_MODE(gt)		( (gt) >= GT_1FCTF && (gt) <= GT_HARVESTER )

typedef enum { GENDER_MALE, GENDER_FEMALE, GENDER_NEUTER } gender_t;

/*
===================================================================================

PMOVE MODULE

The pmove code takes a player_state_t and a usercmd_t and generates a new player_state_t
and some other output data.  Used for local prediction on the client game and true
movement on the server game.
===================================================================================
*/

typedef enum {
	PM_NORMAL,		// can accelerate and turn
	PM_NOCLIP,		// noclip movement
	PM_SPECTATOR,	// still run into walls
	PM_DEAD,		// no acceleration or turning, but free falling
	PM_FREEZE,		// stuck in place with no control
	PM_INTERMISSION,	// no movement or status bar
	PM_SPINTERMISSION	// no movement or status bar
} pmtype_t;

typedef enum {
	WEAPON_READY,
	WEAPON_RAISING,
	WEAPON_DROPPING,
	WEAPON_FIRING
} weaponstate_t;

// pmove->pm_flags
#define	PMF_DUCKED			1
#define	PMF_JUMP_HELD		2
#define	PMF_BACKWARDS_JUMP	8		// go into backwards land
#define	PMF_BACKWARDS_RUN	16		// coast down to backwards run
#define	PMF_TIME_LAND		32		// pm_time is time before rejump
#define	PMF_TIME_KNOCKBACK	64		// pm_time is an air-accelerate only time
#define	PMF_TIME_WATERJUMP	256		// pm_time is waterjump
#define	PMF_RESPAWNED		512		// clear after attack and jump buttons come up
#define	PMF_USE_ITEM_HELD	1024
#define PMF_GRAPPLE_PULL	2048	// pull towards grapple location
#define PMF_FOLLOW			4096	// spectate following another player
#define PMF_SCOREBOARD		8192	// spectate as a scoreboard
#define PMF_INVULEXPAND		16384	// invulnerability sphere set to full size
#define PMF_PAUSED			32768	// admin pause (with PM_FREEZE): no movement at all, any g_moveType

#define	PMF_ALL_TIMES	(PMF_TIME_WATERJUMP|PMF_TIME_LAND|PMF_TIME_KNOCKBACK)

#define	MAXTOUCH	32
typedef struct {
	// state (in / out)
	playerState_t	*ps;

	// command (in)
	usercmd_t	cmd;
	int			tracemask;			// collide against these types of surfaces
	int			debugLevel;			// if set, diagnostic output will be printed
	qboolean	gauntletHit;		// true if a gauntlet attack would actually hit something

	int			framecount;

	// results (out)
	int			numtouch;
	int			touchents[MAXTOUCH];

	vec3_t		mins, maxs;			// bounding box size

	int			watertype;
	int			waterlevel;

	//float		xyspeed;

	// for fixed msec Pmove
	int			pmove_fixed;
	int			pmove_msec;

	int         grapplePull;
    int         movetype;  //physics type

    //fast rail and fast weapon switch
    int         fastRail;
    int         fastWeaponSwitch;
    int         qlWeapons;   // g_qlWeapons: Quake Live reload times
    int         lithium;          // g_lithium (FFA / tourney / TDM): Threewave grapple speeds
    int         grappleSpeedCap;  // g_grappleSpeedCap: speed cap after the hook lets go (0 off)
    int         monkeyPull;       // g_monkeyGrapplePull: pull speed with the monkey rune

    qboolean    noFootsteps;    // if the game is setup for no footsteps by the server
    qboolean    replay;         // the server replaying a client's prediction (G_ShotEye): leave shared state alone

	// callbacks to test the world
	// these will be different functions during game and cgame
	void		(*trace)( trace_t *results, const vec3_t start, const vec3_t mins, const vec3_t maxs, const vec3_t end, int passEntityNum, int contentMask );
	int			(*pointcontents)( const vec3_t point, int passEntityNum );
} pmove_t;

// if a full pmove isn't done on the client, you can just update the angles
void PM_UpdateViewAngles( playerState_t *ps, const usercmd_t *cmd );
void Pmove (pmove_t *pmove);

// NOTQ3L: more than one command to an 8 ms step (com_maxfps above 125). The step runs on its first command; the
// commands after it in the same step are folded into the next step's: their buttons are kept, and an attack pressed
// in one of them fires with that command's aim and time. Server (ClientThink_real) and cgame (prediction) both.
typedef struct {
	int		buttons;		// of the folded commands
	int		lastButtons;	// of the command before, to see a press
	int		pressTime;		// serverTime of the folded command that pressed attack, 0 none
	int		pressAngles[3];
} pmoveFold_t;

qboolean BG_FoldCommand( pmoveFold_t *fold, const usercmd_t *cmd );
int BG_UnfoldCommand( pmoveFold_t *fold, usercmd_t *cmd );

//===================================================================================


// player_state->stats[] indexes
// NOTE: may not have more than 16
typedef enum {
	STAT_HEALTH,
	STAT_HOLDABLE_ITEM,
#ifdef MISSIONPACK
	STAT_PERSISTANT_POWERUP,
#endif
	STAT_WEAPONS,					// 16 bit fields
	STAT_ARMOR,
	STAT_DEAD_YAW,					// look this direction when dead (FIXME: get rid of?)
	STAT_CLIENTS_READY,				// bit mask of clients wishing to exit the intermission (FIXME: configstring?)
	STAT_MAX_HEALTH,				// health / armor limit, changable by handicap
    STAT_TIME_LASTJUMP,
    STAT_OSP_PHYS = 7,              // OSP physics type
    STAT_RAIL_DELAY = 8,
    STAT_ARMOR_TYPE = 9,            // armor type: red/green/yellow (OSP2-BE)
    STAT_OSP_10 = 10,
    STAT_WEAPON_DELAY = 11,
    STAT_SLIDE_TIME = 12,           // crouchslide timer (ms)
    STAT_RUNE = 13,                 // Classic CTF rune carried (rune_t)
    STAT_GRAPPLE_RELEASED = 14      // g_grappleSpeedCap: the hook just let go, pmove caps the speed once
} statIndex_t;

// Threewave Classic CTF runes (item giTag of IT_RUNE items, STAT_RUNE)
typedef enum {
	RUNE_NONE,
	RUNE_STRENGTH,
	RUNE_RESISTANCE,
	RUNE_HASTE,
	RUNE_REGEN,
	RUNE_VAMPIRE,
	RUNE_MONKEY,
	RUNE_NUM_RUNES
} rune_t;


// player_state->persistant[] indexes
// these fields are the only part of player_state that isn't
// cleared on respawn
// NOTE: may not have more than 16
typedef enum {
	PERS_SCORE,						// !!! MUST NOT CHANGE, SERVER AND GAME BOTH REFERENCE !!!
	PERS_HITS,						// total points damage inflicted so damage beeps can sound on change
	PERS_RANK,						// player rank or team rank
	PERS_TEAM,						// player team
	PERS_SPAWN_COUNT,				// incremented every respawn
	PERS_PLAYEREVENTS,				// 16 bits that can be flipped for events
	PERS_ATTACKER,					// clientnum of last damage inflicter
	PERS_ATTACKEE_ARMOR,			// health/armor of last person we attacked
	PERS_KILLED,					// count of the number of times you died
	// player awards tracking
	PERS_IMPRESSIVE_COUNT,			// two railgun hits in a row
	PERS_EXCELLENT_COUNT,			// two successive kills in a short amount of time
	PERS_DEFEND_COUNT,				// defend awards
	PERS_ASSIST_COUNT,				// assist awards
	PERS_GAUNTLET_FRAG_COUNT,		// kills with the gauntlet
	PERS_CAPTURES					// captures
} persEnum_t;


// entityState_t->eFlags
#define	EF_DEAD				0x00000001		// don't draw a foe marker over players with EF_DEAD
#define EF_TICKING			0x00000002		// used to make players play the prox mine ticking sound
#define	EF_TELEPORT_BIT		0x00000004		// toggled every time the origin abruptly changes
#define	EF_AWARD_EXCELLENT	0x00000008		// draw an excellent sprite
#define EF_PLAYER_EVENT		0x00000010
#define	EF_BOUNCE			0x00000010		// for missiles
#define	EF_BOUNCE_HALF		0x00000020		// for missiles
#define	EF_AWARD_GAUNTLET	0x00000040		// draw a gauntlet sprite
#define	EF_NODRAW			0x00000080		// may have an event, but no model (unspawned items)
#define	EF_FIRING			0x00000100		// for lightning gun
#define	EF_KAMIKAZE			0x00000200
#define	EF_MOVER_STOP		0x00000400		// will push otherwise
#define EF_AWARD_CAP		0x00000800		// draw the capture sprite
#define	EF_TALK				0x00001000		// draw a talk balloon
#define	EF_CONNECTION		0x00002000		// draw a connection trouble sprite
#define	EF_VOTED			0x00004000		// already cast a vote
#define	EF_AWARD_IMPRESSIVE	0x00008000		// draw an impressive sprite
#define	EF_AWARD_DEFEND		0x00010000		// draw a defend sprite
#define	EF_AWARD_ASSIST		0x00020000		// draw a assist sprite
#define EF_AWARD_DENIED		0x00040000		// denied
#define EF_TEAMVOTED		0x00080000		// already cast a team vote

#define EF_PERSISTANT ( EF_CONNECTION | EF_VOTED | EF_TEAMVOTED )
#define EF_AWARDS ( EF_AWARD_IMPRESSIVE | EF_AWARD_EXCELLENT | EF_AWARD_GAUNTLET | EF_AWARD_ASSIST | EF_AWARD_DEFEND | EF_AWARD_CAP )

#define EF_NOPREDICT ( EF_AWARDS | EF_PERSISTANT | EF_TALK )

// NOTE: may not have more than 16
typedef enum {
	PW_NONE,

	PW_QUAD,
	PW_BATTLESUIT,
	PW_HASTE,
	PW_INVIS,
	PW_REGEN,
	PW_FLIGHT,

	PW_REDFLAG,
	PW_BLUEFLAG,
	PW_NEUTRALFLAG,

	PW_SCOUT,
	PW_GUARD,
	PW_DOUBLER,
	PW_AMMOREGEN,
	PW_INVULNERABILITY,

	PW_SPAWNPROTECTION,     /* spawn protection timer */

	PW_NUM_POWERUPS

} powerup_t;

typedef enum {
	HI_NONE,

	HI_TELEPORTER,
	HI_MEDKIT,
	HI_KAMIKAZE,
	HI_PORTAL,
	HI_INVULNERABILITY,

	HI_NUM_HOLDABLE
} holdable_t;


typedef enum {
	WP_NONE,

	WP_GAUNTLET,
	WP_MACHINEGUN,
	WP_SHOTGUN,
	WP_GRENADE_LAUNCHER,
	WP_ROCKET_LAUNCHER,
	WP_LIGHTNING,
	WP_RAILGUN,
	WP_PLASMAGUN,
	WP_BFG,
	WP_GRAPPLING_HOOK,
	WP_NAILGUN,			// NOTQ3L: Team Arena's numbers, then Quake Live's HMG; in every mode
	WP_PROX_LAUNCHER,
	WP_CHAINGUN,
	WP_HMG,

	WP_NUM_WEAPONS,
	WP_PENDING = WP_NUM_WEAPONS, // used in ui_players.c
	WP_MAX_WEAPONS = 16
} weapon_t;

// g_grapple bits: the hook as a weapon, as a tool on +button5, or both
#define GRAPPLE_ONHAND		1
#define GRAPPLE_OFFHAND		2


// reward sounds (stored in ps->persistant[PERS_PLAYEREVENTS])
#define	PLAYEREVENT_DENIEDREWARD		0x0001
#define	PLAYEREVENT_GAUNTLETREWARD		0x0002
#define PLAYEREVENT_HOLYSHIT			0x0004

// entityState_t->event values
// entity events are for effects that take place relative
// to an existing entities origin.  Very network efficient.

// two bits at the top of the entityState->event field
// will be incremented with each change in the event so
// that an identical event started twice in a row can
// be distinguished.  And off the value with ~EV_EVENT_BITS
// to retrieve the actual event number
#define	EV_EVENT_BIT1		0x00000100
#define	EV_EVENT_BIT2		0x00000200
#define	EV_EVENT_BITS		(EV_EVENT_BIT1|EV_EVENT_BIT2)

#define	EVENT_VALID_MSEC	300

typedef enum {
	EV_NONE,

	EV_FOOTSTEP,
	EV_FOOTSTEP_METAL,
	EV_FOOTSPLASH,
	EV_FOOTWADE,
	EV_SWIM,

	EV_STEP_4,
	EV_STEP_8,
	EV_STEP_12,
	EV_STEP_16,

	EV_FALL_SHORT,
	EV_FALL_MEDIUM,
	EV_FALL_FAR,

	EV_JUMP_PAD,			// boing sound at origin, jump sound on player

	EV_JUMP,
	EV_WATER_TOUCH,	// foot touches
	EV_WATER_LEAVE,	// foot leaves
	EV_WATER_UNDER,	// head touches
	EV_WATER_CLEAR,	// head leaves

	EV_ITEM_PICKUP,			// normal item pickups are predictable
	EV_GLOBAL_ITEM_PICKUP,	// powerup / team sounds are broadcast to everyone

	EV_NOAMMO,
	EV_CHANGE_WEAPON,
	EV_FIRE_WEAPON,

	EV_USE_ITEM0,
	EV_USE_ITEM1,
	EV_USE_ITEM2,
	EV_USE_ITEM3,
	EV_USE_ITEM4,
	EV_USE_ITEM5,
	EV_USE_ITEM6,
	EV_USE_ITEM7,
	EV_USE_ITEM8,
	EV_USE_ITEM9,
	EV_USE_ITEM10,
	EV_USE_ITEM11,
	EV_USE_ITEM12,
	EV_USE_ITEM13,
	EV_USE_ITEM14,
	EV_USE_ITEM15,

	EV_ITEM_RESPAWN,
	EV_ITEM_POP,
	EV_PLAYER_TELEPORT_IN,
	EV_PLAYER_TELEPORT_OUT,

	EV_GRENADE_BOUNCE,		// eventParm will be the soundindex

	EV_GENERAL_SOUND,
	EV_GLOBAL_SOUND,		// no attenuation
	EV_GLOBAL_TEAM_SOUND,
	EV_ATD_30SEC_WARNING,	// GT_CTFS: 30 seconds remaining in the round

	EV_BULLET_HIT_FLESH,
	EV_BULLET_HIT_WALL,

	EV_MISSILE_HIT,
	EV_MISSILE_MISS,
	EV_MISSILE_MISS_METAL,
	EV_RAILTRAIL,
	EV_SHOTGUN,
	EV_BULLET,				// otherEntity is the shooter

	EV_PAIN,
	EV_DEATH1,
	EV_DEATH2,
	EV_DEATH3,
	EV_OBITUARY,

	EV_POWERUP_QUAD,
	EV_POWERUP_BATTLESUIT,
	EV_POWERUP_REGEN,

	EV_GIB_PLAYER,			// gib a previously living player
	EV_SCOREPLUM,			// score plum

//#ifdef MISSIONPACK
	EV_PROXIMITY_MINE_STICK,
	EV_PROXIMITY_MINE_TRIGGER,
	EV_KAMIKAZE,			// kamikaze explodes
	EV_OBELISKEXPLODE,		// obelisk explodes
	EV_OBELISKPAIN,			// obelisk is in pain
	EV_INVUL_IMPACT,		// invulnerability sphere impact
	EV_JUICED,				// invulnerability juiced effect
	EV_LIGHTNINGBOLT,		// lightning bolt bounced of invulnerability sphere
//#endif

	EV_DEBUG_LINE,
	EV_STOPLOOPINGSOUND,
	EV_TAUNT,
	EV_TAUNT_YES,
	EV_TAUNT_NO,
	EV_TAUNT_FOLLOWME,
	EV_TAUNT_GETFLAG,
	EV_TAUNT_GUARDBASE,
	EV_TAUNT_PATROL,
	EV_HOLYSHIT,			// Threewave (g_profanity): a flag carrier killed within reach of his base; clientNum the killer, otherEntityNum the carrier
	EV_OVERTIME,			// MODE_QL_ANNOUNCER from here: eventParm the seconds added
	EV_GAMEOVER,			// end of a non-team match, the winner in otherEntityNum
	EV_AWARD,				// eventParm qlaward_t, otherEntityNum the player, modelindex2 the count
	EV_INFECTED,			// Red Rover: otherEntityNum was infected
	EV_NEW_HIGH_SCORE,		// Race: otherEntityNum set a new best time
	EV_POI,					// Quad Hog: otherEntityNum's position for time2 ms
	EV_MAX

} entity_event_t;


typedef enum {
	GTS_RED_CAPTURE,
	GTS_BLUE_CAPTURE,
	GTS_RED_RETURN,
	GTS_BLUE_RETURN,
	GTS_RED_TAKEN,
	GTS_BLUE_TAKEN,
	GTS_REDOBELISK_ATTACKED,
	GTS_BLUEOBELISK_ATTACKED,
	GTS_REDTEAM_SCORED,
	GTS_BLUETEAM_SCORED,
	GTS_REDTEAM_TOOK_LEAD,
	GTS_BLUETEAM_TOOK_LEAD,
	GTS_TEAMS_ARE_TIED,
	GTS_KAMIKAZE,
	// Quake Live's, same numbers (MODE_QL_ANNOUNCER); modelindex2 is the team it is about
	GTS_REDTEAM_WON,
	GTS_BLUETEAM_WON,
	GTS_RED_WINS_ROUND,
	GTS_BLUE_WINS_ROUND,
	GTS_DRAW_ROUND,
	GTS_LAST_STANDING,
	GTS_ROUND_OVER,
	GTS_DOMINATION_POINT_CAPTURE = 23,	// powerups: the point's index
	GTS_SURVIVOR
} global_team_sound_t;

typedef enum {
	QLAWARD_COMBOKILL,
	QLAWARD_RAMPAGE,
	QLAWARD_MIDAIR,
	QLAWARD_REVENGE,
	QLAWARD_PERFORATED,
	QLAWARD_HEADSHOT,
	QLAWARD_ACCURACY,
	QLAWARD_QUADGOD,
	QLAWARD_FIRSTFRAG,
	QLAWARD_PERFECT,
	QLAWARD_NUM_AWARDS
} qlaward_t;

// animations
typedef enum {
	BOTH_DEATH1,
	BOTH_DEAD1,
	BOTH_DEATH2,
	BOTH_DEAD2,
	BOTH_DEATH3,
	BOTH_DEAD3,

	TORSO_GESTURE,

	TORSO_ATTACK,
	TORSO_ATTACK2,

	TORSO_DROP,
	TORSO_RAISE,

	TORSO_STAND,
	TORSO_STAND2,

	LEGS_WALKCR,
	LEGS_WALK,
	LEGS_RUN,
	LEGS_BACK,
	LEGS_SWIM,

	LEGS_JUMP,
	LEGS_LAND,

	LEGS_JUMPB,
	LEGS_LANDB,

	LEGS_IDLE,
	LEGS_IDLECR,

	LEGS_TURN,

	TORSO_GETFLAG,
	TORSO_GUARDBASE,
	TORSO_PATROL,
	TORSO_FOLLOWME,
	TORSO_AFFIRMATIVE,
	TORSO_NEGATIVE,

	MAX_ANIMATIONS,

	LEGS_BACKCR,
	LEGS_BACKWALK,
	FLAG_RUN,
	FLAG_STAND,
	FLAG_STAND2RUN,

	MAX_TOTALANIMATIONS
} animNumber_t;


typedef struct animation_s {
	int		firstFrame;
	int		numFrames;
	int		loopFrames;			// 0 to numFrames
	int		frameLerp;			// msec between frames
	int		initialLerp;		// msec to get to first frame
	int		reversed;			// true if animation is reversed
	int		flipflop;			// true if animation should flipflop back to base
} animation_t;


// flip the togglebit every time an animation
// changes so a restart of the same anim can be detected
#define	ANIM_TOGGLEBIT		128


typedef enum {
	TEAM_FREE,
	TEAM_RED,
	TEAM_BLUE,
	TEAM_SPECTATOR,
        TEAM_4,
        TEAM_5,
        TEAM_6,
        TEAM_7,

        TEAM_NUM_TEAMS
} team_t;

typedef enum {
	TAG_NONE = 0,
	TAG_DONTSPAWN,
} tag_t;

// Time between location updates
#define TEAM_LOCATION_UPDATE_TIME		1000

// How many players on the overlay
#define TEAM_MAXOVERLAY		32

//team task
#ifndef CGAME
/* the bots' "teamtask" values (ai_dmq3.c) */
typedef enum {
	TEAMTASK_NONE,
	TEAMTASK_OFFENSE,
	TEAMTASK_DEFENSE,
	TEAMTASK_PATROL,
	TEAMTASK_FOLLOW,
	TEAMTASK_RETRIEVE,
	TEAMTASK_ESCORT,
	TEAMTASK_CAMP
} teamtask_t;
#else
/* cgame: OSP2-BE team task mark templates (cg_teamtasks*.c). They travel packed and
   scrambled in the same "tt" value; the bots' small values decode as invalid. */
typedef enum
{
	TEAMTASK_NONE,              // 0 LOL?
	TEAMTASK_OFFENSE,           // 1
	TEAMTASK_DEFENCE,           // 2
	TEAMTASK_WATCH,            // 3
	TEAMTASK_PLAYERDEAD,        // 4
	TEAMTASK_YES,               // 5
	TEAMTASK_NO,                // 6
	TEAMTASK_LOCATION,          // 7
	TEAMTASK_TARGET,            // 8
	TEAMTASK_REDARMOR,          // 9
	TEAMTASK_MEGAHEALTH,        // 10
	TEAMTASK_MEDIC,             // 11
	TEAMTASK_FROZEN_ALLY,       // 12
	TEAMTASK_FROZEN_ENEMY,      // 13
	TEAMTASK_HERE_ALIVE,        // 14
	TEAMTASK_HERE_DEAD,         // 15
	TEAMTASK_WARN_ALIVE,        // 16
	TEAMTASK_WARN_DEAD,         // 17
	TEAMTASK_QUADDAMAGE,        // 18
	TEAMTASK_REGENERATION,      // 19
	TEAMTASK_BATTLESUIT,        // 20
	TEAMTASK_HASTE,             // 21
	TEAMTASK_YELLOWARMOR,       // 22
	TEAMTASK_HEALTH,            // 23
	TEAMTASK_HERE_FLAG,         // 24
	TEAMTASK_REDFLAG,           // 25
	TEAMTASK_BLUEFLAG,          // 26
	TEAMTASK_REDFLAG_CARRIER,   // 27
	TEAMTASK_BLUEFLAG_CARRIER,  // 28
	TEAMTASK_THANKS             // 29
	// Free IDs: 30, 31
} teamtask_t;
#endif

// means of death
typedef enum {
	MOD_UNKNOWN,
	MOD_SHOTGUN,
	MOD_GAUNTLET,
	MOD_MACHINEGUN,
	MOD_GRENADE,
	MOD_GRENADE_SPLASH,
	MOD_ROCKET,
	MOD_ROCKET_SPLASH,
	MOD_PLASMA,
	MOD_PLASMA_SPLASH,
	MOD_RAILGUN,
	MOD_LIGHTNING,
	MOD_BFG,
	MOD_BFG_SPLASH,
	MOD_WATER,
	MOD_SLIME,
	MOD_LAVA,
	MOD_CRUSH,
	MOD_TELEFRAG,
	MOD_FALLING,
	MOD_SUICIDE,
	MOD_TARGET_LASER,
	MOD_TRIGGER_HURT,
#ifdef MISSIONPACK
	MOD_KAMIKAZE,
	MOD_JUICED,
#endif
MOD_GRAPPLE,
    MOD_LANDMINE,
    MOD_LANDMINE_SPLASH,
    MOD_TURRET,
    MOD_TURRET_SPLASH,
    MOD_TURRET_EXPLOSION,
    MOD_DISPENSER_EXPLOSION,
	MOD_NAIL,				// NOTQ3L: appended, see weapon_t
	MOD_CHAINGUN,
	MOD_PROXIMITY_MINE,
	MOD_HMG
} meansOfDeath_t;


//---------------------------------------------------------

// gitem_t->type
typedef enum {
	IT_BAD,
	IT_WEAPON,				// EFX: rotate + upscale + minlight
	IT_AMMO,				// EFX: rotate
	IT_ARMOR,				// EFX: rotate + minlight
	IT_HEALTH,				// EFX: static external sphere + rotating internal
	IT_POWERUP,				// instant on, timer based
							// EFX: rotate + external ring that rotates
	IT_HOLDABLE,			// single use, holdable item
							// EFX: rotate + bob
	IT_PERSISTANT_POWERUP,
	IT_TEAM,
	IT_RUNE					// Classic CTF rune, kept until death (STAT_RUNE)
} itemType_t;

#define MAX_ITEM_MODELS 4

typedef struct gitem_s {
	const char	*classname;	// spawning name
	char		*pickup_sound;
	char		*world_model[MAX_ITEM_MODELS];

	char		*icon;
	char		*pickup_name;	// for printing on pickup

	int			quantity;		// for ammo how much, or duration of powerup
	itemType_t  giType;			// IT_* flags

	int			const giTag;

	char		const *precaches;		// string of all models and images this item will use
	char		const *sounds;		// string of all sounds this item will use
	char		*shortPickupName;	// for printing on pickup
	int			lastDrop;
} gitem_t;

// included in both the game dll and the client
extern	gitem_t	bg_itemlist[];
extern	int		bg_numItems;

gitem_t	*BG_FindItem( const char *pickupName );
gitem_t	*BG_FindItemShort( const char *pickupName );
gitem_t	*BG_FindItemForWeapon( weapon_t weapon );
gitem_t	*BG_FindAmmoForWeapon( weapon_t weapon );
gitem_t	*BG_FindArmorForQuantity( int quantity );
gitem_t	*BG_FindHealthForQuantity( int quantity );
gitem_t	*BG_FindItemForPowerup( powerup_t pw );
gitem_t	*BG_FindItemForHoldable( holdable_t pw );
#define	ITEM_INDEX(x) ((x)-bg_itemlist)

qboolean	BG_CanItemBeGrabbed( int gametype, const entityState_t *ent, const playerState_t *ps, qboolean disableArmorCheck );

// Threewave lithium rules (g_lithium in FFA / tourney / TDM): set by qagame
// (G_InitGame) and cgame (server info) so item grabs predict the same
extern int	bg_lithium;
extern int	bg_rtf;		// Return the Flag: CTF with g_rtf
#define BG_LithiumGametype( gt ) ( (gt) <= GT_TEAM )
int			BG_LithiumAmmoCap( int weapon );


// g_dmflags->integer flags
#define	DF_NO_FALLING			8
#define DF_FIXED_FOV			16
#define	DF_NO_FOOTSTEPS			32

// content masks
#define	MASK_ALL				(-1)
#define	MASK_SOLID				(CONTENTS_SOLID)
#define	MASK_PLAYERSOLID		(CONTENTS_SOLID|CONTENTS_PLAYERCLIP|CONTENTS_BODY)
#define	MASK_DEADSOLID			(CONTENTS_SOLID|CONTENTS_PLAYERCLIP)
#define	MASK_WATER				(CONTENTS_WATER|CONTENTS_LAVA|CONTENTS_SLIME)
#define	MASK_OPAQUE				(CONTENTS_SOLID|CONTENTS_SLIME|CONTENTS_LAVA)
#define	MASK_SHOT				(CONTENTS_SOLID|CONTENTS_BODY|CONTENTS_CORPSE)


//
// entityState_t->eType
//
typedef enum {
	ET_GENERAL,
	ET_PLAYER,
	ET_ITEM,
	ET_MISSILE,
	ET_MOVER,
	ET_BEAM,
	ET_PORTAL,
	ET_SPEAKER,
	ET_PUSH_TRIGGER,
	ET_TELEPORT_TRIGGER,
	ET_INVISIBLE,
	ET_GRAPPLE,				// grapple hooked on wall
	ET_TEAM,

	ET_EVENTS				// any of the EV_* events can be added freestanding
							// by setting eType to ET_EVENTS + eventNum
							// this avoids having to set eFlags and eventNum
} entityType_t;

// Domination: a point's entityState_t.frame (g_domination.c)
#define DOM_MAX_POINTS	5
typedef enum {
	DOM_QUIET,
	DOM_DISTRESS,		// being taken
	DOM_CONTESTED
} domStatus_t;

// Race: a race_point's entityState_t.modelindex (g_race.c)
#define RACE_MAX_POINTS	64
typedef enum {
	RACE_START,
	RACE_CHECKPOINT,
	RACE_FINISH
} racePoint_t;

// calculated by modulus.c for appropriate dividers:
#define TMOD_004  4272943
#define TMOD_075  2292106
#define TMOD_1000 5730265
#define TMOD_2000 5730265

void	BG_EvaluateTrajectory( const trajectory_t *tr, int atTime, vec3_t result );
void	BG_EvaluateTrajectoryDelta( const trajectory_t *tr, int atTime, vec3_t result );

void	BG_AddPredictableEventToPlayerstate( int newEvent, int eventParm, playerState_t *ps );

void	BG_TouchJumpPad( playerState_t *ps, entityState_t *jumppad );

void	BG_PlayerStateToEntityState( playerState_t *ps, entityState_t *s, qboolean snap );
void	BG_PlayerStateToEntityStateExtraPolate( playerState_t *ps, entityState_t *s, int time, qboolean snap );

void	BG_QLWeaponInfo( const char *info );	// CS_OSP2BE_QL_WEAPONINFO: the item height, then weapon_reload_* by weapon
extern int	bg_itemHeight;			// g_itemHeight, where the mode has it
qboolean	BG_PlayerTouchesItem( playerState_t *ps, entityState_t *item, int atTime );
qboolean	BG_ProModePlayerTouchesItem( playerState_t *ps, entityState_t *item, int atTime );


#define ARENAS_PER_TIER		4
#define MAX_ARENAS			1024
#define	MAX_ARENAS_TEXT		32768	// Quake Live's arenas.txt is 13 KB

#define MAX_BOTS			1024
#define MAX_BOTS_TEXT		8192


// Kamikaze

// 1st shockwave times
#define KAMI_SHOCKWAVE_STARTTIME		0
#define KAMI_SHOCKWAVEFADE_STARTTIME	1500
#define KAMI_SHOCKWAVE_ENDTIME			2000
// explosion/implosion times
#define KAMI_EXPLODE_STARTTIME			250
#define KAMI_IMPLODE_STARTTIME			2000
#define KAMI_IMPLODE_ENDTIME			2250
// 2nd shockwave times
#define KAMI_SHOCKWAVE2_STARTTIME		2000
#define KAMI_SHOCKWAVE2FADE_STARTTIME	2500
#define KAMI_SHOCKWAVE2_ENDTIME			3000
// radius of the models without scaling
#define KAMI_SHOCKWAVEMODEL_RADIUS		88
#define KAMI_BOOMSPHEREMODEL_RADIUS		72
// maximum radius of the models during the effect
#define KAMI_SHOCKWAVE_MAXRADIUS		1320
#define KAMI_BOOMSPHERE_MAXRADIUS		720
#define KAMI_SHOCKWAVE2_MAXRADIUS		704

// custom functions

int BG_sprintf( char *buf, const char *format, ... );
int ED_vsprintf( char *buffer, const char *fmt, va_list argptr );

char *Q_stristr( const char * str1, const char * str2 );

char *strtok( char *strToken, const char *strDelimit );
char *EncodedString( const char *str );
char *DecodedString( const char *str );

char *BG_StripColor( char *string );

void Q_strcpy( char *dst, const char *src );
char *Q_stradd( char *dst, const char *src );
int Q_sscanf( const char *buffer, const char *fmt, ... );

qboolean replace1( const char match, const char replace, char *str );

qboolean  BigEndian( void );

//#endif // __BG_PUBLIC_H
