/*
gpl-defrag fuzz target (from NOTQ3L): a SuperHUD config through the HUD editor's document (load, edit, undo, reload).
The input is the config, then after a NUL byte the edits to make.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../code/beui/be_ui/screens/beui_shud.h"
#include "fuzz.h"

static const char *values[] = {
	"", "0", "1", "-1", "12.5", "0 0 64 32", "1 1 1 1", "T", "E", "I", "L", "C", "R", "\"white\"",
	"\"a;b}c#\"", "styled1", "\"%s\"", "99999999 -99999999", "{", "}", ";", "#", "\n", "\"\"", "1 2 3 4 5 6 7 8"
};

static void Check( void ) {
	char out[1024];
	qboolean inh;
	int i, p;

	for ( i = 0; i < shd.numElems; i++ ) {
		SHD_ElemName( i, out, sizeof( out ) );
		SHD_Copy( i, out, sizeof( out ) );
		for ( p = 0; p < SHP_COUNT; p++ ) {
			SHD_Own( i, p, out, sizeof( out ) );
			SHD_Get( i, p, out, sizeof( out ), &inh );
		}
	}
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static char text[SHD_TEXT_MAX + 1];
	static char copy[SHD_TEXT_MAX + 1];
	const uint8_t *ops, *end = data + size;
	size_t len;
	float f[8];

	ops = memchr( data, 0, size );
	len = ops ? (size_t)( ops - data ) : size;
	ops = ops ? ops + 1 : end;
	if ( len > SHD_TEXT_MAX ) {
		return 0;
	}
	memcpy( text, data, len );
	text[len] = '\0';
	if ( !SHD_Load( text, (int)len ) ) {
		return 0;
	}
	Check();

	while ( ops + 3 <= end ) {
		int elem = shd.numElems ? ops[1] % shd.numElems : 0;
		int arg = ops[2];
		const char *v = values[arg % ARRAY_LEN( values )];

		switch ( ops[0] % 12 ) {
		case 0: if ( shd.numElems ) SHD_Set( elem, arg % SHP_COUNT, v, ops[0] >> 4 ); break;
		case 1: if ( shd.numElems ) SHD_Unset( elem, arg % SHP_COUNT, 0 ); break;
		case 2: SHD_Add( shm_numElems ? arg % shm_numElems : 0, shd.numElems ? elem : -1, "rect 0 0 10 10;", 0 ); break;
		case 3: SHD_AddText( v, shd.numElems ? elem : -1, 0 ); break;
		case 4: if ( shd.numElems ) SHD_Duplicate( elem, 0 ); break;
		case 5: if ( shd.numElems ) SHD_Delete( elem, 0 ); break;
		case 6: if ( shd.numElems ) SHD_Enable( elem, arg & 1, 0 ); break;
		case 7: SHD_Undo(); break;
		case 8: SHD_Redo(); break;
		case 9: SHD_UndoBreak(); break;
		case 10: SHD_Floats( v, f, 1 + arg % 8 ); SHD_StringOk( v ); break;
		default: SHD_Num( (float)( (int8_t)arg ) / 7.0f, copy, sizeof( copy ) ); break;
		}
		ops += 3;
	}
	Check();

	/* what the editor writes must load again */
	len = (size_t)shd.len;
	memcpy( copy, shd.text, len );
	copy[len] = '\0';
	if ( !SHD_Load( copy, (int)len ) ) {
		abort();
	}
	Check();
	return 0;
}
