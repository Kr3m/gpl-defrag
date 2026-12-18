/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of gpl-defrag. gpl-defrag is free software; you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
===========================================================================
*/
// cg_shud_defrag.c -- gpl-defrag's side of NOTQ3L's SuperHUD: its cvars, its text on gpl-defrag's fonts, and the
// parts of NOTQ3L's cgame it reads that DeFRaG has no use for, as "not there" (cg_shud_defrag.h).

#include "cg_local.h"
#include "cg_shud_defrag.h"
#include "cg_superhud_private.h"
#include "cg_superhud.h"

/* ---- cvars: NOTQ3L's names, defaults and flags; ch_file names gpl-defrag's HUD ---- */

vmCvar_t cg_shud;
vmCvar_t cg_shudStyle;
vmCvar_t cg_exec_shud;
vmCvar_t ch_file;
vmCvar_t cg_enableOSPHUD;
vmCvar_t cg_healthLow;
vmCvar_t cg_healthMid;
vmCvar_t cg_healthColorLevels;
vmCvar_t cg_spectPOV;
vmCvar_t cg_MaxlocationWidth;
vmCvar_t ch_FilterLocationsTeamchat;
vmCvar_t ch_ColorLocations;
vmCvar_t cg_drawCenterMessages;
vmCvar_t cg_countdownTimer;
vmCvar_t cg_announcerText;
vmCvar_t cg_noVoteBeep;
vmCvar_t cg_shud_currentWeapons;

typedef struct {
	vmCvar_t   *vmCvar;
	const char *name;
	const char *defaultString;
	int         flags;
	int         modificationCount;
} shudCvar_t;

static shudCvar_t shudCvars[] = {
	{ &cg_shud, "cg_shud", "1", CVAR_ARCHIVE },
	{ &cg_shudStyle, "cg_shudStyle", "1", CVAR_ARCHIVE },
	{ &cg_exec_shud, "cg_exec_shud", "0", CVAR_ARCHIVE },
	{ &ch_file, "ch_file", SHUD_DEFAULT_HUD, CVAR_ARCHIVE },
	{ &cg_enableOSPHUD, "cg_enableOSPHUD", "1", CVAR_ARCHIVE },
	{ &cg_healthLow, "cg_healthLow", "100", CVAR_ARCHIVE },
	{ &cg_healthMid, "cg_healthMid", "200", CVAR_ARCHIVE },
	{ &cg_healthColorLevels, "cg_healthColorLevels", "1", CVAR_ARCHIVE },
	{ &cg_spectPOV, "cg_spectPOV", "0", CVAR_ARCHIVE },
	{ &cg_MaxlocationWidth, "cg_MaxlocationWidth", "16", CVAR_ARCHIVE },
	{ &ch_FilterLocationsTeamchat, "ch_FilterLocationsTeamchat", "0", CVAR_ARCHIVE },
	{ &ch_ColorLocations, "ch_ColorLocations", "1", CVAR_ARCHIVE },
	{ &cg_drawCenterMessages, "cg_drawCenterMessages", "1", CVAR_ARCHIVE },
	{ &cg_countdownTimer, "cg_countdownTimer", "0", CVAR_ARCHIVE },
	{ &cg_announcerText, "cg_announcerText", "0", CVAR_ARCHIVE },
	{ &cg_noVoteBeep, "cg_noVoteBeep", "0", CVAR_ARCHIVE },
	{ &cg_shud_currentWeapons, "cg_shud_currentWeapons", "254", CVAR_ARCHIVE },
};

void CG_SHUDDefragRegisterCvars( void ) {
	int i;

	for ( i = 0; i < ARRAY_LEN( shudCvars ); i++ ) {
		trap_Cvar_Register( shudCvars[i].vmCvar, shudCvars[i].name, shudCvars[i].defaultString, shudCvars[i].flags );
		shudCvars[i].modificationCount = shudCvars[i].vmCvar->modificationCount;
	}
}

