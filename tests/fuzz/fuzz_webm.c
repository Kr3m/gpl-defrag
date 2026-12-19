/*
NOTQ3L fuzz target: a WebM cinematic through nestegg, dav1d and Opus with cl_cin.c's settings and checks.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include <nestegg/nestegg.h>
#include <dav1d/dav1d.h>
#include <opus.h>
#include "fuzz.h"

#define MAX_PICTURE 4096

typedef struct { const uint8_t *p; size_t n, pos; } mem_t;

static int64_t M_Read( void *buf, size_t len, void *u ) {
	mem_t *m = u;
	if ( len > m->n - m->pos )
		len = m->n - m->pos;
	memcpy( buf, m->p + m->pos, len );
	m->pos += len;
	return (int64_t)len;
}

static int M_Seek( int64_t off, int whence, void *u ) {
	mem_t *m = u;
	int64_t to = whence == NESTEGG_SEEK_SET ? off : whence == NESTEGG_SEEK_CUR ? (int64_t)m->pos + off : (int64_t)m->n + off;
	if ( to < 0 || to > (int64_t)m->n )
		return -1;
	m->pos = (size_t)to;
	return 0;
}

static int64_t M_Tell( void *u ) { return (int64_t)( (mem_t *)u )->pos; }

static void NoFree( const uint8_t *buf, void *cookie ) { }

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	mem_t m = { data, size, 0 };
	nestegg_io io = { M_Read, M_Seek, M_Tell, &m };
	nestegg *demux;
	nestegg_video_params vp;
	nestegg_audio_params ap;
	nestegg_packet *pkt;
	Dav1dSettings s;
	Dav1dContext *av1 = NULL;
	OpusDecoder *opus = NULL;
	unsigned int tracks, t, video = ~0u, audio = ~0u, track, n, i;
	static opus_int16 pcm[5760 * 2];
	int packets;

	if ( nestegg_init( &demux, io, NULL, -1 ) != 0 )
		return 0;
	if ( nestegg_track_count( demux, &tracks ) == 0 ) {
		for ( t = 0; t < tracks; t++ ) {
			int type = nestegg_track_type( demux, t ), codec = nestegg_track_codec_id( demux, t );
			if ( video == ~0u && type == NESTEGG_TRACK_VIDEO && codec == NESTEGG_CODEC_AV1 && nestegg_track_video_params( demux, t, &vp ) == 0
				&& vp.width && vp.height && vp.width <= MAX_PICTURE && vp.height <= MAX_PICTURE )
				video = t;
			else if ( audio == ~0u && type == NESTEGG_TRACK_AUDIO && codec == NESTEGG_CODEC_OPUS
				&& nestegg_track_audio_params( demux, t, &ap ) == 0 && ap.channels >= 1 && ap.channels <= 2 ) {
				int err;
				opus = opus_decoder_create( 48000, (int)ap.channels, &err );
				if ( opus && err == OPUS_OK )
					audio = t;
			}
		}
	}
	if ( video != ~0u ) {
		dav1d_default_settings( &s );
		s.n_threads = 1;
		s.max_frame_delay = 1;
		s.frame_size_limit = MAX_PICTURE * MAX_PICTURE;
		s.logger.callback = NULL;
		if ( dav1d_open( &av1, &s ) != 0 )
			av1 = NULL;
	}
	for ( packets = 0; packets < 64 && nestegg_read_packet( demux, &pkt ) > 0; packets++ ) {
		if ( nestegg_packet_track( pkt, &track ) == 0 && nestegg_packet_count( pkt, &n ) == 0 ) {
			for ( i = 0; i < n; i++ ) {
				unsigned char *d;
				size_t len;
				if ( nestegg_packet_data( pkt, i, &d, &len ) != 0 )
					continue;
				if ( track == video && av1 ) {
					Dav1dData dd = { 0 };
					Dav1dPicture pic = { 0 };
					if ( dav1d_data_wrap( &dd, d, len, NoFree, NULL ) == 0 ) {
						while ( dd.sz ) {
							int r = dav1d_send_data( av1, &dd );
							if ( dav1d_get_picture( av1, &pic ) == 0 )
								dav1d_picture_unref( &pic );
							if ( r < 0 && r != DAV1D_ERR( EAGAIN ) )
								break;
						}
						dav1d_data_unref( &dd );
					}
				} else if ( track == audio && opus && len <= 1500 ) {
					opus_decode( opus, d, (opus_int32)len, pcm, 5760, 0 );
				}
			}
		}
		nestegg_free_packet( pkt );
	}
	if ( av1 )
		dav1d_close( &av1 );
	if ( opus )
		opus_decoder_destroy( opus );
	nestegg_destroy( demux );
	return 0;
}
