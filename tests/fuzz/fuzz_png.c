/*
NOTQ3L fuzz target: a PNG through the renderers' loader (chunks, puff inflate, filters, interlacing).
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/renderercommon/tr_public.h"
#include "fuzz.h"

refimport_t ri;

void R_LoadPNG( const char *name, byte **pic, int *width, int *height );
int FS_ReadFile( const char *qpath, void **buffer );
void FS_FreeFile( void *buffer );

static void *Fz_Malloc( size_t n ) { return malloc( n ); }
static void QDECL Fz_Printf( printParm_t level, const char *fmt, ... ) { }

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	byte *pic = NULL;
	int w = 0, h = 0;

	ri.Malloc = Fz_Malloc;
	ri.Free = free;
	ri.Printf = Fz_Printf;
	ri.FS_ReadFile = FS_ReadFile;
	ri.FS_FreeFile = FS_FreeFile;
	fuzz_data = data;
	fuzz_size = size;
	R_LoadPNG( "fuzz.png", &pic, &w, &h );
	free( pic );
	Fuzz_FreeFiles();
	return 0;
}
