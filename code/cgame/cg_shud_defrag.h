/* SPDX-License-Identifier: GPL-2.0-or-later
 *
 * cg_shud_defrag.h - gpl-defrag's side of NOTQ3L's SuperHUD.
 *
 * The SuperHUD (cg_superhud*.c, NOTQ3L's copy of OSP2-BE's) reads parts of NOTQ3L's cgame that
 * gpl-defrag does not have: its text renderer and fonts, its zone memory, game modes, weapons and
 * stats DeFRaG has no use for (freeze tag, clan arena, attack & defend, missionpack), the killcam,
 * the demo player and the stats window. This header maps them onto gpl-defrag's cgame or onto
 * values that never match, so the imported files stay unedited but for a few marked GPL-DEFRAG
 * lines. It is included by cg_superhud_compat.h; the code is in cg_shud_defrag.c.
 */
#ifndef CG_SHUD_DEFRAG_H
#define CG_SHUD_DEFRAG_H

#include "cg_local.h"
#include "../qcommon/qcommon.h"

/* the game modes, teams and means of death DeFRaG lacks are case values that never match */
#pragma GCC diagnostic ignored "-Wswitch"

/* the HUD file loaded when ch_file has none: hud/defrag.cfg, from zz-gpl-defrag.pk3 */
#define SHUD_DEFAULT_HUD "defrag"
#define MODE_GAME_HUD    SHUD_DEFAULT_HUD

#define CG_SHUD_ON (cg_shud.integer && !cgs.shudOff)

void CG_DynamicMemReport(void);
#define OSP_MEMORY_CHECK(TESTPTR) \
if(!TESTPTR){\
    CG_DynamicMemReport();\
    CG_Error( "%s:%d: Couldn't allocate memory\n", __FILE__, __LINE__);\
}

#ifndef Vector4Clear
#define Vector4Clear(a)          ((a)[0]=(a)[1]=(a)[2]=(a)[3]=0)
#endif
#ifndef Vector4Set
#define Vector4Set(v, a, b, c, d) ((v)[0]=(a), (v)[1]=(b), (v)[2]=(c), (v)[3]=(d))
#endif
#ifndef Vector4Subtract
#define Vector4Subtract(a,b,c)   ((c)[0]=(a)[0]-(b)[0],(c)[1]=(a)[1]-(b)[1],(c)[2]=(a)[2]-(b)[2],(c)[3]=(a)[3]-(b)[3])
#endif
#ifndef Vector4MA
#define Vector4MA(v, s, b, o)    ((o)[0]=(v)[0]+(b)[0]*(s),(o)[1]=(v)[1]+(b)[1]*(s),(o)[2]=(v)[2]+(b)[2]*(s),(o)[3]=(v)[3]+(b)[3]*(s))
#endif

/* ---- text: NOTQ3L's flags on gpl-defrag's CG_DrawString (same values for shadow, colour, proportional, h-align) ---- */
#define DS_HLEFT              0
#define DS_HCENTER            DS_CENTER
#define DS_HRIGHT             DS_RIGHT
#define DS_VBOTTOM            0
#define DS_VTOP               0x20
#define DS_VCENTER            0x40
#define DS_MAX_WIDTH_IS_CHARS 0x80

void CG_FontSelect(int index);
int  CG_FontIndexFromName(const char* name);
void CG_OSPDrawStringNew(float x, float y, const char* string, const vec4_t setColor, vec4_t shadowColor,
                         float charWidth, float charHeight, int maxWidth, int flags, vec4_t background, vec4_t border,
                         vec4_t borderColor);
int  CG_OSPDrawStringLenPix(const char* string, float charWidth, int flags, int toWidth);
void CG_OSPDrawFrame(float x, float y, float w, float h, vec4_t borderSize, vec4_t color, qboolean inner);
void CG_OSPDrawFrameAdjusted(float x, float y, float w, float h, vec4_t borderSize, vec4_t color, qboolean inner);
/* gpl-defrag's crosshair, centre print and scoreboard, drawn by CG_SHUDRoutine (cg_draw.c) */
#define CG_OSPDrawCenterString CG_SHUDDrawCenterString
#define CG_DrawCrosshair       CG_SHUDDrawCrosshair
#define CG_DrawIntermission    CG_SHUDDrawScoreboard
void     CG_SHUDDrawCenterString(void);
void     CG_SHUDDrawCrosshair(void);
qboolean CG_SHUDDrawScoreboard(void);

/* ---- game modes, teams, weapons and stats DeFRaG has not: values that never match ---- */
#define GT_FFA GT_RUN
#ifndef MISSIONPACK
#define GT_1FCTF     (GT_MAX_GAME_TYPE + 101)
#define GT_OBELISK   (GT_MAX_GAME_TYPE + 102)
#define GT_HARVESTER (GT_MAX_GAME_TYPE + 103)
#endif
#define GT_CTFS       (GT_MAX_GAME_TYPE + 104)
#define GT_CA         (GT_MAX_GAME_TYPE + 105)
#define GT_FREEZE     (GT_MAX_GAME_TYPE + 106)
#define GT_RACE       (GT_MAX_GAME_TYPE + 107)
#define GT_REDROVER   (GT_MAX_GAME_TYPE + 108)
#define GT_DOMINATION (GT_MAX_GAME_TYPE + 109)
#define GT_PORTAL     (GT_MAX_GAME_TYPE + 110)
#define GT_CCTF       (GT_MAX_GAME_TYPE + 111)
#define GT_IS_TEAM(gt)       ((gt) >= GT_TEAM && (gt) < GT_MAX_GAME_TYPE)
#define GT_IS_ROUND_ELIM(gt) ((void)(gt), 0)

