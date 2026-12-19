/*
NOTQ3L fuzz target: a RoQ file through the decoder, chunk by chunk as cl_cin.c feeds it.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include "../../engine/code/client/cl_roq.h"
#include "fuzz.h"

int LLVMFuzzerTestOneInput( const uint8_t *buf, size_t len ) {
	static int16_t pcm[ROQ_MAX_CHUNK];
	roq_t *r = calloc( 1, sizeof( *r ) );
	size_t pos = ROQ_CHUNK_HEADER;
	unsigned id, arg;
	uint32_t size;
	int res, n, ch;

	if ( len >= ROQ_CHUNK_HEADER ) {
		while ( len - pos >= ROQ_CHUNK_HEADER ) {
			RoQ_ParseChunkHeader( buf + pos, &id, &size, &arg );
			pos += ROQ_CHUNK_HEADER;
			if ( size > ROQ_MAX_CHUNK || size > len - pos )
				break;
			n = ch = 0;
			res = RoQ_Chunk( r, id, arg, buf + pos, size, pcm, &n, &ch );
			pos += size;
			if ( res == ROQ_GOT_INFO ) {
				free( r->pic[0] );
				free( r->pic[1] );
				r->pic[0] = calloc( (size_t)r->width * r->height, 4 );
				r->pic[1] = calloc( (size_t)r->width * r->height, 4 );
			}
			if ( res == ROQ_GOT_FRAME )
				(void)RoQ_Picture( r );
		}
	}
	free( r->pic[0] );
	free( r->pic[1] );
	free( r );
	return 0;
}
