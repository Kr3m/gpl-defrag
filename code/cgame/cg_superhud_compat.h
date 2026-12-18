/* SPDX-License-Identifier: GPL-2.0
 *
 * cg_superhud_compat.h - NOT3W side of the OSP2-BE SuperHUD.
 *
 * The SuperHUD (cg_superhud*.c) is OSP2-BE's (be v1.11, code/cgame/superhud), copied with flat
 * NOT3W file names. It leans on parts of the OSP2-BE cgame that NOT3W does not have (team tasks,
 * spectator item timers, dyed items, the BE chat window, the demo player, per-client health
 * trails, the new text renderer). This header maps them onto what NOT3W has, or onto "not
 * there", so the SuperHUD sources stay close to upstream and a later sync stays a copy plus
 * the few marked NOT3W edits. Implementations: cg_superhud_compat.c.
 *
 * OSP2-BE is GPL; its SuperHUD is by the OSP2 / OSP2-BE authors.
 */
#ifndef CG_SUPERHUD_COMPAT_H
#define CG_SUPERHUD_COMPAT_H

#include "cg_local.h"
#include "cg_shud_defrag.h" /* GPL-DEFRAG: gpl-defrag's side of the SuperHUD */

/* ---- text: NOT3W's renderer has no inline team colors, emoji or plain-number fast path ---- */
#ifndef DS_CTE_COLOR
#define DS_CTE_COLOR 0
#endif
#ifndef DS_EMOJI
#define DS_EMOJI 0
#endif
#ifndef DS_PLAIN
#define DS_PLAIN 0
#endif
#define CG_OSPLoadEmoji()
#define CG_FontIndexFromString(name) CG_FontIndexFromName(name)

char* CG_FormatInt(char* buf, int buflen, int val);
#define CG_TEXT_IS_PLAIN_INT(fmt) \
	((fmt) && (fmt)[0] == '%' && ((fmt)[1] == 'i' || (fmt)[1] == 'd') && (fmt)[2] == '\0')

void  CG_OSPDrawStringCached(int* slot, float x, float y, const char* string, const vec4_t setColor,
                             vec4_t shadowColor, float charWidth, float charHeight, int maxWidth, int flags,
                             int fontIndex, vec4_t background, vec4_t border, vec4_t borderColor);
void  CG_SHUDDrawStringFont(float x, float y, const char* string, const vec4_t setColor, vec4_t shadowColor,
                            float charWidth, float charHeight, int maxWidth, int flags, int fontIndex,
                            vec4_t background, vec4_t border, vec4_t borderColor);
float CG_OSPDrawStringNewTextWidth(const char* string, float charWidth, float charHeight, int flags, int fontIndex);
void  CG_DrawLagometerGraphsInRect(float ax, float ay, float aw, float ah);
const char* CG_CenterWrapLine(const char* text, int wrapChars, char* buf, int bufSize);

/* ---- names, locations, time ---- */
#ifndef MAX_CLIENTNAME
#define MAX_CLIENTNAME 64
#endif
#define CG_ConfigStringName(info) Info_ValueForKey((info), "n")
#define CG_LocationName(id) CG_ConfigString(CS_LOCATIONS + (id))
int      CG_GetRemainingGameTimeMsec(qboolean forItemPickup);
qboolean CG_IsRecordingDemo(void);

/* ---- who is who ---- */
#define CG_IS_LOCAL_CLIENT_SPECTATOR() (GT_IS_ROUND_ELIM(cgs.gametype) ? (cgs.clientinfo[cg.clientNum].rt == TEAM_SPECTATOR) : (cgs.clientinfo[cg.clientNum].team == TEAM_SPECTATOR))
int      CG_SHUDViewedTeam(void);
qboolean CG_CrosshairTargetIsTeamAlly(const clientInfo_t* ci);
qboolean CG_CrosshairTeamHealthAllowed(void);
int      CG_SHUDTeamPlayerCount(int team);

