/*
NOTQ3L fuzz target: an Ogg Vorbis sound through libogg and libvorbis, as snd_codec_ogg.c decodes it.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <string.h>
#include <vorbis/vorbisfile.h>
#include "fuzz.h"

typedef struct { const uint8_t *p; size_t n, pos; } mem_t;

static size_t M_Read( void *ptr, size_t size, size_t nmemb, void *src ) {
	mem_t *m = src;
	size_t want = size * nmemb, left = m->n - m->pos;
	if ( want > left )
		want = left;
	memcpy( ptr, m->p + m->pos, want );
	m->pos += want;
	return size ? want / size : 0;
}

static int M_Seek( void *src, ogg_int64_t off, int whence ) {
	mem_t *m = src;
	ogg_int64_t to = whence == SEEK_SET ? off : whence == SEEK_CUR ? (ogg_int64_t)m->pos + off : (ogg_int64_t)m->n + off;
	if ( to < 0 || to > (ogg_int64_t)m->n )
		return -1;
	m->pos = (size_t)to;
	return 0;
}

static long M_Tell( void *src ) { return (long)( (mem_t *)src )->pos; }

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	ov_callbacks cb = { M_Read, M_Seek, NULL, M_Tell };
	mem_t m = { data, size, 0 };
	OggVorbis_File vf;
	char pcm[4096];
	int section, i;

	if ( ov_open_callbacks( &m, &vf, NULL, 0, cb ) != 0 )
		return 0;
	ov_info( &vf, -1 );
	ov_pcm_total( &vf, -1 );
	for ( i = 0; i < 4096; i++ ) {
		if ( ov_read( &vf, pcm, sizeof( pcm ), 0, 2, 1, &section ) <= 0 )
			break;
	}
	ov_clear( &vf );
	return 0;
}
