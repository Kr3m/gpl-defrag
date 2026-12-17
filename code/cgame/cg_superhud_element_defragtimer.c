/*
 * cg_superhud_element_defragtimer.c
 *
 * SuperHUD elements for Defrag:
 *   defragtimer      - active run timer (while running, hidden at intermission)
 *   defragtimer_best - best time for this map (always visible when a time exists)
 *
 * Uses cg.timer_start, cg.timer_stop, cg.timer_end, cg.timer_best from cg_local.h
 */

#include "cg_local.h"
#include "cg_superhud_private.h"

/* -----------------------------------------------------------------------
 * Helpers
 * ----------------------------------------------------------------------- */

/* Format milliseconds as  SS.mmm  or  M:SS.mmm  */
static void FormatTime(int ms, char* buf, size_t bufsize)
{
	int minutes, seconds, millis;

	if (ms < 0)
		ms = 0;

	millis  = ms % 1000;
	seconds = (ms / 1000) % 60;
	minutes = ms / 60000;

	if (minutes > 0)
		Com_sprintf(buf, bufsize, "%d:%02d.%03d", minutes, seconds, millis);
	else
		Com_sprintf(buf, bufsize, "%d.%03d", seconds, millis);
}

/* -----------------------------------------------------------------------
 * defragtimer  — active run timer
 * ----------------------------------------------------------------------- */
typedef struct
{
	superhudTextContext_t ctx;
	superhudConfig_t config;
} shudDefragTimer_t;

void* CG_SHUDElementDefragTimerCreate(const superhudConfig_t* config)
{
	shudDefragTimer_t* element;
	element = Z_Malloc(sizeof(*element));
	OSP_MEMORY_CHECK(element);
	memset(element, 0, sizeof(*element));
	memcpy(&element->config, config, sizeof(element->config));
	CG_SHUDTextMakeContext(config, &element->ctx);
	return element;
}

void CG_SHUDElementDefragTimerRoutine(void* context)
{
	shudDefragTimer_t* element = (shudDefragTimer_t*)context;
	char buf[32];
	int elapsed;

	if (!element) return;

	/* Only draw when the run is live (timer_start set, not yet finished) */
	if (cg.timer_start == 0)
	{
		if (!SHUD_CHECK_SHOW_EMPTY(element))
			return;
		Q_strncpyz(buf, "--:--.---", sizeof(buf));
	}
	else if (cg.timer_end != 0)
	{
		/* Run just finished — show final time */
		elapsed = cg.timer_end - cg.timer_start;
		FormatTime(elapsed, buf, sizeof(buf));
	}
	else
	{
		elapsed = cg.time - cg.timer_start;
		FormatTime(elapsed, buf, sizeof(buf));
	}

	element->ctx.text = buf;
	CG_SHUDFillAndFrameForText(&element->config, &element->ctx);
	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementDefragTimerDestroy(void* context)
{
	if (context)
		Z_Free(context);
}

/* -----------------------------------------------------------------------
 * defragtimer_best  — best time for this map
 * ----------------------------------------------------------------------- */
typedef struct
{
	superhudTextContext_t ctx;
	superhudConfig_t config;
} shudDefragTimerBest_t;

void* CG_SHUDElementDefragTimerBestCreate(const superhudConfig_t* config)
{
	shudDefragTimerBest_t* element;
	element = Z_Malloc(sizeof(*element));
	OSP_MEMORY_CHECK(element);
	memset(element, 0, sizeof(*element));
	memcpy(&element->config, config, sizeof(element->config));
	CG_SHUDTextMakeContext(config, &element->ctx);
	return element;
}

void CG_SHUDElementDefragTimerBestRoutine(void* context)
{
	shudDefragTimerBest_t* element = (shudDefragTimerBest_t*)context;
	char buf[32];

	if (!element) return;

	if (cg.timer_best == 0)
	{
		if (!SHUD_CHECK_SHOW_EMPTY(element))
			return;
		Q_strncpyz(buf, "--:--.---", sizeof(buf));
	}
	else
	{
		FormatTime(cg.timer_best, buf, sizeof(buf));
	}

	element->ctx.text = buf;
	CG_SHUDFillAndFrameForText(&element->config, &element->ctx);
	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementDefragTimerBestDestroy(void* context)
{
	if (context)
		Z_Free(context);
}
