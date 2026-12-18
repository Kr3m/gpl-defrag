/* SPDX-License-Identifier: GPL-2.0
 *
 * cg_superhud_compat.c - what the OSP2-BE SuperHUD needs from the OSP2-BE cgame, done with what
 * NOT3W has. See cg_superhud_compat.h. Several helpers are copied from OSP2-BE (GPL-2.0,
 * code/cgame/cg_drawtools.c, cg_be_util.c, cg_playerstate.c, cg_draw.c, cg_main.c; be v1.11).
 */

#include "cg_local.h"
#include "cg_superhud_compat.h"

vmCvar_t shudCompatOff = { 0, 0, 0.0f, 0, "0" };
vmCvar_t shudCompatOn = { 0, 0, 1.0f, 1, "1" };

/* Same text as "%i" without vsnprintf, which is slow in the VM. Returns buf. (OSP2-BE) */
char* CG_FormatInt(char* buf, int buflen, int val)
{
	char digits[16];
	unsigned int v;
	int n;
	int i;

	v = val < 0 ? 0u - (unsigned int)val : (unsigned int)val;
	n = 0;
	do
	{
		digits[n++] = (char)('0' + v % 10u);
		v /= 10u;
	}
	while (v);

	i = 0;
	if (val < 0 && i < buflen - 1)
	{
		buf[i++] = '-';
	}
	while (n > 0 && i < buflen - 1)
	{
		buf[i++] = digits[--n];
	}
	buf[i] = '\0';
	return buf;
}

static qboolean CG_WrapIsHex(char c)
{
	return ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) ? qtrue : qfalse;
}

/*
Copies one line of text into buf, at most wrapChars visible characters; color codes are
zero-width. Word-wraps at the last space. Returns the start of the next line. (OSP2-BE)
*/
const char* CG_CenterWrapLine(const char* text, int wrapChars, char* buf, int bufSize)
{
	int vis = 0;
	int bi = 0;
	int spaceBi = -1;
	const char* afterSpace = NULL;
	const char* s = text;

	while (*s && *s != '\n')
	{
		int len;

		if (*s == '^' && s[1])
		{
			if ((s[1] == 'x' || s[1] == 'X') &&
			        CG_WrapIsHex(s[2]) && CG_WrapIsHex(s[3]) && CG_WrapIsHex(s[4]) &&
			        CG_WrapIsHex(s[5]) && CG_WrapIsHex(s[6]) && CG_WrapIsHex(s[7]))
			{
				len = 8;
			}
			else
			{
				len = 2;
			}
		}
		else
		{
			if (vis >= wrapChars)
			{
				break;
			}
			len = 1;
		}

		if (bi + len >= bufSize)
		{
			break;
		}

		if (len == 1 && *s == ' ')
		{
			spaceBi = bi;
			afterSpace = s + 1;
		}

		memcpy(buf + bi, s, len);
		bi += len;
		s += len;
		if (len == 1)
		{
			vis++;
		}
	}

	if (vis >= wrapChars && *s && *s != '\n' && spaceBi > 0)
	{
		/* word wrap: end the line at the last space, resume right after it */
		bi = spaceBi;
		s = afterSpace;
	}
	else if (*s == '\n')
	{
		s++;
	}

	if (s == text && *s && *s != '\n')
	{
		/* safety: never return without making progress */
		s += s[1] ? 2 : 1;
	}

	buf[bi] = '\0';
	return s;
}

/* Health plus the part of the armor that protects it (OSP2-BE) */
int CG_GetTotalHitPoints(int health, int armor)
{
	int count;
	int max;

	if (health <= 0)
		return 0;

	count = armor;
	max = health * ARMOR_PROTECTION / (1.0 - ARMOR_PROTECTION);
	if (max < count)
		count = max;
	return health + count;
}

int CG_LowAmmoThresholdFor(int weapon) {
	static int lowAmmoThresholds[WP_NUM_WEAPONS] =
	{
		/* WP_NONE */            0,
		/* WP_GAUNTLET */        0,
		/* WP_MACHINEGUN */      30,
		/* WP_SHOTGUN */         5,
		/* WP_GRENADE_LAUNCHER */5,
		/* WP_ROCKET_LAUNCHER */ 5,
		/* WP_LIGHTNING */       30,
		/* WP_RAILGUN */         5,
		/* WP_PLASMAGUN */       30,
		/* WP_BFG */             5,
		/* WP_GRAPPLING_HOOK */  0
	};

	return lowAmmoThresholds[weapon];
}

