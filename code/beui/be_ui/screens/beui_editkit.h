/*
===========================================================================
beui_editkit.h - what the two HUD editors share

The SuperHUD editor (beui_shud_*.c) and notql's Quake Live HUD editor
(beui_qlhud_*.c) use the same grid, snapping, number cells, buttons and
picture picker, so they behave alike.

Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
===========================================================================
*/

#ifndef BEUI_EDITKIT_H
#define BEUI_EDITKIT_H

#include "../beui_local.h"
#include "../uikit/uik_private.h"

#define BEK_SNAP       4.0f     /* HUD units an edge is pulled from */
#define BEK_GRID_MAX   64

typedef struct
{
	int      size;     /* HUD units, 1 .. BEK_GRID_MAX */
	qboolean show;     /* shown and snapped to */
	qboolean snap;     /* to the screen, the other elements and the grid */
} bekGrid_t;

extern bekGrid_t bek_grid;

/* ui_hudGrid: size, negative when hidden; shared by both editors */
void     BEK_GridLoad(void);
void     BEK_GridSet(int size);
void     BEK_GridToggle(void);
float    BEK_GridLine(float v);              /* the grid line nearest to v */
qboolean BEK_GridSnaps(void);                /* while sizing: snap on, grid shown, no Alt */
/* lines of the 640 x 480 HUD space; toUi places a HUD rect on the menu */
void     BEK_DrawGrid(void (*toUi)(const uikRect_t* in, uikRect_t* out));
/* Grid N  -  +  Snap; returns the x after them */
float    BEK_GridChips(float x, float y);
/* G: grid on and off, [ ]: half and double */
void     BEK_GridKeys(void);

/* edge to target when nearer than *best */
void     BEK_Snap1(float edge, float target, float* best, float* delta, float* line);

/* small button at *x, which moves past it; qtrue on click */
qboolean BEK_Button(const char* label, float* x, float y);

/*
Number cell: a letter dragged sideways (Shift: ten times as fast) and a field typed into.
owner tells the element the cell belongs to; a value typed and left without Enter is
taken only while the same element is selected. qtrue with *out when the value changed.
*/
qboolean BEK_NumCell(uikId_t id, const char* letter, float value, qboolean has, const uikRect_t* r, float step,
                     float* out, int owner);
void     BEK_NumCellReset(void);

/* picture picker: built-in pictures and the player's own in hud/images/; name NULL: none */
typedef void (*bekPicked_t)(const char* name, void* user);
void     BEK_PickImageOpen(const char* title, bekPicked_t picked, void* user);
qboolean BEK_PickImageActive(void);
void     BEK_PickImageClose(void);
void     BEK_PickImageDraw(void);

#endif
