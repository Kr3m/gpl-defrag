/*
gpl-defrag fuzz target: the demo menu's scan of a file (code/beui/be_ui/shared/be_demoscan.c, be_msg.c): blocks,
gamestate, server commands and scoreboards of Quake 3, CPMA and Quake Live demos. Given the paths of real demos it
prints what the menu's card shows of each.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../code/beui/qcommon/q_shared.h"
#include "../../code/beui/game/bg_public.h"
#include "../../code/beui/be_ui/shared/be_demoscan.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size );

static const uint8_t	*file;
static size_t			file_size, file_pos;

int trap_Milliseconds( void ) {
	return 0;
}

int trap_FS_FOpenFile( const char *qpath, fileHandle_t *f, fsMode_t mode ) {
	*f = 1;
	file_pos = 0;
	return (int)file_size;
}

void trap_FS_Read( void *buffer, int len, fileHandle_t f ) {
	if ( len < 0 || (size_t)len > file_size - file_pos ) {
		abort();
	}
	memcpy( buffer, file + file_pos, len );
	file_pos += len;
}

void trap_FS_FCloseFile( fileHandle_t f ) {
}

void QDECL Com_Error( int level, const char *fmt, ... ) {
	abort();
}

void QDECL Com_Printf( const char *fmt, ... ) {
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	const bdsInfo_t	*info;
	int				i;

	file = data;
	file_size = size;
	BDS_Begin( "demos/fuzz", BDS_INFO );
	while ( BDS_Tick( 1000 ) == BDS_RUNNING ) {
	}
	info = BDS_Info();
	if ( getenv( "DEMOSCAN_PRINT" ) ) {
		printf( "map %s, gametype %d, limits %d/%d/%d, recorded by %d, %d s, red %d blue %d\n", info->map, info->gametype,
			info->timelimit, info->fraglimit, info->capturelimit, info->clientNum,
			( info->lastTime - info->firstTime ) / 1000, info->teamScore[0], info->teamScore[1] );
		for ( i = 0 ; i < MAX_CLIENTS ; i++ ) {
			if ( info->players[i].valid ) {
				printf( "  %2d team %d score %d%s\n", i, info->players[i].team, info->players[i].score,
					info->players[i].scored ? "" : " (none sent)" );
			}
		}
	}
	BDS_Stop();
	return 0;
}
