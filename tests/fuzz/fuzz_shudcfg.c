/*
gpl-defrag fuzz target: a SuperHUD config (hud/<name>.cfg) through the cgame's own loader, as the game reads it,
twice (the second load replaces the first, as reloadHUD does). The whole native cgame is linked; the engine's side
of each syscall is stood in for here: every file read returns the fuzz input, and an error (CG_Error) is a finding.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "../../code/cgame/cg_local.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size );
void dllEntry( dllSyscall_t syscallptr );
qboolean CG_SHUDLoadConfigPath( const char *superhudFilename, qboolean silent );

static const uint8_t *fuzz_data;
static size_t fuzz_size;

static size_t fuzz_pos;
static int fuzz_open;

static intptr_t QDECL Fuzz_Syscall( intptr_t cmd, ... ) {
	va_list ap;
	intptr_t a[4];
	int i;

	va_start( ap, cmd );
	for ( i = 0; i < 4; i++ ) {
		a[i] = va_arg( ap, intptr_t );
	}
	va_end( ap );

	switch ( cmd ) {
	case CG_ERROR:
		/* in the game this drops the cgame; while loading a HUD file only running out of memory gets here,
		   which a file this size must not do */
		fprintf( stderr, "CG_Error: %s", (const char *)a[0] );
		abort();
	case CG_FS_FOPENFILE:
		if ( fuzz_open ) {
			abort();	/* the loader never opens a second file before closing the first */
		}
		fuzz_open = 1;
		fuzz_pos = 0;
		*(fileHandle_t *)a[1] = 1;
		return (intptr_t)fuzz_size;
	case CG_FS_READ: {
		size_t len = (size_t)(int)a[1];

		if ( !fuzz_open || (int)a[1] < 0 || len > fuzz_size - fuzz_pos ) {
			abort();	/* read past what FOpenFile said the file holds */
		}
		memcpy( (void *)a[0], fuzz_data + fuzz_pos, len );
		fuzz_pos += len;
		return 0;
	}
	case CG_FS_FCLOSEFILE:
		fuzz_open = 0;
		return 0;
	case CG_MEMSET:
		return (intptr_t)memset( (void *)a[0], (int)a[1], (size_t)a[2] );
	case CG_MEMCPY:
		return (intptr_t)memcpy( (void *)a[0], (const void *)a[1], (size_t)a[2] );
	case CG_STRNCPY:
		return (intptr_t)strncpy( (char *)a[0], (const char *)a[1], (size_t)a[2] );
	case CG_CVAR_VARIABLESTRINGBUFFER:
		if ( a[2] > 0 ) {
			*(char *)a[1] = '\0';
		}
		return 0;
	default:
		return 0;
	}
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static qboolean ready;

	if ( size > 1 << 20 ) {
		return 0;
	}
	if ( !ready ) {
		dllEntry( Fuzz_Syscall );
		Com_InitZoneMemory();
		ready = qtrue;
	}
	fuzz_data = data;
	fuzz_size = size;
	fuzz_open = 0;
	CG_SHUDLoadConfigPath( "hud/fuzz.cfg", qtrue );
	CG_SHUDLoadConfigPath( "hud/fuzz.cfg", qtrue );
	return 0;
}
