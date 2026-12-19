/*
NOTQ3L fuzz target: Steam's libraryfolders.vdf through install detection's tokenizer.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	char *text = malloc( size + 1 );
	char tok[MAX_OSPATH];
	const char *p = text;
	int i;

	memcpy( text, data, size );
	text[size] = 0;
	for ( i = 0; i < 100000 && FS_VdfToken( &p, tok, sizeof( tok ) ); i++ )
		;
	free( text );
	return 0;
}