#define TEAM_4 (TEAM_NUM_TEAMS + 101)
#define TEAM_5 (TEAM_NUM_TEAMS + 102)
#define TEAM_6 (TEAM_NUM_TEAMS + 103)
#define TEAM_7 (TEAM_NUM_TEAMS + 104)

/* weapons the obituaries name by their ammo icon: WP_NONE's, which is empty */
#define WP_NAILGUN       WP_NONE
#define WP_PROX_LAUNCHER WP_NONE
#define WP_CHAINGUN      WP_NONE
#define WP_HMG           WP_NONE
#ifndef MISSIONPACK
#define MOD_NAIL           (MOD_GRAPPLE + 1001)
#define MOD_CHAINGUN       (MOD_GRAPPLE + 1002)
#define MOD_PROXIMITY_MINE (MOD_GRAPPLE + 1003)
#endif
#define MOD_HMG                 (MOD_GRAPPLE + 1004)
#define MOD_LANDMINE            (MOD_GRAPPLE + 1005)
#define MOD_LANDMINE_SPLASH     (MOD_GRAPPLE + 1006)
#define MOD_TURRET              (MOD_GRAPPLE + 1007)
#define MOD_TURRET_SPLASH       (MOD_GRAPPLE + 1008)
#define MOD_TURRET_EXPLOSION    (MOD_GRAPPLE + 1009)
#define MOD_DISPENSER_EXPLOSION (MOD_GRAPPLE + 1010)

/* no spawn protection: a powerup slot gpl-defrag never sets */
#define PW_SPAWNPROTECTION PW_NUM_POWERUPS
/* Q3's armour has no type: a stat slot gpl-defrag never sets, so always index 0 (cgs.media.armorIcon[0]) */
#define STAT_ARMOR_TYPE (MAX_STATS - 1)
/* no admin pause */
#define PMF_PAUSED 0

/* ---- the stats window, killcam, demo player, announcer, rewards: not in gpl-defrag ---- */
#define OSP_STATS_DMG_GIVEN 8
#define OSP_STATS_DMG_RCVD  9
extern int statsInfo[24];

#define CG_KILLCAM_REPLAY        2
#define CG_KILLCAM_EYES_ACTIVE() 0
extern int cg_killcamState;
extern int global_viewlistFirstOption;
extern qboolean customLocationsEnabled;

#define DRAW_REWARDS_NOICON  (1 << 1)
#define DRAW_REWARDS_NOSOUND (1 << 3)
#define ANNOUNCER_MAX_LINES  4

int         CG_GameTimeMsec(void);
int         CG_ClockTime(void);
int         CG_ScoreLimit(void);
const char* CG_OwnScoreText(void);
qboolean    CG_IsFollowing(void);
qboolean    CG_IsSpectatorOnScreen(void);
qboolean    CG_IceHud(void);
qboolean    CG_IsPortalHub(void);
qboolean    CG_ToptenShowing(void);
void        CG_BEStatsShowStatsInfo(void);
qboolean    CG_OSPIsGameTypeFreeze(void);
qboolean    CG_OSPIsGameTypeCA(int gametype);
qboolean    CG_OSPIsStatsHidden(qboolean check_gametype, qboolean check_warmup);
float       CG_GetWeaponTempAccuracy(int weapon);
qboolean    CG_CustomLocationsTeamChatCode(const char* str, vec3_t cloc, char** cloc_begin, char** cloc_end);
const char* CG_CustomLocationsGetName(const float* pos);
const char* CG_GetCTFLocation(int loc);
qboolean    CG_DemoPlayer_Following(void);
qboolean    CG_DemoPlayer_ChatHidden(void);
int         CG_DemoPlayer_FollowClient(void);
const char* CG_DemoPlayer_FollowText(void);
qboolean    CG_ATDMatchWarmup(void);
const char* CG_ATDMatchWarmupText(int secondsLeft);
void        CG_DrawATDRoundScores(float x, float y, float fade);
void        CG_AnnouncerPlay(sfxHandle_t sfx);
const char* CG_AnnouncerLine(int age, int* time);

/* the engine's extension calls, by the number trap_GetValue gives (cg_syscalls.c) */
int trap_CG_GetValue_Q3E(int cmd, char* value, int valueSize, const char* key);
int trap_IsRecordingDemo_Q3E(int cmd);

unsigned long Com_GenerateHashValue(const char* fname, const unsigned int size);

/* NOTQ3L's two-argument health colours */
#define CG_ColorForHealth(hcolor, ccolor)                   CG_ColorForHealth(hcolor)
#define CG_GetColorForHealth(health, armor, hcolor, ccolor) CG_GetColorForHealth(health, armor, hcolor)

/* ---- the SuperHUD's cvars (NOTQ3L's names, defaults and flags; cg_shud_defrag.c) ---- */
extern vmCvar_t cg_shud;
extern vmCvar_t cg_shudStyle;
extern vmCvar_t cg_exec_shud;
extern vmCvar_t ch_file;
extern vmCvar_t cg_enableOSPHUD;
extern vmCvar_t cg_healthLow;
extern vmCvar_t cg_healthMid;
extern vmCvar_t cg_healthColorLevels;
extern vmCvar_t cg_spectPOV;
extern vmCvar_t cg_MaxlocationWidth;
extern vmCvar_t ch_FilterLocationsTeamchat;
extern vmCvar_t ch_ColorLocations;
extern vmCvar_t cg_drawCenterMessages;
extern vmCvar_t cg_countdownTimer;
extern vmCvar_t cg_announcerText;
extern vmCvar_t cg_noVoteBeep;
extern vmCvar_t cg_shud_currentWeapons;

void CG_SHUDDefragRegisterCvars(void);
void CG_SHUDDefragUpdateCvars(void);
void CG_SHUDDefragRegisterMedia(void);

#endif
