/* Quake Live's crosshair cvars, for the cgame and the menu's preview. Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later. */

#ifndef QL_CROSSHAIR_H
#define QL_CROSSHAIR_H

#define QL_CROSSHAIRS        29     /* gfx/2d/crosshair1 .. crosshair29 */
#define QL_CROSSHAIR_COLORS  26     /* cg_crosshairColor and cg_crosshairHitColor, 1 .. 26 */

typedef struct
{
	int          color;            /* cg_crosshairColor */
	float        brightness;       /* cg_crosshairBrightness */
	const float* base;             /* replaces the palette colour (cg_crosshairHealth), or NULL */
	int          hitStyle;         /* cg_crosshairHitStyle */
	int          hitColor;         /* cg_crosshairHitColor */
	float        hitTime;          /* cg_crosshairHitTime, ms */
	int          sinceHit;         /* ms since our last hit, < 0 none */
	int          hitDamage;
	int          pulse;            /* cg_crosshairPulse */
	int          sincePickup;      /* ms since the last item pickup, < 0 none */
} qlCrosshairLook_t;

int   QL_CrosshairIndex(int drawCrosshair);
void  QL_CrosshairPalette(int index, vec4_t out);
void  QL_CrosshairColor(const qlCrosshairLook_t* in, vec4_t out);
float QL_CrosshairScale(const qlCrosshairLook_t* in);

#endif
