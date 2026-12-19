/*
NOTQ3L fuzz targets: the engine functions the parsers call, on the C library.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

jmp_buf fuzz_drop;

void NORETURN QDECL Com_Error( errorParm_t level, const char *fmt, ... ) {
	longjmp( fuzz_drop, 1 );
}

void QDECL Com_Printf( const char *fmt, ... ) { }
void QDECL Com_DPrintf( const char *fmt, ... ) { }

#undef Z_Malloc
#undef S_Malloc
void *Z_MallocDebug( size_t size, const char *label, const char *file, int line ) { return calloc( 1, size ); }
void *S_MallocDebug( size_t size, const char *label, const char *file, int line ) { return calloc( 1, size ); }
void *Z_Malloc( size_t size ) { return calloc( 1, size ); }
void *S_Malloc( size_t size ) { return calloc( 1, size ); }
void Z_Free( void *ptr ) { free( ptr ); }
// an ERR_DROP leaves temp hunk memory to the next Hunk_ClearTempMemory; Fuzz_FreeFiles stands in for it
static void *fuzz_temp[16];

void *Hunk_AllocateTempMemory( size_t size ) {
	int i;

	for ( i = 0; i < 16 && fuzz_temp[i]; i++ )
		;
	if ( i == 16 )
		abort();
	return fuzz_temp[i] = calloc( 1, size );
}

void Hunk_FreeTempMemory( void *buf ) {
	int i;

	for ( i = 0; i < 16; i++ )
		if ( fuzz_temp[i] == buf )
			fuzz_temp[i] = NULL;
	free( buf );
}

FILE *Sys_FOpen( const char *ospath, const char *mode ) { return fopen( ospath, mode ); }

const uint8_t *fuzz_data;
size_t fuzz_size;

// the engine reads files into temp hunk memory, which an ERR_DROP reclaims; here the open one is kept to free
static void *fuzz_file;

// every file read returns the fuzz input
int FS_ReadFile( const char *qpath, void **buffer ) {
	byte *b;

	if ( !buffer )
		return (int)fuzz_size;
	Fuzz_FreeFiles();
	b = malloc( fuzz_size + 1 );
	memcpy( b, fuzz_data, fuzz_size );
	b[fuzz_size] = 0;
	*buffer = fuzz_file = b;
	return (int)fuzz_size;
}

void FS_FreeFile( void *buffer ) {
	if ( buffer == fuzz_file )
		fuzz_file = NULL;
	free( buffer );
}

void Fuzz_FreeFiles( void ) {
	int i;

	free( fuzz_file );
	fuzz_file = NULL;
	for ( i = 0; i < 16; i++ ) {
		free( fuzz_temp[i] );
		fuzz_temp[i] = NULL;
	}
}

void FS_WriteFile( const char *qpath, const void *buffer, int size ) { }
