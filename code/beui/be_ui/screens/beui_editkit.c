/*
===========================================================================
beui_editkit.c - what the two HUD editors share: grid, snapping, number
cells, buttons, picture picker

Picture picker: Built-in lists the HUD pictures the game has; Mine lists the
player's own, in hud/images/ of the mode's folder in the home path.
Thumbnails are registered only when they come into view.

Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
===========================================================================
*/

#include "beui_editkit.h"
#include "beui_shud.h"

#define BEK_GRID_CVAR  "ui_hudGrid"

bekGrid_t bek_grid = { 8, qtrue, qtrue };

/* --------------------------------------------------------------------- */
/* grid                                                                  */
/* --------------------------------------------------------------------- */

static void BEK_GridSave(void)
{
	trap_Cvar_Set(BEK_GRID_CVAR, va("%d", bek_grid.show ? bek_grid.size : -bek_grid.size));
}

void BEK_GridLoad(void)
{
	int v;

	trap_Cvar_Register(NULL, BEK_GRID_CVAR, "8", CVAR_ARCHIVE);
	v = (int)trap_Cvar_VariableValue(BEK_GRID_CVAR);
	bek_grid.show = v > 0 ? qtrue : qfalse;
	bek_grid.size = v < 0 ? -v : v;
	if (bek_grid.size < 1 || bek_grid.size > BEK_GRID_MAX)
	{
		bek_grid.size = 8;
	}
	bek_grid.snap = qtrue;
}

void BEK_GridSet(int size)
{
	bek_grid.size = size < 1 ? 1 : size > BEK_GRID_MAX ? BEK_GRID_MAX : size;
	BEK_GridSave();
}

void BEK_GridToggle(void)
{
	bek_grid.show = !bek_grid.show;
	BEK_GridSave();
}

float BEK_GridLine(float v)
{
	float g = (float)bek_grid.size;

	return g * (float)(int)((v + (v < 0.0f ? -g : g) * 0.5f) / g);
}

qboolean BEK_GridSnaps(void)
{
	return (bek_grid.snap && bek_grid.show && !trap_Key_IsDown(K_ALT)) ? qtrue : qfalse;
}

void BEK_DrawGrid(void (*toUi)(const uikRect_t* in, uikRect_t* out))
{
	vec4_t    c;
	uikRect_t in;
	uikRect_t out;
	int       step = bek_grid.size;
	int       i;

	if (!bek_grid.show || step < 1)
	{
		return;
	}
	/* lines closer than 3 pixels would only grey the HUD over */
	while (step * (uis.glconfig.vidWidth / 640.0f) < 3.0f && step < BEK_GRID_MAX)
	{
		step *= 2;
	}
	for (i = step; i < 640; i += step)
	{
		/* every fourth line brighter, to count by */
		Vector4Set(c, 1.0f, 1.0f, 1.0f, (i / step) % 4 ? 0.06f : 0.14f);
		in.x = (float)i;
		in.y = 0.0f;
		in.w = 0.5f;
		in.h = 480.0f;
		toUi(&in, &out);
		UIK_FillRect(out.x, out.y, 0.5f, out.h, c);
	}
	for (i = step; i < 480; i += step)
	{
		Vector4Set(c, 1.0f, 1.0f, 1.0f, (i / step) % 4 ? 0.06f : 0.14f);
		in.x = 0.0f;
		in.y = (float)i;
		in.w = 640.0f;
		in.h = 0.5f;
		toUi(&in, &out);
		UIK_FillRect(out.x, out.y, out.w, 0.5f, c);
	}
}

float BEK_GridChips(float x, float y)
{
	float w = 0.0f;
	int   step = trap_Key_IsDown(K_SHIFT) ? 4 : 1;

	if (UIK_Chip(va("Grid %d", bek_grid.size), bek_grid.show, x, y, &w))
	{
		BEK_GridToggle();
	}
	x += w + 2.0f;
	if (BEK_Button("-", &x, y))
	{
		BEK_GridSet(bek_grid.size - step);
	}
	if (BEK_Button("+", &x, y))
	{
		BEK_GridSet(bek_grid.size + step);
	}
	x += 2.0f;
	if (UIK_Chip("Snap", bek_grid.snap, x, y, &w))
	{
		bek_grid.snap = !bek_grid.snap;
	}
	return x + w + 4.0f;
}

void BEK_GridKeys(void)
{
	if (UIK_KeyPressed('g') || UIK_KeyPressed('G'))
	{
		BEK_GridToggle();
	}
	if (UIK_KeyPressed('['))
	{
		BEK_GridSet(bek_grid.size > 1 ? bek_grid.size / 2 : 1);
	}
	if (UIK_KeyPressed(']'))
	{
		BEK_GridSet(bek_grid.size * 2);
	}
}