void CG_ColorWhitenSmart(vec3_t rgb, float* alpha, float strength)
{
	float luminance;
	float factor;
	float absStrength;
	qboolean isDarkening;

	if (strength == 0.0f)
	{
		return;
	}

	/* determine direction and absolute value */
	isDarkening = (strength < 0.0f);
	absStrength = (strength < 0.0f) ? -strength : strength;

	/* perceptual luminance */
	luminance = rgb[0] * 0.299f +
	            rgb[1] * 0.587f +
	            rgb[2] * 0.114f;

	if (isDarkening)
	{
		/* lighter color — stronger darkening */
		factor = absStrength * luminance;
	}
	else
	{
		/* darker color — stronger lightening */
		factor = absStrength * (1.0f - luminance);
	}

	if (isDarkening)
	{
		if (factor <= 0.0f)
		{
			return;
		}
		if (factor > 1.0f)
		{
			factor = 1.0f;
		}
		/* move color toward black */
		rgb[0] -= rgb[0] * factor;
		rgb[1] -= rgb[1] * factor;
		rgb[2] -= rgb[2] * factor;
	}
	else
	{
		/* for lightening use absStrength directly with linear interpolation toward white */
		/* ensures all components move toward 1.0 proportional to strength */
		if (absStrength > 1.0f)
		{
			absStrength = 1.0f;
		}
		rgb[0] = rgb[0] * (1.0f - absStrength) + 1.0f * absStrength;
		rgb[1] = rgb[1] * (1.0f - absStrength) + 1.0f * absStrength;
		rgb[2] = rgb[2] * (1.0f - absStrength) + 1.0f * absStrength;
	}

	/* optionally adjust alpha for HUD */
	if (alpha)
	{
		if (isDarkening)
		{
			/* reduce alpha when darkening */
			*alpha -= *alpha * factor * 0.5f;
			if (*alpha < 0.0f)
			{
				*alpha = 0.0f;
			}
		}
		else
		{
			/* increase alpha when lightening */
			*alpha += (1.0f - *alpha) * factor * 0.5f;
			if (*alpha > 1.0f)
			{
				*alpha = 1.0f;
			}
		}
	}
}

/* ---- text ---- */

/* NOT3W draws text with the selected font: select it, then draw */
void CG_SHUDDrawStringFont(float x, float y, const char* string, const vec4_t setColor, vec4_t shadowColor,
                           float charWidth, float charHeight, int maxWidth, int flags, int fontIndex,
                           vec4_t background, vec4_t border, vec4_t borderColor)
{
	CG_FontSelect(fontIndex);
	CG_OSPDrawStringNew(x, y, string, setColor, shadowColor, charWidth, charHeight, maxWidth, flags,
	                    background, border, borderColor);
}

/* OSP2-BE keeps the laid-out text of a slot between frames; NOT3W lays it out every frame */
void CG_OSPDrawStringCached(int* slot, float x, float y, const char* string, const vec4_t setColor,
                            vec4_t shadowColor, float charWidth, float charHeight, int maxWidth, int flags,
                            int fontIndex, vec4_t background, vec4_t border, vec4_t borderColor)
{
	(void)slot;
	CG_SHUDDrawStringFont(x, y, string, setColor, shadowColor, charWidth, charHeight, maxWidth, flags, fontIndex,
	                      background, border, borderColor);
}

float CG_OSPDrawStringNewTextWidth(const char* string, float charWidth, float charHeight, int flags, int fontIndex)
{
	(void)charHeight;
	CG_FontSelect(fontIndex);
	return (float)CG_OSPDrawStringLenPix(string, charWidth, flags, 0);
}

/* ---- time ---- */

/* The game clock (CG_GameTimeMsec, which owns cg_countdownTimer); for an item pickup, the time it happened */
int CG_GetRemainingGameTimeMsec(qboolean forItemPickup)
{
	int msec;

	if (!forItemPickup)
	{
		return CG_GameTimeMsec();
	}
	msec = cg.itemPickupTime - cgs.levelStartTime;
	if (cgs.timelimit > 0 && !cg.warmup)
	{
		msec = cgs.timelimit * 60 * 1000 - msec;
		if (msec < 0)
		{
			msec = 0;
		}
	}
	return msec;
}