/* as NOTQ3L's change callbacks: turning the SuperHUD on, or another file or style, loads the HUD again */
void CG_SHUDDefragUpdateCvars( void ) {
	qboolean reload = qfalse, silent = qfalse;
	int i;

	for ( i = 0; i < ARRAY_LEN( shudCvars ); i++ ) {
		shudCvar_t *c = &shudCvars[i];

		trap_Cvar_Update( c->vmCvar );
		if ( c->modificationCount == c->vmCvar->modificationCount ) {
			continue;
		}
		c->modificationCount = c->vmCvar->modificationCount;
		if ( c->vmCvar == &cg_shudStyle ) {
			if ( cg_shudStyle.integer < 1 || cg_shudStyle.integer > 4 ) {
				trap_Cvar_Set( "cg_shudStyle", "1" );
				continue;
			}
			if ( cg_shud.integer && ch_file.string[0] ) {
				reload = qtrue;
				silent = qtrue;
			}
		} else if ( c->vmCvar == &cg_shud || c->vmCvar == &ch_file ) {
			if ( cg_shud.integer && ch_file.string[0] ) {
				reload = qtrue;
			}
		}
	}
	if ( reload ) {
		CG_SHUDLoadConfig( silent );
	}
}

/* ---- media: the powerup icons from the items, the rest empty (DeFRaG has no such pictures) ---- */

void CG_SHUDDefragRegisterMedia( void ) {
	cgs.media.quadDamageIcon = trap_R_RegisterShaderNoMip( "icons/quad" );
	cgs.media.battleSuitIcon = trap_R_RegisterShaderNoMip( "icons/envirosuit" );
	cgs.media.hasteIcon = trap_R_RegisterShaderNoMip( "icons/haste" );
	cgs.media.invisIcon = trap_R_RegisterShaderNoMip( "icons/invis" );
	cgs.media.regenIcon = trap_R_RegisterShaderNoMip( "icons/regen" );
	cgs.media.flightIcon = trap_R_RegisterShaderNoMip( "icons/flight" );
	cgs.media.obituariesSkull = trap_R_RegisterShaderNoMip( "gfx/2d/skull" );
}

/* ---- text: the SuperHUD's font numbers and flags on gpl-defrag's CG_DrawString ---- */

static int shudFont;	// 0 bigchars, 1 numbers (CG_LoadFonts)

void CG_FontSelect( int index ) {
	shudFont = ( index == 1 ) ? 1 : 0;
}

int CG_FontIndexFromName( const char *name ) {
	return ( name && !Q_stricmp( name, "numbers" ) ) ? 1 : 0;
}

static int CG_SHUDMaxChars( float charWidth, int maxWidth, int flags ) {
	if ( maxWidth <= 0 ) {
		return 0;
	}
	if ( flags & DS_MAX_WIDTH_IS_CHARS ) {
		return maxWidth;
	}
	return charWidth > 0.0f ? (int)( maxWidth / charWidth ) : 0;
}

int CG_OSPDrawStringLenPix( const char *string, float charWidth, int flags, int toWidth ) {
	float w;

	if ( !string || charWidth <= 0.0f ) {
		return 0;
	}
	CG_SelectFont( shudFont );
	w = CG_DrawStringWidth( string, charWidth, CG_SHUDMaxChars( charWidth, toWidth, 0 ), flags );
	CG_SelectFont( 0 );
	return (int)w;
}

void CG_OSPDrawStringNew( float x, float y, const char *string, const vec4_t setColor, vec4_t shadowColor,
                          float charWidth, float charHeight, int maxWidth, int flags, vec4_t background, vec4_t border,
                          vec4_t borderColor ) {
	int   maxChars;
	float w;

	(void)shadowColor;	// gpl-defrag's shadow is black at half the text's alpha
	if ( !string || !setColor || charWidth <= 0.0f || charHeight <= 0.0f ) {
		return;
	}
	CG_SelectFont( shudFont );
	maxChars = CG_SHUDMaxChars( charWidth, maxWidth, flags );
	w = CG_DrawStringWidth( string, charWidth, maxChars, flags );

	if ( flags & DS_HCENTER ) {
		x -= 0.5f * w;
	} else if ( flags & DS_HRIGHT ) {
		x -= w;
	}
	if ( flags & DS_VCENTER ) {
		y -= charHeight / 2;
	} else if ( flags & DS_VTOP ) {
		y -= charHeight;
	}
	if ( background ) {
		CG_FillRect( x, y, w, charHeight, background );
	}
	if ( border && borderColor ) {
		CG_OSPDrawFrameAdjusted( x, y, w, charHeight, border, borderColor, qfalse );
	}
	CG_DrawString( x, y, string, setColor, charWidth, charHeight, maxChars,
	               flags & ( DS_SHADOW | DS_FORCE_COLOR | DS_PROPORTIONAL ) );
	trap_R_SetColor( NULL );
	CG_SelectFont( 0 );
}