/* ---- health and armor ---- */
#ifndef ARMOR_YELLOW
#define ARMOR_YELLOW 1  /* STAT_ARMOR_TYPE values (OSP2-BE) */
#define ARMOR_RED    2
#endif
int    CG_GetTotalHitPoints(int health, int armor);
int    CG_LowAmmoThresholdFor(int weapon);
float* CG_SHUDHealthColorLocal(void);
float* CG_SHUDHealthColorForClient(int clientNum);
void   CG_ColorWhitenSmart(vec3_t rgb, float* alpha, float strength);
void   CG_DrawHealthBar(float x, float y, float width, float height, int health, int armor, float alpha, int fontIndex,
                        qboolean useCvarTextStyle, vec4_t* barColorSrc, qboolean teamOverlayHealthBar);
/* no per-client health trail, damage blink or health band in NOT3W: they stay empty */
#define CG_HEALTH_BLINK_MSEC       400
#define CG_HEALTH_BLINK_PHASE_MSEC 133
#define CG_HEALTH_BAND_FULL        0
#define CG_HEALTH_BAND_LOW         2
#define HEALTH_TRAIL_HEALTH        0
#define HEALTH_TRAIL_ARMOR         1
#define cg_healthTrailColor        colorRed
#define CG_HealthTrail(clientNum, kind, value) ((float)(value))
#define CG_HealthColorFromAllyBand(band, out) Vector4Copy(colorWhite, (out))
#define CG_DrawHealthBarEx(x, y, w, h, hp, ap, alpha, font, useCvar, src, overlay, trailClient) \
	CG_DrawHealthBar((x), (y), (w), (h), (hp), (ap), (alpha), (font), (useCvar), (src), (overlay))
extern int      shudHealthBlinkUntil[MAX_CLIENTS];
extern qboolean shudAllyHealthBlinkMidLow[MAX_CLIENTS];
extern int      shudAllyHealthBand[MAX_CLIENTS];
qhandle_t CG_SHUDDeadIcon(void);
qhandle_t CG_SHUDFrozenIcon(void);
#define CG_SHUD_DEAD_ICON   CG_SHUDDeadIcon()
#define CG_SHUD_FROZEN_ICON CG_SHUDFrozenIcon()

/* ---- OSP2-BE features NOT3W does not have: always off ---- */
extern vmCvar_t shudCompatOff;          /* .integer 0 */
extern vmCvar_t shudCompatOn;           /* .integer 1 */
#define cg_oldMedals     shudCompatOn   /* no animated medal sheets */
#define cg_teamHealthBar shudCompatOff
#define cg_myTeam        shudCompatOff
#define cg_printui       shudCompatOff

#define CG_BEChat_IsEnterChat() ((trap_Key_GetCatcher() & KEYCATCH_MESSAGE) ? qtrue : qfalse)
#define CG_BEChat_IsShowChat()  qfalse
#define CG_HIDE_ALLY_BATTLESUIT_UI(ci) qfalse
#define CG_DyeFlagResolveInverseIcon(itemNum, icon) (icon)
#define CG_OldFlagIcons()          qtrue
#define CG_GetDyeFlagTintVec4(team, tint) qfalse
#define CG_ItemDyeFlagInverseHudPath(item) qfalse
#define CG_ModulateVec4ForCustomItemDyeIcon(itemNum, col)
#define CG_ModulateVec4ForCustomItemDyeIconForClient(itemNum, clientNum, col)
#define CG_MedalResolveFrame(shader, start, duration, outShader, outTc) \
	((void)(start), (void)(duration), *(outShader) = (shader), Vector4Set((outTc), 0.0f, 0.0f, 1.0f, 1.0f))
#define CG_TrySendStatsRequest()   trap_SendClientCommand("getstatsinfo")
#define CG_SHUD_NO_TEAMTASK        (-1)
/* round warmup of q3msk / ruthless freeze servers (roundwarmup_* elements): never here */
#define CG_SHUD_ROUND_START_STATE  0
#define CG_SHUD_Q3MSK_ROUND_WARMUP qfalse

const char* CG_KillcamFollowText(void);   /* cg_killcam.c */

#endif
