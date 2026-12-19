/*
NOTQ3L fuzz target: a TrueType font through tr_font.c's checks and stb_truetype, as a renderer registers it.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include "../../engine/code/renderercommon/tr_font.c"
#include "fuzz.h"

refimport_t ri;

void R_IssuePendingRenderCommands( void ) { }
qhandle_t RE_RegisterShaderNoMip( const char *name ) { return 1; }
qhandle_t R_RegisterFontImage( const char *name, byte *rgba, int width, int height ) { return 1; }

static void *Fz_Malloc( size_t n ) { return malloc( n ); }
static void QDECL Fz_Printf( printParm_t level, const char *fmt, ... ) { }

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static fontInfo_t font;

	ri.Malloc = Fz_Malloc;
	ri.Free = free;
	ri.Printf = Fz_Printf;
	ri.FS_ReadFile = FS_ReadFile;
	ri.FS_FreeFile = FS_FreeFile;
	fuzz_data = data;
	fuzz_size = size;
	R_RegisterTTF( "fonts/fuzz.ttf", 24, &font, "fonts/fuzz.ttf_24" );
	Fuzz_FreeFiles();
	return 0;
}