/* a frame of borderSize (left, top, right, bottom) screen pixels, inside or around the rect */
static void CG_SHUDDrawFrame( float x, float y, float w, float h, const float *b, const float *color, qboolean inner ) {
	if ( !b || !color || ( b[0] <= 0.0f && b[1] <= 0.0f && b[2] <= 0.0f && b[3] <= 0.0f ) ) {
		return;
	}
	trap_R_SetColor( color );
	if ( inner ) {
		if ( b[0] > 0.0f )
			trap_R_DrawStretchPic( x, y + b[1], b[0], h - b[1] - b[3], 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[1] > 0.0f )
			trap_R_DrawStretchPic( x, y, w, b[1], 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[2] > 0.0f )
			trap_R_DrawStretchPic( x + w - b[2], y + b[1], b[2], h - b[1] - b[3], 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[3] > 0.0f )
			trap_R_DrawStretchPic( x, y + h - b[3], w, b[3], 0, 0, 0, 0, cgs.media.whiteShader );
	} else {
		if ( b[0] > 0.0f )
			trap_R_DrawStretchPic( x - b[0], y, b[0], h, 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[1] > 0.0f )
			trap_R_DrawStretchPic( x - b[0], y - b[1], w + b[0] + b[2], b[1], 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[2] > 0.0f )
			trap_R_DrawStretchPic( x + w, y, b[2], h, 0, 0, 0, 0, cgs.media.whiteShader );
		if ( b[3] > 0.0f )
			trap_R_DrawStretchPic( x - b[0], y + h, w + b[0] + b[2], b[3], 0, 0, 0, 0, cgs.media.whiteShader );
	}
	trap_R_SetColor( NULL );
}

void CG_OSPDrawFrame( float x, float y, float w, float h, vec4_t borderSize, vec4_t color, qboolean inner ) {
	CG_SHUDDrawFrame( x, y, w, h, borderSize, color, inner );
}

void CG_OSPDrawFrameAdjusted( float x, float y, float w, float h, vec4_t borderSize, vec4_t color, qboolean inner ) {
	CG_AdjustFrom640( &x, &y, &w, &h );
	CG_SHUDDrawFrame( x, y, w, h, borderSize, color, inner );
}

/* ---- time and who is on screen ---- */

/* the game clock: time since the level started, or left of the timelimit with cg_countdownTimer */
int CG_GameTimeMsec( void ) {
	int msec = cg.time - cgs.levelStartTime;

	if ( msec < 0 ) {
		msec = 0;
	}
	if ( cg_countdownTimer.integer && cgs.timelimit > 0 && !cg.warmup ) {
		msec = cgs.timelimit * 60 * 1000 - msec;
		if ( msec < 0 ) {
			msec = 0;
		}
	}
	return msec;
}

int CG_ClockTime( void ) {
	return CG_GameTimeMsec();
}

int CG_ScoreLimit( void ) {
	return cgs.gametype >= GT_CTF ? cgs.capturelimit : cgs.fraglimit;
}

const char *CG_OwnScoreText( void ) {
	static char text[16];

	if ( !cg.snap ) {
		return "";
	}
	Com_sprintf( text, sizeof( text ), "%i", cg.snap->ps.persistant[PERS_SCORE] );
	return text;
}

qboolean CG_IsFollowing( void ) {
	return ( cg.snap && ( cg.snap->ps.pm_flags & PMF_FOLLOW ) ) ? qtrue : qfalse;
}

/* a spectator without anyone to follow: the free camera */
qboolean CG_IsSpectatorOnScreen( void ) {
	return ( cg.snap && cg.snap->ps.persistant[PERS_TEAM] == TEAM_SPECTATOR && !CG_IsFollowing() ) ? qtrue : qfalse;
}

/* ---- NOTQ3L's features gpl-defrag does not have: never on ---- */

int      statsInfo[24];
int      cg_killcamState;
int      global_viewlistFirstOption;
qboolean customLocationsEnabled;

void CG_DynamicMemReport( void ) {
	zone_stats_t stats;

	Z_Stats( &stats );
	CG_Printf( "SuperHUD memory: %i bytes in %i blocks, %i bytes free\n", stats.zoneBytes, stats.zoneBlocks,
	           stats.freeBytes );
}

