/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of gpl-defrag. gpl-defrag is free software; you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
===========================================================================
*/
// cg_superhud_element_defragtimer.c -- gpl-defrag's SuperHUD elements: DefragTimer (the run's time, the stopped time
// once the run ends) and DefragTimer_Best (the best time of the session), as the stock timers in cg_draw.c count them.

#include "cg_local.h"
#include "cg_superhud_private.h"
#include "../qcommon/qcommon.h"

typedef struct
{
	superhudConfig_t config;
	superhudTextContext_t ctx;
	qboolean best;
	char text[24];	/* the context's text points here, not at the stack */
} shudElementDefragTimer_t;

/* m:ss.mmm, or ss.mmm under a minute */
static void CG_SHUDDefragTimerFormat(char* buf, int size, int msec)
{
	int min, sec;

	if (msec < 0)
	{
		msec = 0;
	}
	min = msec / 60000;
	sec = (msec / 1000) % 60;
	if (min > 0)
	{
		Com_sprintf(buf, size, "%i:%02i.%03i", min, sec, msec % 1000);
	}
	else
	{
		Com_sprintf(buf, size, "%02i.%03i", sec, msec % 1000);
	}
}

static void* CG_SHUDElementDefragTimerCreateAny(const superhudConfig_t* config, qboolean best)
{
	shudElementDefragTimer_t* element;

	SHUD_ELEMENT_INIT(element, config);
	element->best = best;

	CG_SHUDTextMakeContext(&element->config, &element->ctx);
	CG_SHUDFillAndFrameForText(&element->config, &element->ctx);

	return element;
}

void* CG_SHUDElementDefragTimerCreate(const superhudConfig_t* config)
{
	return CG_SHUDElementDefragTimerCreateAny(config, qfalse);
}

void* CG_SHUDElementDefragTimerBestCreate(const superhudConfig_t* config)
{
	return CG_SHUDElementDefragTimerCreateAny(config, qtrue);
}

void CG_SHUDElementDefragTimerRoutine(void* context)
{
	shudElementDefragTimer_t* element = (shudElementDefragTimer_t*)context;
	int msec;

	if (!element || !cg.snap)
	{
		return;
	}
	if (element->best)
	{
		/* no best time yet: nothing shown, as the stock best timer */
		if (cg.timer_best <= 0)
		{
			return;
		}
		msec = cg.timer_best;
	}
	else if (cg.timer_stop >= 0)
	{
		msec = cg.timer_stop;
	}
	else if (cg.timer_start >= 0)
	{
		msec = cg.snap->serverTime - cg.timer_start;
	}
	else
	{
		msec = 0;
	}

	CG_SHUDDefragTimerFormat(element->text, sizeof(element->text), msec);
	element->ctx.text = element->text;
	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementDefragTimerDestroy(void* context)
{
	if (context)
	{
		Z_Free(context);
	}
}