/* Quake3e tells through trap_GetValue("trap_IsRecordingDemo"); other engines: never (OSP2-BE) */
typedef qboolean(shudIsRecordingDemo_t)(void);
typedef qboolean(shudGetValue_t)(char* value, int valueSize, const char* key);

qboolean CG_IsRecordingDemo(void)
{
	static int funcId = 0;
	char       value[MAX_CVAR_VALUE_STRING];

	if (!funcId)
	{
		funcId = -1;
		trap_Cvar_VariableStringBuffer("//trap_GetValue", value, sizeof(value));
		if (value[0] && trap_CG_GetValue_Q3E(atoi(value), value, sizeof(value), "trap_IsRecordingDemo"))
		{
			funcId = atoi(value);
		}
	}
	return funcId == -1 ? qfalse : (qboolean)trap_IsRecordingDemo_Q3E(funcId);
}

/* ---- who is who ---- */

/* The team of the player on screen (ourselves, or whom we follow); TEAM_FREE outside team games */
int CG_SHUDViewedTeam(void)
{
	int team;

	if (!cg.snap || !GT_IS_TEAM(cgs.gametype))
	{
		return TEAM_FREE;
	}
	team = cg.snap->ps.persistant[PERS_TEAM];
	return (team == TEAM_RED || team == TEAM_BLUE) ? team : TEAM_FREE;
}

qboolean CG_CrosshairTargetIsTeamAlly(const clientInfo_t* ci)
{
	int viewTeam;

	if (!ci || !cg.snap)
	{
		return qfalse;
	}
	if (ci->team != TEAM_RED && ci->team != TEAM_BLUE)
	{
		return qfalse;
	}
	viewTeam = CG_SHUDViewedTeam();
	return (qboolean)(viewTeam != TEAM_FREE && ci->team == viewTeam);
}

/* A teammate's health under the crosshair; following someone, only for spectators (OSP2-BE) */
qboolean CG_CrosshairTeamHealthAllowed(void)
{
	if (!cg.snap)
	{
		return qfalse;
	}
	if (!(cg.snap->ps.pm_flags & PMF_FOLLOW))
	{
		return qtrue;
	}
	return CG_IS_LOCAL_CLIENT_SPECTATOR();
}

int CG_SHUDTeamPlayerCount(int team)
{
	int i;
	int count = 0;

	for (i = 0; i < cgs.maxclients && i < MAX_CLIENTS; i++)
	{
		if (cgs.clientinfo[i].infoValid && cgs.clientinfo[i].team == team)
		{
			count++;
		}
	}
	return count;
}

/* ---- health ---- */

int      shudHealthBlinkUntil[MAX_CLIENTS];
qboolean shudAllyHealthBlinkMidLow[MAX_CLIENTS];
int      shudAllyHealthBand[MAX_CLIENTS];

/* team overlay status icons, registered the first time they are drawn */
qhandle_t CG_SHUDDeadIcon(void)
{
	static qhandle_t icon = -1;

	if (icon == -1)
	{
		icon = trap_R_RegisterShader("teamTasks_skull");
	}
	return icon;
}

qhandle_t CG_SHUDFrozenIcon(void)
{
	static qhandle_t icon = -1;

	if (icon == -1)
	{
		icon = trap_R_RegisterShader("sprites/frozenFoeTag");
	}
	return icon;
}

float* CG_SHUDHealthColorLocal(void)
{
	static vec4_t color;

	if (!cg.snap)
	{
		Vector4Copy(colorWhite, color);
		return color;
	}
	CG_ColorForHealth(color, NULL);
	return color;
}

float* CG_SHUDHealthColorForClient(int clientNum)
{
	static vec4_t color;

	if (clientNum < 0 || clientNum >= MAX_CLIENTS)
	{
		Vector4Copy(colorWhite, color);
		return color;
	}
	CG_GetColorForHealth(cgs.clientinfo[clientNum].health, cgs.clientinfo[clientNum].armor, color, NULL);
	return color;
}