qboolean CG_IceHud( void ) { return qfalse; }
qboolean CG_IsPortalHub( void ) { return qfalse; }
qboolean CG_ToptenShowing( void ) { return qfalse; }
void CG_BEStatsShowStatsInfo( void ) { }
qboolean CG_OSPIsGameTypeFreeze( void ) { return qfalse; }
qboolean CG_OSPIsGameTypeCA( int gametype ) { (void)gametype; return qfalse; }
qboolean CG_OSPIsStatsHidden( qboolean check_gametype, qboolean check_warmup ) {
	(void)check_gametype;
	(void)check_warmup;
	return qtrue;
}
float CG_GetWeaponTempAccuracy( int weapon ) { (void)weapon; return 0.0f; }

qboolean CG_CustomLocationsTeamChatCode( const char *str, vec3_t cloc, char **cloc_begin, char **cloc_end ) {
	(void)str;
	(void)cloc;
	(void)cloc_begin;
	(void)cloc_end;
	return qfalse;
}
const char *CG_CustomLocationsGetName( const float *pos ) { (void)pos; return ""; }
const char *CG_GetCTFLocation( int loc ) { (void)loc; return ""; }

qboolean CG_DemoPlayer_Following( void ) { return qfalse; }
qboolean CG_DemoPlayer_ChatHidden( void ) { return qfalse; }
int CG_DemoPlayer_FollowClient( void ) { return -1; }
const char *CG_DemoPlayer_FollowText( void ) { return ""; }
const char *CG_KillcamFollowText( void ) { return ""; }

qboolean CG_ATDMatchWarmup( void ) { return qfalse; }
const char *CG_ATDMatchWarmupText( int secondsLeft ) { (void)secondsLeft; return ""; }
void CG_DrawATDRoundScores( float x, float y, float fade ) { (void)x; (void)y; (void)fade; }

void CG_AnnouncerPlay( sfxHandle_t sfx ) {
	if ( sfx ) {
		trap_S_StartLocalSound( sfx, CHAN_ANNOUNCER );
	}
}
const char *CG_AnnouncerLine( int age, int *time ) {
	(void)age;
	if ( time ) {
		*time = 0;
	}
	return NULL;
}

/* the IceHud and team score bar elements are NOTQ3L's own (freeze tag, team panels) */
void *CG_SHUDElementIceHudCreate( const superhudConfig_t *config ) { (void)config; return NULL; }
void CG_SHUDElementIceHudRoutine( void *context ) { (void)context; }
void CG_SHUDElementIceHudDestroy( void *context ) { (void)context; }
void *CG_SHUDElementTeamScoreBarCreate( const superhudConfig_t *config ) { (void)config; return NULL; }
void CG_SHUDElementTeamScoreBarRoutine( void *context ) { (void)context; }
void CG_SHUDElementTeamScoreBarDestroy( void *context ) { (void)context; }

/* Quake3e's file-name hash (engine q_shared.c), for the SuperHUD's tables */
unsigned long Com_GenerateHashValue( const char *fname, const unsigned int size ) {
	const byte *s;
	unsigned long hash;
	int c;

	s = (const byte *)fname;
	hash = 0;

	while ( (c = *s++) != '\0' ) {
		if ( c == '\\' )
			c = '/';
		hash = hash * 101 + locase[ c ];
	}

	hash = (hash ^ (hash >> 10) ^ (hash >> 20));
	hash &= (size-1);

	return hash;
}

/* ---- console commands ---- */

void CG_SHUDReload_f( void ) {
	CG_SHUDLoadConfig( qfalse );
}

void CG_SHUDChatDown_f( void ) {
	cgs.osp.shud.forceChat = qtrue;
}

void CG_SHUDChatUp_f( void ) {
	cgs.osp.shud.forceChat = qfalse;
}

/* +shudkey1..8: the keys a HUD's elements can show while held */
#define SHUD_KEY_COMMANDS( n ) \
	void CG_SHUDKey##n##Down_f( void ) { cgs.osp.shud.key[n - 1] = qtrue; } \
	void CG_SHUDKey##n##Up_f( void ) { cgs.osp.shud.key[n - 1] = qfalse; }
SHUD_KEY_COMMANDS( 1 )
SHUD_KEY_COMMANDS( 2 )
SHUD_KEY_COMMANDS( 3 )
SHUD_KEY_COMMANDS( 4 )
SHUD_KEY_COMMANDS( 5 )
SHUD_KEY_COMMANDS( 6 )
SHUD_KEY_COMMANDS( 7 )
SHUD_KEY_COMMANDS( 8 )
