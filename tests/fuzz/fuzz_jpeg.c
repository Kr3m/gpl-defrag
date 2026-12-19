/*
NOTQ3L fuzz target: a JPEG through the client's loader (cl_jpeg.c and libjpeg).
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

void CL_LoadJPG( const char *filename, unsigned char **pic, int *width, int *height );

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	unsigned char *pic = NULL;
	int w = 0, h = 0;

	fuzz_data = data;
	fuzz_size = size;
	if ( setjmp( fuzz_drop ) == 0 )
		CL_LoadJPG( "fuzz.jpg", &pic, &w, &h );
	Z_Free( pic );
	Fuzz_FreeFiles();
	return 0;
}
