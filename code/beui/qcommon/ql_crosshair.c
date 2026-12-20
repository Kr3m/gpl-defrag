/* Quake Live's crosshair cvars, for the cgame and the menu's preview. Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later. */

#include "q_shared.h"
#include "ql_crosshair.h"

/*
Numbers read from the player's own Quake Live cgamex86.dll (CG_DrawCrosshair and its hit effect): the colour
table, the crosshair number taken modulo 30, the hit styles' parts and the damage colours. Nothing else of
it is used.
*/
static const byte ql_crosshairPalette[QL_CROSSHAIR_COLORS][3] =
{
	{ 255, 0, 0 }, { 255, 70, 0 }, { 255, 128, 0 }, { 255, 187, 0 }, { 255, 255, 0 }, { 187, 255, 0 },
	{ 128, 255, 0 }, { 70, 255, 0 }, { 0, 255, 0 }, { 0, 255, 70 }, { 0, 255, 128 }, { 0, 255, 187 },
	{ 0, 255, 255 }, { 0, 187, 255 }, { 0, 128, 255 }, { 0, 70, 255 }, { 0, 0, 255 }, { 70, 0, 255 },
	{ 128, 0, 255 }, { 187, 0, 255 }, { 255, 0, 255 }, { 255, 0, 187 }, { 255, 0, 128 }, { 255, 0, 70 },
	{ 255, 255, 255 }, { 128, 128, 128 },
};

/* by damage level 1 .. 4 */
static const float ql_damageColors[4][3] =
{
	{ 0.25f, 0.5f, 1.0f }, { 1.0f, 1.0f, 0.0f }, { 1.0f, 0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f },
};

enum { QLH_COLOR = 1, QLH_FLASH = 2, QLH_PULSE = 4, QLH_FIXED = 8 };

/* cg_crosshairHitStyle 1 .. 8; the menu offers 1, 2, 6, 7 and 8 */
static const byte ql_hitStyles[8] =
{
	QLH_COLOR, QLH_COLOR | QLH_FLASH, QLH_PULSE, QLH_COLOR | QLH_PULSE, QLH_COLOR | QLH_FLASH | QLH_PULSE,
	QLH_PULSE | QLH_FIXED, QLH_COLOR | QLH_PULSE | QLH_FIXED, QLH_COLOR | QLH_FLASH | QLH_PULSE | QLH_FIXED,
};

/* 0 draws none */
int QL_CrosshairIndex(int drawCrosshair)
{
	return drawCrosshair > 0 ? drawCrosshair % (QL_CROSSHAIRS + 1) : 0;
}

void QL_CrosshairPalette(int index, vec4_t out)
{
	if (index < 1 || index > QL_CROSSHAIR_COLORS)
	{
		index = 1;
	}
	out[0] = ql_crosshairPalette[index - 1][0] / 255.0f;
	out[1] = ql_crosshairPalette[index - 1][1] / 255.0f;
	out[2] = ql_crosshairPalette[index - 1][2] / 255.0f;
	out[3] = 1.0f;
}

/* the hit's parts while it shows; a pickup after it ends it */
static int QL_CrosshairHit(const qlCrosshairLook_t* in)
{
	if (in->hitStyle < 1 || in->hitStyle > 8 || in->sinceHit <= 0 || in->sinceHit >= in->hitTime)
	{
		return 0;
	}
	if (in->sincePickup >= 0 && in->sincePickup < in->sinceHit)
	{
		return 0;
	}
	return ql_hitStyles[in->hitStyle - 1];
}

/* 1 .. 4 from the damage, in steps of 64 */
static int QL_CrosshairDamageLevel(int damage)
{
	if (damage < 0)
	{
		damage = 0;
	}
	if (damage > 255)
	{
		damage = 255;
	}
	return (damage >> 6) + 1;
}

void QL_CrosshairColor(const qlCrosshairLook_t* in, vec4_t out)
{
	int hit = QL_CrosshairHit(in);

	if (in->base)
	{
		VectorCopy(in->base, out);
	}
	else
	{
		QL_CrosshairPalette(in->color, out);
	}
	VectorScale(out, in->brightness < 0.0f ? 0.0f : (in->brightness > 1.0f ? 1.0f : in->brightness), out);
	out[3] = 1.0f;

	if (hit & QLH_FLASH)
	{
		QL_CrosshairPalette(in->hitColor, out);
	}
	else if (hit & QLH_COLOR)
	{
		VectorCopy(ql_damageColors[QL_CrosshairDamageLevel(in->hitDamage) - 1], out);
	}
}

/* the hit pulse grows to 1 + level (1 for the fixed one) over the hit time; the pickup pulse to 2 over 200 ms */
float QL_CrosshairScale(const qlCrosshairLook_t* in)
{
	int hit = QL_CrosshairHit(in);

	if (in->sincePickup >= 0 && (in->sinceHit < 0 || in->sincePickup < in->sinceHit))
	{
		if (in->pulse && in->sincePickup > 0 && in->sincePickup < 200)
		{
			return 1.0f + in->sincePickup / 200.0f;
		}
		return 1.0f;
	}
	if (hit & QLH_PULSE)
	{
		float k = (hit & QLH_FIXED) ? 1.0f : (float)QL_CrosshairDamageLevel(in->hitDamage);

		return 1.0f + k * (in->sinceHit / in->hitTime);
	}
	return 1.0f;
}
