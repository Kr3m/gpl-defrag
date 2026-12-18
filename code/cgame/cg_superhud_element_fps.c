#include "cg_local.h"
#include "cg_superhud_private.h"
#include "../qcommon/qcommon.h"

#define FPS_WINDOW_MSEC 250	// NOTQ3L: frames counted over a quarter second, not timed one by one in whole ms
typedef struct
{
	superhudConfig_t config;
	int frames;
	int windowStart;
	int fps;
	superhudTextContext_t ctx;
} shudElementFPS_t;

void* CG_SHUDElementFPSCreate(const superhudConfig_t* config)
{
	shudElementFPS_t* element;

	SHUD_ELEMENT_INIT(element, config);

	CG_SHUDTextMakeContext(&element->config, &element->ctx);
	CG_SHUDFillAndFrameForText(&element->config, &element->ctx);

	return element;
}

void CG_SHUDElementFPSRoutine(void* context)
{
	static char fpsBuf[16];
	shudElementFPS_t* element = (shudElementFPS_t*)context;
	int     t;

	// don't use serverTime, because that will be drifting to
	// correct for internet lag changes, timescales, timedemos, etc
	t = trap_Milliseconds();
	if (element->windowStart == 0)
	{
		element->windowStart = t;
		return;
	}
	element->frames++;
	if (t - element->windowStart >= FPS_WINDOW_MSEC)
	{
		element->fps = (element->frames * 1000 + (t - element->windowStart) / 2) / (t - element->windowStart);
		element->frames = 0;
		element->windowStart = t;
	}
	if (!element->fps)
	{
		return;
	}

	CG_FormatInt(fpsBuf, sizeof(fpsBuf), element->fps);
	if (!(element->config.style.isSet && element->config.style.value == 1))
	{
		Q_strcat(fpsBuf, sizeof(fpsBuf), "fps");
	}
	element->ctx.text = fpsBuf;

	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementFPSDestroy(void* context)
{
	if (context)
	{
		Z_Free(context);
	}
}
