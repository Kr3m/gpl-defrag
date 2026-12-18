#include "cg_local.h"
#include "cg_superhud_private.h"
#include "../qcommon/qcommon.h"

typedef struct
{
	superhudConfig_t config;
	superhudBarContext_t ctx;
} shudElementStatusbarArmorBar;

void* CG_SHUDElementSBABCreate(const superhudConfig_t* config)
{
	shudElementStatusbarArmorBar* element;

	SHUD_ELEMENT_INIT(element, config);

	CG_SHUDBarMakeContext(&element->config, &element->ctx, 200);

	return element;
}

void CG_SHUDElementSBABRoutine(void* context)
{
	shudElementStatusbarArmorBar* element = (shudElementStatusbarArmorBar*)context;
	float ap = cg.snap->ps.stats[STAT_ARMOR];

	/* NOT3W: in Attack & Defend g_startArmor is the player's max: the bar scales to it as to 200 */
	if (cgs.gametype == GT_CTFS && cgs.startArmor > 0)
	{
		ap = ap * 200.0f / cgs.startArmor;
	}

	switch (element->config.style.value)
	{
		case 1:
			Vector4Copy(CG_SHUDHealthColorLocal(), element->ctx.color_top);
			break;

		case 2:
			// Same behavior as style 3, but without isHealthLow
			Vector4Copy(element->config.color.value.rgba, element->ctx.color_top);

			if (!element->config.color2.isSet)
			{
				Vector4Copy(element->ctx.color_top, element->ctx.color2_top);
				element->ctx.color2_top[3] *= 3;
			}
			else
			{
				Vector4Copy(element->config.color2.value.rgba, element->ctx.color2_top);
			}
			break;

		case 3:
			if (cgs.be.isHealthLow)
			{
				Vector4Copy(CG_SHUDHealthColorLocal(), element->ctx.color_top);
				element->ctx.color_top[3] = element->config.color.value.rgba[3];

				if (!element->config.color2.isSet)
				{
					Vector4Copy(element->ctx.color_top, element->ctx.color2_top);
					element->ctx.color2_top[3] *= 3;
				}
				else
				{
					Vector4Copy(CG_SHUDHealthColorLocal(), element->ctx.color2_top);
					element->ctx.color2_top[3] = element->config.color2.value.rgba[3];
				}
			}
			else
			{
				Vector4Copy(element->config.color.value.rgba, element->ctx.color_top);

				if (!element->config.color2.isSet)
				{
					Vector4Copy(element->ctx.color_top, element->ctx.color2_top);
					element->ctx.color2_top[3] *= 3;
				}
				else
				{
					Vector4Copy(element->config.color2.value.rgba, element->ctx.color2_top);
				}
			}
			break;

		default:
			/* Unknown style, use default (style 1) */
			Vector4Copy(CG_SHUDHealthColorLocal(), element->ctx.color_top);
			break;
	}

	CG_SHUDBarPrint(&element->config, &element->ctx, ap);
}



void CG_SHUDElementSBABDestroy(void* context)
{
	if (context)
	{
		Z_Free(context);
	}
}