void BEK_Snap1(float edge, float target, float* best, float* delta, float* line)
{
	float d = target - edge;
	float a = d < 0.0f ? -d : d;

	if (a < *best)
	{
		*best = a;
		*delta = d;
		*line = target;
	}
}

qboolean BEK_Button(const char* label, float* x, float y)
{
	uikRect_t r;

	r.x = *x;
	r.y = y;
	r.w = UIK_TextWidth(label, UIK_TEXT_SMALL) + 12.0f;
	r.h = 14.0f;
	*x += r.w + 3.0f;
	return UIK_Button(label, &r, UIK_TEXT_SMALL);
}

/* --------------------------------------------------------------------- */
/* number cells                                                          */
/* --------------------------------------------------------------------- */

static struct
{
	uikId_t id;          /* cell being typed into */
	int     elem;        /* of this owner */
	char    buf[24];
	uikId_t scrub;       /* ... or dragged by its letter */
	float   scrubStart;
	float   scrubX;
} bek_cell;

void BEK_NumCellReset(void)
{
	memset(&bek_cell, 0, sizeof(bek_cell));
}

qboolean BEK_NumCell(uikId_t id, const char* letter, float value, qboolean has, const uikRect_t* r, float step,
                     float* out, int owner)
{
	uikRect_t grab;
	uikRect_t field;
	uikId_t   scrubId = id ^ 0x3c6ef372u;
	char      text[24];
	float     lw = letter[0] == ' ' ? 0.0f : 10.0f;
	int       result;
	qboolean  changed = qfalse;

	grab.x = r->x;
	grab.y = r->y;
	grab.w = lw;
	grab.h = r->h;
	field.x = r->x + lw;
	field.y = r->y + 1.0f;
	field.w = r->w - lw;
	field.h = r->h - 2.0f;

	if (lw > 0.0f)
	{
		if (UIK_Press(scrubId, &grab, 0))
		{
			bek_cell.scrub = scrubId;
			bek_cell.scrubStart = value;
			bek_cell.scrubX = UIK_MouseX();
		}
		if (bek_cell.scrub == scrubId)
		{
			if (UIK_IsActive(scrubId) && UIK_MouseDown(0))
			{
				float d = (float)(int)((UIK_MouseX() - bek_cell.scrubX) / 2.0f);
				float v = bek_cell.scrubStart + d * step * (trap_Key_IsDown(K_SHIFT) ? 10.0f : 1.0f);

				if (v != value)
				{
					*out = v;
					changed = qtrue;
				}
			}
			else
			{
				bek_cell.scrub = 0;
			}
		}
		UIK_Text(grab.x + 1.0f, grab.y + grab.h * 0.5f, letter, UIK_TEXT_SMALL,
		         UIK_HOT(UIK_IsHot(scrubId) || bek_cell.scrub == scrubId, uik_theme.textDim), UIK_VCENTER);
	}

	if (has)
	{
		SHD_Num(value, text, sizeof(text));
	}
	else
	{
		text[0] = 0;
	}
	UIK_NavItemText(id, &field);
	if (bek_cell.id != id)
	{
		if (UIK_HasFocus(id))
		{
			bek_cell.id = id;
			bek_cell.elem = owner;
			Q_strncpyz(bek_cell.buf, text, sizeof(bek_cell.buf));
		}
	}
	else if (!UIK_HasFocus(id) && !UIK_IsActive(id))
	{
		/* left without Enter: take what was typed, as a spreadsheet does */
		bek_cell.id = 0;
		if (bek_cell.elem == owner && bek_cell.buf[0] && strcmp(bek_cell.buf, text))
		{
			*out = atof(bek_cell.buf);
			return qtrue;
		}
	}
	if (bek_cell.id == id)
	{
		result = UIK_EditText(id, bek_cell.buf, sizeof(bek_cell.buf), &field, NULL);
		if (result & UIK_EDIT_ENTER)
		{
			UIK_SetFocus(0);
			bek_cell.id = 0;
			if (bek_cell.buf[0])
			{
				*out = atof(bek_cell.buf);
				changed = qtrue;
			}
		}
	}
	else
	{
		UIK_EditText(id, text, sizeof(text), &field, has ? NULL : "-");
		if (UIK_HasFocus(id))
		{
			bek_cell.id = id;
			bek_cell.elem = owner;
			Q_strncpyz(bek_cell.buf, text, sizeof(bek_cell.buf));
		}
	}
	return changed;
}

/* --------------------------------------------------------------------- */
/* picture picker                                                        */
/* --------------------------------------------------------------------- */