/* A plain bar: health over a dark back, armor as a thin strip under it */
void CG_DrawHealthBar(float x, float y, float width, float height, int health, int armor, float alpha, int fontIndex,
                      qboolean useCvarTextStyle, vec4_t* barColorSrc, qboolean teamOverlayHealthBar)
{
	vec4_t back = { 0.0f, 0.0f, 0.0f, 0.5f };
	vec4_t color;
	vec4_t armorColor = { 0.3f, 0.7f, 1.0f, 1.0f };
	float  frac;
	float  armorHeight;

	(void)fontIndex;
	(void)useCvarTextStyle;
	(void)teamOverlayHealthBar;

	if (width <= 0.0f || height <= 0.0f)
	{
		return;
	}
	back[3] *= alpha;
	CG_FillRect(x, y, width, height, back);

	if (barColorSrc)
	{
		Vector4Copy(*barColorSrc, color);
	}
	else
	{
		Vector4Copy(colorGreen, color);
	}
	color[3] = alpha;
	armorColor[3] = alpha;
	armorHeight = height * 0.25f;

	frac = health > 0 ? (float)health / 100.0f : 0.0f;
	if (frac > 1.0f)
	{
		frac = 1.0f;
	}
	CG_FillRect(x, y, width * frac, height - armorHeight, color);

	frac = armor > 0 ? (float)armor / 100.0f : 0.0f;
	if (frac > 1.0f)
	{
		frac = 1.0f;
	}
	CG_FillRect(x, y + height - armorHeight, width * frac, armorHeight, armorColor);
}

/* ---- netgraph ---- */

/* The lagometer graphs in a rect of screen pixels (the drawing of NOT3W's earlier netgraph element) */
void CG_DrawLagometerGraphsInRect(float ax, float ay, float aw, float ah)
{
	int   a;
	int   i;
	int   v;
	float mid, range;
	int   color = 0;
	float vscale;

	range = ah / 3;
	mid = ay + range;

	vscale = range / MAX_LAGOMETER_RANGE;

	// draw the frame interpoalte / extrapolate graph
	for (a = 0 ; a < aw ; a++)
	{
		i = (lagometer.frameCount - 1 - a) & (LAG_SAMPLES - 1);
		v = lagometer.frameSamples[i];
		v *= vscale;
		if (v > 0)
		{
			if (color != 1)
			{
				color = 1;
				trap_R_SetColor(g_color_table[ColorIndex(COLOR_YELLOW)]);
			}
			if (v > range)
			{
				v = range;
			}
			trap_R_DrawStretchPic(ax + aw - a, mid - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
		else if (v < 0)
		{
			if (color != 2)
			{
				color = 2;
				trap_R_SetColor(g_color_table[ColorIndex(COLOR_BLUE)]);
			}
			v = -v;
			if (v > range)
			{
				v = range;
			}
			trap_R_DrawStretchPic(ax + aw - a, mid, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
	}

	for (a = 0 ; a < aw ; a++)
	{
		i = (lagometer.snapshotCount - 1 - a) & (LAG_SAMPLES - 1);
		v = lagometer.snapshotSamples[i];
		if (v > 0)
		{
			if (lagometer.snapshotFlags[i] & SNAPFLAG_RATE_DELAYED)
			{
				if (color != 5)
				{
					color = 5;  // YELLOW for rate delay
					trap_R_SetColor(g_color_table[ColorIndex(COLOR_YELLOW)]);
				}
			}
			else
			{
				if (color != 3)
				{
					color = 3;
					trap_R_SetColor(g_color_table[ColorIndex(COLOR_GREEN)]);
				}
			}
			v = v * vscale;
			if (v > range)
			{
				v = range;
			}
			trap_R_DrawStretchPic(ax + aw - a, ay + ah - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
		}
		else if (v < 0)
		{
			if (color != 4)
			{
				color = 4;      // RED for dropped snapshots
				trap_R_SetColor(g_color_table[ColorIndex(COLOR_RED)]);
			}
			trap_R_DrawStretchPic(ax + aw - a, ay + ah - range, 1, range, 0, 0, 0, 0, cgs.media.whiteShader);
		}
	}

	trap_R_SetColor(NULL);
}
