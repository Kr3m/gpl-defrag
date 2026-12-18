#include "cg_local.h"
#include "cg_superhud_private.h"
#include "../qcommon/qcommon.h"

typedef struct
{
	superhudConfig_t config;
	int timePrev;
	superhudTextContext_t ctx;
} shudElementGameType_t;

void* CG_SHUDElementGameTypeCreate(const superhudConfig_t* config)
{
	shudElementGameType_t* element;

	SHUD_ELEMENT_INIT(element, config);

	CG_SHUDTextMakeContext(&element->config, &element->ctx);
	CG_SHUDFillAndFrameForText(&element->config, &element->ctx);

	return element;
}

void CG_SHUDElementGameTypeRoutine(void* context)
{
	shudElementGameType_t* element = (shudElementGameType_t*)context;
	char str[512];

	int sec = cg.warmup;

	element->ctx.text = NULL;

	if (sec > 0)
	{
		if (cgs.gametype == GT_TOURNAMENT)
		{
			const char* player1Name = NULL;
			const char* player2Name = NULL;
			int i;

			for (i = 0; i < cgs.maxclients; ++i)
			{
				if (cgs.clientinfo[i].name[0] && cgs.clientinfo[i].team == TEAM_FREE)
				{
					if (!player1Name)
					{
						player1Name = cgs.clientinfo[i].name;
					}
					else
					{
						player2Name = cgs.clientinfo[i].name;
						break;
					}
				}
			}
			if (player1Name && player2Name)
			{
				Com_sprintf(str, 512, "%s^7 vs %s", player1Name, player2Name);
				element->ctx.text = str;
			}
		}
		else
		{
			const char* text;

			if (cgs.osp.clanBaseTeamDM)
			{
				text = "ClanBase TeamDM";
			}
			else if (cgs.gametype == GT_FFA)
			{
				text = "Free for all";
			}
			else if (cgs.gametype == GT_TEAM)
			{
				if (cgs.osp.gameTypeFreeze == 0)
				{
					text = "Team Deathmatch";
				}
				else if (cgs.osp.gameTypeFreeze == 2)
				{

					text = "FreezeTag TDM (Vanilla)";
				}
				else
				{
					text = "FreezeTag TDM";
				}
			}
			else if (cgs.gametype == GT_CTF)
			{
				text = cgs.osp.gameTypeFreeze == 1 ? "FreezeTag CTF" : "Capture the Flag"; /* NOT3W */
			}
			else if (cgs.gametype == GT_CTFS)
			{
				text = "Attack & Defend"; /* NOT3W */
			}
			else if (cgs.gametype == GT_CA)
			{
				text = "Clan Arena";
			}
			else if (cgs.gametype == GT_1FCTF)
			{
				text = "One Flag CTF";
			}
			else if (cgs.gametype == GT_OBELISK)
			{
				text = "Overload";
			}
			else if (cgs.gametype == GT_HARVESTER)
			{
				text = "Harvester";
			}
			else if (cgs.gametype == GT_FREEZE)
			{
				text = "Freeze Tag";
			}
			else if (cgs.gametype == GT_RACE)
			{
				text = "Race";
			}
			else if (cgs.gametype == GT_DOMINATION)
			{
				text = "Domination";
			}
			else if (cgs.gametype == GT_REDROVER)
			{
				text = "Red Rover";
			}
			else
			{
				text = "";
			}
			Com_sprintf(str, 512, "%s", text);
			element->ctx.text = str;
		}
	}
	if (!element->ctx.text)
	{
		return;
	}

	CG_SHUDTextPrint(&element->config, &element->ctx);
}

void CG_SHUDElementGameTypeDestroy(void* context)
{
	if (context)
	{
		Z_Free(context);
	}
}