#define SHI_MAX      512
#define SHI_LISTBUF  32768
#define SHI_CELL     58.0f
#define SHI_THUMB    40.0f
#define SHI_W        420.0f
#define SHI_H        320.0f
#define SHI_OWN_DIR  "hud/images"

static const char* const shi_builtinDirs[] = { "ui/assets/hud", "icons", "gfx/2d", "menu/art" };
static const char* const shi_exts[] = { ".png", ".tga", ".jpg" };

static struct
{
	qboolean    open;
	char        title[64];
	bekPicked_t picked;
	void*       user;
	qboolean   mine;
	int        num;
	char       names[SHI_MAX][MAX_QPATH];
	qhandle_t  shader[SHI_MAX];
	qboolean   tried[SHI_MAX];
	char       search[64];
	qboolean   focus;      /* the search field takes the keys on the first frame */
	uikPanel_t panel;
} shi;

/* a name that can go into the config as it is */
static qboolean SHI_NameOk(const char* name)
{
	if (!SHD_StringOk(name) || strchr(name, '"') || strstr(name, "..") || name[0] == '/' || strchr(name, '\\') ||
	        strchr(name, ':'))
	{
		return qfalse;
	}
	return qtrue;
}

static void SHI_Add(const char* dir, const char* file)
{
	char name[MAX_QPATH];
	int  i;

	if (shi.num >= SHI_MAX || strlen(dir) + 1 + strlen(file) >= sizeof(name))
	{
		return;
	}
	Com_sprintf(name, sizeof(name), "%s/%s", dir, file);
	COM_StripExtension(name, name, sizeof(name));
	if (!SHI_NameOk(name))
	{
		return;
	}
	for (i = 0; i < shi.num; i++)
	{
		if (!Q_stricmp(shi.names[i], name))
		{
			return;
		}
	}
	Q_strncpyz(shi.names[shi.num], name, sizeof(shi.names[0]));
	shi.shader[shi.num] = 0;
	shi.tried[shi.num] = qfalse;
	shi.num++;
}

static void SHI_List(void)
{
	static char buf[SHI_LISTBUF];
	const char* const* dirs = shi.mine ? NULL : shi_builtinDirs;
	int         numDirs = shi.mine ? 1 : ARRAY_LEN(shi_builtinDirs);
	int         d;
	int         e;

	shi.num = 0;
	memset(&shi.panel, 0, sizeof(shi.panel));
	for (d = 0; d < numDirs; d++)
	{
		const char* dir = dirs ? dirs[d] : SHI_OWN_DIR;

		for (e = 0; e < ARRAY_LEN(shi_exts); e++)
		{
			const char* p = buf;
			int         n = trap_FS_GetFileList(dir, shi_exts[e], buf, sizeof(buf));
			int         i;

			buf[sizeof(buf) - 1] = 0;
			for (i = 0; i < n && p < buf + sizeof(buf) - 1; i++)
			{
				size_t len = strlen(p);

				if (len)
				{
					SHI_Add(dir, p);
				}
				p += len + 1;
			}
		}
	}
}

void BEK_PickImageOpen(const char* title, bekPicked_t picked, void* user)
{
	shi.open = qtrue;
	Q_strncpyz(shi.title, title, sizeof(shi.title));
	shi.picked = picked;
	shi.user = user;
	shi.search[0] = 0;
	SHI_List();
	shi.focus = qtrue;
}

qboolean BEK_PickImageActive(void)
{
	return shi.open;
}

void BEK_PickImageClose(void)
{
	shi.open = qfalse;
}

static void SHI_Pick(const char* name)
{
	shi.open = qfalse;
	if (shi.picked)
	{
		shi.picked(name, shi.user);
	}
}

static qboolean SHI_Shown(int i)
{
	return (!shi.search[0] || Q_stristr(shi.names[i], shi.search)) ? qtrue : qfalse;
}

