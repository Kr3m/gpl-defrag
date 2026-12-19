/*
NOTQ3L fuzz target: a pk3 (zip directory, local headers, inflate and the CRC) through unzip.c, as files.c reads it.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "../../engine/code/qcommon/unzip.h"
#include "fuzz.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static char path[64];
	static unsigned char buf[65536];
	unz_global_info gi;
	unz_file_info fi;
	char name[MAX_QPATH];
	unzFile z;
	FILE *f;
	unsigned long i;
	int n, total;

	if ( !path[0] )
		snprintf( path, sizeof( path ), "/tmp/notq3l-fuzz-pk3-%d.pk3", (int)getpid() );
	f = fopen( path, "wb" );
	if ( !f )
		return 0;
	fwrite( data, 1, size, f );
	fclose( f );

	z = unzOpen( path );
	if ( !z )
		return 0;
	if ( unzGetGlobalInfo( z, &gi ) == UNZ_OK && unzGoToFirstFile( z ) == UNZ_OK ) {
		for ( i = 0; i < gi.number_entry && i < 64; i++ ) {
			if ( unzGetCurrentFileInfo( z, &fi, name, sizeof( name ), NULL, 0, NULL, 0 ) != UNZ_OK )
				break;
			if ( unzOpenCurrentFile( z ) == UNZ_OK ) {
				total = 0;
				while ( ( n = unzReadCurrentFile( z, buf, sizeof( buf ) ) ) > 0 && total < ( 1 << 24 ) )
					total += n;
				unzCloseCurrentFile( z );
			}
			if ( unzGoToNextFile( z ) != UNZ_OK )
				break;
		}
	}
	unzClose( z );
	return 0;
}
