/*
NOTQ3L fuzz targets: what the collision model loader needs beyond stubs.c.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"

static void *hunk[1 << 16];
static int hunkCount;

void *Hunk_Alloc( size_t size, ha_pref preference ) {
	void *p = calloc( 1, size ? size : 1 );
	if ( hunkCount < (int)( sizeof( hunk ) / sizeof( hunk[0] ) ) )
		hunk[hunkCount++] = p;
	return p;
}

void Fuzz_ResetHunk( void ) {
	while ( hunkCount > 0 )
		free( hunk[--hunkCount] );
}

static cvar_t dummy;

cvar_t *Cvar_Get( const char *name, const char *value, int flags ) {
	return &dummy;
}

void Cvar_SetDescription( cvar_t *var, const char *var_description ) { }
const char *Cvar_VariableString( const char *var_name ) { return ""; }
qboolean FS_Quake3MapsOnly( void ) { return qfalse; }
void BotDrawDebugPolygons( void ( *drawPoly )( int color, int numPoints, float *points ), int value ) { }

unsigned Com_BlockChecksum( const void *buffer, int length ) {
	unsigned h = 2166136261u;
	const unsigned char *p = buffer;
	while ( length-- > 0 )
		h = ( h ^ *p++ ) * 16777619u;
	return h;
}
