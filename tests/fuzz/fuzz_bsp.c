/*
NOTQ3L fuzz target: a map (BSP 46 or 47) through the collision model loader, as a server loads it.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

void Fuzz_ResetHunk( void );

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	int checksum;

	fuzz_data = data;
	fuzz_size = size;
	if ( setjmp( fuzz_drop ) == 0 )
		CM_LoadMap( "maps/fuzz.bsp", qfalse, &checksum );
	CM_ClearMap();
	Fuzz_FreeFiles();
	Fuzz_ResetHunk();
	return 0;
}
