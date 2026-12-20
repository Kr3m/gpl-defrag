/*
===========================================================================
beui_qlcvars.c - the player screen in a mode that plays Quake Live's player cvars

Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.

With MODE_QL_PLAYER_CVARS the cgame reads cg_force{Enemy,Team}{Model,Skin} and
cg_{enemy,team}{Head,Upper,Lower}Color, not OSP2-BE's cg_*Model and
cg_*ModelColors the menus edit. The menus keep their own cvars; each frame the
UI runs, a change on one side is copied to the other. Quake Live's side is the
one the game plays, so it wins when both changed and on the first frame.
===========================================================================
*/

#include "beui_local.h"
#include "../qcommon/beinfo_colors.h"

#if defined(MODE_QL_PLAYER_CVARS) && MODE_QL_PLAYER_CVARS

#define BQL_VALUE 64

typedef struct
{
	const char* ospModel;
	const char* ospColors;
	const char* qlModel;
	const char* qlSkin;
	const char* qlColor[3];    /* head, upper, lower */
} bqlSide_t;

typedef struct
{
	char ospModel[BQL_VALUE];
	char ospColors[BQL_VALUE];
	char ql[5][BQL_VALUE];     /* model, skin, three colours */
} bqlSeen_t;

static const bqlSide_t bql_sides[2] =
{
	{ "cg_teamModel",  "cg_teamModelColors",  "cg_forceTeamModel",  "cg_forceTeamSkin",
	  { "cg_teamHeadColor", "cg_teamUpperColor", "cg_teamLowerColor" } },
	{ "cg_enemyModel", "cg_enemyModelColors", "cg_forceEnemyModel", "cg_forceEnemySkin",
	  { "cg_enemyHeadColor", "cg_enemyUpperColor", "cg_enemyLowerColor" } },
};

static bqlSeen_t bql_seen[2];
static qboolean  bql_started;

static void BQL_Get(const char* cvar, char* out)
{
	trap_Cvar_VariableStringBuffer(cvar, out, BQL_VALUE);
}

static void BQL_ReadQL(const bqlSide_t* side, char ql[5][BQL_VALUE])
{
	int i;

	BQL_Get(side->qlModel, ql[0]);
	BQL_Get(side->qlSkin, ql[1]);
	for (i = 0; i < 3; i++)
	{
		BQL_Get(side->qlColor[i], ql[2 + i]);
	}
}

static qboolean BQL_SameQL(char a[5][BQL_VALUE], char b[5][BQL_VALUE])
{
	int i;

	for (i = 0; i < 5; i++)
	{
		if (strcmp(a[i], b[i]))
		{
			return qfalse;
		}
	}
	return qtrue;
}

/* "model/skin" as the cgame builds it from the two Quake Live cvars */
static void BQL_ModelFromQL(const char* model, const char* skin, char* out)
{
	if (!model[0])
	{
		out[0] = '\0';
	}
	else if (skin[0] && !strchr(model, '/'))
	{
		Com_sprintf(out, BQL_VALUE, "%s/%s", model, skin);
	}
	else
	{
		Q_strncpyz(out, model, BQL_VALUE);
	}
}

/* An unset Quake Live part is green, as CG_PlayerColorsLoadDefault */
static void BQL_ColorsFromQL(char ql[5][BQL_VALUE], char* out)
{
	vec3_t   c;
	vec4_t   v;
	char     hex[7];
	qboolean any = qfalse;
	int      i;

	out[0] = '\0';
	for (i = 0; i < 3; i++)
	{
		if (QL_ParseHexColor(ql[2 + i], c))
		{
			any = qtrue;
		}
		else
		{
			VectorSet(c, 0.0f, 1.0f, 0.0f);
		}
		VectorCopy(c, v);
		v[3] = 1.0f;
		BEUI_HexFromVec(v, hex);
		Q_strcat(out, BQL_VALUE, hex);
	}
	if (!any)
	{
		out[0] = '\0';
	}
}

static void BQL_Pull(const bqlSide_t* side, bqlSeen_t* seen, char ql[5][BQL_VALUE])
{
	char model[BQL_VALUE];
	char colors[BQL_VALUE];
	int  i;

	BQL_ModelFromQL(ql[0], ql[1], model);
	BQL_ColorsFromQL(ql, colors);
	trap_Cvar_Set(side->ospModel, model);
	trap_Cvar_Set(side->ospColors, colors);
	BQL_Get(side->ospModel, seen->ospModel);
	BQL_Get(side->ospColors, seen->ospColors);
	for (i = 0; i < 5; i++)
	{
		Q_strncpyz(seen->ql[i], ql[i], BQL_VALUE);
	}
}

/*
"model/skin" splits in two. "/skin" (your own model in that skin) and an empty
value have no Quake Live form: both clear the forced model.
*/
static void BQL_Push(const bqlSide_t* side, bqlSeen_t* seen, const char* model, const char* colors)
{
	char        name[BQL_VALUE];
	const char* skin = "";
	char*       slash;
	vec4_t      parts[3];
	int         i;

	Q_strncpyz(name, model, sizeof(name));
	slash = strchr(name, '/');
	if (slash)
	{
		*slash = '\0';
		skin = slash + 1;
		if (!name[0])
		{
			skin = "";
		}
	}
	UIK_CvarSet(side->qlModel, name);
	UIK_CvarSet(side->qlSkin, skin);

	if (colors[0] && BEUI_ModelColorsGet(side->ospColors, parts))
	{
		for (i = 0; i < 3; i++)
		{
			char hex[7];

			BEUI_HexFromVec(parts[i], hex);
			UIK_CvarSet(side->qlColor[i], va("0x%sff", hex));
		}
	}
	else
	{
		for (i = 0; i < 3; i++)
		{
			UIK_CvarSet(side->qlColor[i], "");
		}
	}

	Q_strncpyz(seen->ospModel, model, sizeof(seen->ospModel));
	Q_strncpyz(seen->ospColors, colors, sizeof(seen->ospColors));
	BQL_ReadQL(side, seen->ql);
}

void BEUI_QLPlayerCvarsFrame(void)
{
	int i;

	for (i = 0; i < 2; i++)
	{
		const bqlSide_t* side = &bql_sides[i];
		bqlSeen_t*       seen = &bql_seen[i];
		char             ql[5][BQL_VALUE];
		char             model[BQL_VALUE];
		char             colors[BQL_VALUE];

		BQL_ReadQL(side, ql);
		if (!bql_started || !BQL_SameQL(ql, seen->ql))
		{
			BQL_Pull(side, seen, ql);
			continue;
		}
		BQL_Get(side->ospModel, model);
		BQL_Get(side->ospColors, colors);
		if (strcmp(model, seen->ospModel) || strcmp(colors, seen->ospColors))
		{
			BQL_Push(side, seen, model, colors);
		}
	}
	bql_started = qtrue;
}

#else

void BEUI_QLPlayerCvarsFrame(void)
{
}

#endif