void BEK_PickImageDraw(void)
{
	static const vec4_t shade = { 0.0f, 0.0f, 0.0f, 0.4f };
	static const vec4_t cellBg = { 0.18f, 0.18f, 0.2f, 1.0f };
	uikRect_t box;
	uikRect_t b;
	uikRect_t row;
	float     w = 0.0f;
	float     x;
	int       cols;
	int       shown[SHI_MAX];
	int       numShown = 0;
	int       i;
	int       c;

	UIK_SetInputBlocked(qfalse);
	UIK_NavModalBegin();
	UIK_FillRect(uis.screenXmin, 0.0f, uis.screenXmax - uis.screenXmin, 480.0f, shade);
	box.w = SHI_W;
	box.h = SHI_H;
	box.x = 320.0f - box.w * 0.5f;
	box.y = 240.0f - box.h * 0.5f;
	UIK_Window(box.x, box.y, box.w, box.h);
	UIK_Text(box.x + 12.0f, box.y + 16.0f, shi.title, UIK_TEXT_LARGE, uik_theme.title, UIK_VCENTER);

	x = box.x + 110.0f;
	if (UIK_Chip("Built-in", !shi.mine, x, box.y + 9.0f, &w) && shi.mine)
	{
		shi.mine = qfalse;
		SHI_List();
	}
	x += w + 4.0f;
	if (UIK_Chip("Mine", shi.mine, x, box.y + 9.0f, &w) && !shi.mine)
	{
		shi.mine = qtrue;
		SHI_List();
	}
	b.x = box.x + box.w - 152.0f;
	b.y = box.y + 8.0f;
	b.w = 140.0f;
	b.h = 16.0f;
	if (shi.focus)
	{
		UIK_SetFocus(UIK_Id("shiSearch"));
		shi.focus = qfalse;
	}
	UIK_TextField("shiSearch", shi.search, sizeof(shi.search), &b, "Search");

	for (i = 0; i < shi.num; i++)
	{
		if (SHI_Shown(i))
		{
			shown[numShown++] = i;
		}
	}

	cols = (int)((box.w - 24.0f - UIK_SCROLLBAR_SPACE) / SHI_CELL);
	if (cols < 1)
	{
		cols = 1;
	}
	UIK_BeginPanel(&shi.panel, "shiGrid", box.x + 12.0f, box.y + 32.0f, box.w - 24.0f, box.h - 66.0f);
	if (!numShown)
	{
		row = UIK_PanelRow(&shi.panel, 40.0f);
		UIK_Text(row.x + row.w * 0.5f, row.y + 12.0f, shi.mine ? "No pictures of yours yet" : "No pictures found",
		         UIK_TEXT_NORMAL, uik_theme.textDim, UIK_ALIGN_CENTER | UIK_VCENTER);
		if (shi.mine)
		{
			UIK_Text(row.x + row.w * 0.5f, row.y + 28.0f, "Put PNG files in hud/images/ of this mode's home folder",
			         UIK_TEXT_SMALL, uik_theme.textDim, UIK_ALIGN_CENTER | UIK_VCENTER);
		}
	}
	for (i = 0; i < numShown; i += cols)
	{
		row = UIK_PanelRow(&shi.panel, SHI_CELL);
		if (!UIK_PanelRowVisible(&shi.panel, &row))
		{
			continue;
		}
		for (c = 0; c < cols && i + c < numShown; c++)
		{
			int         n = shown[i + c];
			uikRect_t   cell;
			const char* base = strrchr(shi.names[n], '/');
			char        label[12];
			qboolean    hot;

			cell.x = row.x + c * SHI_CELL;
			cell.y = row.y;
			cell.w = SHI_CELL - 4.0f;
			cell.h = SHI_CELL - 4.0f;
			hot = UIK_MouseIn(&cell);
			UIK_FillRect(cell.x, cell.y, cell.w, cell.h, hot ? uik_theme.accentBg : cellBg);
			if (!shi.tried[n])
			{
				shi.tried[n] = qtrue;
				shi.shader[n] = trap_R_RegisterShaderNoMip(shi.names[n]);
			}
			if (shi.shader[n])
			{
				UIK_Image(shi.shader[n], cell.x + (cell.w - SHI_THUMB) * 0.5f, cell.y + 2.0f, SHI_THUMB, SHI_THUMB, NULL);
			}
			Q_strncpyz(label, base ? base + 1 : shi.names[n], sizeof(label));
			UIK_Text(cell.x + cell.w * 0.5f, cell.y + cell.h - 5.0f, label, UIK_TEXT_SMALL,
			         uik_theme.text, UIK_ALIGN_CENTER | UIK_VCENTER);
			UIK_TooltipArea(&cell, shi.names[n]);
			if (hot && UIK_MousePressed(0))
			{
				SHI_Pick(shi.names[n]);
			}
		}
	}
	UIK_EndPanel(&shi.panel);

	b.w = 90.0f;
	b.h = 20.0f;
	b.y = box.y + box.h - 28.0f;
	b.x = box.x + 12.0f;
	if (UIK_Button("WHITE", &b, UIK_TEXT_NORMAL))
	{
		SHI_Pick("white");
		return;
	}
	b.x += 96.0f;
	if (UIK_Button("NONE", &b, UIK_TEXT_NORMAL))
	{
		SHI_Pick(NULL);
		return;
	}
	b.x = box.x + box.w - 12.0f - b.w;
	if (UIK_Button("CANCEL", &b, UIK_TEXT_NORMAL))
	{
		shi.open = qfalse;
	}
}
