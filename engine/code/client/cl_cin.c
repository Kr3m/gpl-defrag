/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

/*****************************************************************************
 * name:		cl_cin.c
 *
 * desc:		video and cinematic playback
 *
 * NOTQ3L: WebM with AV1 video (dav1d) and an optional Opus track, and RoQ
 * when built with USE_ROQ. Whatever extension is asked for, "name.webm"
 * plays when it exists, else "name.roq" (or "name.RoQ").
 *
 *****************************************************************************/

#include "client.h"
#include "snd_local.h"

#include <nestegg/nestegg.h>
#include <dav1d/dav1d.h>
#include <opus.h>

#ifdef USE_ROQ
#include "cl_roq.h"
#endif

#define CIN_MAX_PICTURE		4096	// larger pictures are refused
#define CIN_MAX_TEXTURE		2048	// the texture cap; larger pictures are scaled down to fit
#define CIN_OPUS_RATE		48000
#define CIN_OPUS_MAX_FRAME	5760	// 120 ms at 48 kHz
#define CIN_DECODE_THREADS	4
#define CIN_MAX_CATCHUP		8		// pictures decoded in one frame before the video slips instead
#define CIN_QUEUE			96		// packets or chunks read ahead for their sound
#define CIN_SOUND_LEAD		4		// keep 1/n s of sound ahead of what the mixer has painted

#ifdef USE_ROQ
typedef struct {
	unsigned			id, arg;
	uint32_t			size;
	byte				*data;
} roqChunk_t;
#endif

typedef struct {
	char				fileName[MAX_OSPATH];
	fileHandle_t		iFile;
	int64_t				fileSize, filePos;
	int					xpos, ypos, width, height;
	qboolean			looping, holdAtEnd, dirty, alterGameState, silent, shader;
	e_status			status;
	int					startTime;
	int					lastTime;
	int					playonwalls;

	nestegg				*demux;
	unsigned int		videoTrack, audioTrack;
	qboolean			hasAudio;
	Dav1dContext		*av1;
	Dav1dData			data;			// sent in part, the rest waits
	OpusDecoder			*opus;
	int					audioChannels;
	int					audioSkip;		// Opus pre-skip still to drop, in samples
	int64_t				resPos;
	qboolean			soundStarted;
	short				resLast[2];
	Dav1dData			queue[CIN_QUEUE];	// video read ahead of its picture, so the sound is ahead of the mixer
	int					queueHead, queueCount;
	qboolean			demuxDone;
	Dav1dPicture		pending;		// decoded, not yet due
	qboolean			hasPending;
	int					frames;			// frames shown, 0 before the first

	byte				*buf;			// cols x rows RGBA
	int					cols, rows;

#ifdef USE_ROQ
	qboolean			isRoq;
	roq_t				*roq;
	byte				*chunk;
	int16_t				*pcm;
	uint32_t			chunkMax;		// bytes chunk holds, samples pcm holds
	int					roqFps;
	roqChunk_t			roqQueue[CIN_QUEUE];
	int					roqQueueCount;
	qboolean			roqReadFailed;
#endif
} cin_cache;

static cin_cache		cinTable[MAX_VIDEO_HANDLES];
static int				CL_handle = -1;

extern int				CL_ScaledMilliseconds( void );

static void CIN_Shutdown( int handle );
static void CIN_CloseStreams( cin_cache *c );
static qboolean CIN_OpenStreams( cin_cache *c, qboolean wantAudio, int *width, int *height );
#ifdef USE_ROQ
static void CIN_RoQFillSound( cin_cache *c );
#endif


void CIN_CloseAllVideos( void ) {
	int		i;

	for ( i = 0 ; i < MAX_VIDEO_HANDLES ; i++ ) {
		if ( cinTable[i].fileName[0] != '\0' ) {
			CIN_StopCinematic( i );
		}
	}
}


static int CIN_HandleForVideo( void ) {
	int		i;

	for ( i = 0 ; i < MAX_VIDEO_HANDLES ; i++ ) {
		if ( cinTable[i].fileName[0] == '\0' ) {
			return i;
		}
	}
	Com_Error( ERR_DROP, "CIN_HandleForVideo: none free" );
	return -1;
}


// the picture's own size, scaled down evenly when a side is over the renderer's limit
static void CIN_TextureSize( cin_cache *c, int w, int h ) {
	int max = re.GetConfig()->maxTextureSize;

	if ( max <= 0 || max > CIN_MAX_TEXTURE )
		max = CIN_MAX_TEXTURE;
	if ( w > max || h > max ) {
		if ( w >= h ) {
			h = (int)( (int64_t)h * max / w );
			w = max;
		} else {
			w = (int)( (int64_t)w * max / h );
			h = max;
		}
	}
	c->cols = w < 1 ? 1 : w;
	c->rows = h < 1 ? 1 : h;
}


static int64_t CIN_IoRead( void *buffer, size_t length, void *userdata ) {
	cin_cache	*c = userdata;
	int64_t		left = c->fileSize - c->filePos;
	int			n;

	if ( left <= 0 )
		return 0;
	if ( (int64_t)length > left )
		length = (size_t)left;
	if ( length > 0x100000 )
		length = 0x100000;
	n = FS_Read( buffer, (int)length, c->iFile );
	if ( n <= 0 )
		return n < 0 ? -1 : 0;
	c->filePos += n;
	return n;
}


static int CIN_IoSeek( int64_t offset, int whence, void *userdata ) {
	cin_cache	*c = userdata;
	int64_t		to;

	switch ( whence ) {
	case NESTEGG_SEEK_SET: to = offset; break;
	case NESTEGG_SEEK_CUR: to = c->filePos + offset; break;
	case NESTEGG_SEEK_END: to = c->fileSize + offset; break;
	default: return -1;
	}
	if ( to < 0 || to > c->fileSize )
		return -1;
	if ( FS_Seek( c->iFile, (long)to, FS_SEEK_SET ) < 0 )
		return -1;
	c->filePos = to;
	return 0;
}


static int64_t CIN_IoTell( void *userdata ) {
	return ((cin_cache *)userdata)->filePos;
}


/*
==================
CIN_Resample

Opus's 48 kHz to the mixer's rate, linear, with the position carried from
packet to packet in exact steps (the mixer's own resampling is nearest).
resPos counts 1/dma.speed input samples from the previous packet's last one.
==================
*/
static int CIN_Resample( cin_cache *c, const short *in, int n, int channels, short *out, int max ) {
	int64_t		pos = c->resPos;
	const int64_t	end = (int64_t)n * dma.speed;
	int			count = 0, k;

	for ( ; count < max && pos < end; pos += CIN_OPUS_RATE, count++ ) {
		const int i = (int)( pos / dma.speed ) - 1;
		const int frac = (int)( ( pos % dma.speed ) * 65536 / dma.speed );

		for ( k = 0; k < channels; k++ ) {
			const int a = i < 0 ? c->resLast[k] : in[i * channels + k];
			const int b = in[( i + 1 ) * channels + k];
			out[count * channels + k] = (short)( a + ( ( ( b - a ) * frac ) >> 16 ) );
		}
	}
	c->resPos = pos - end;
	for ( k = 0; k < channels; k++ )
		c->resLast[k] = in[( n - 1 ) * channels + k];
	return count;
}


static void CIN_DecodeAudio( cin_cache *c, const unsigned char *data, size_t len ) {
	static short	pcm[CIN_OPUS_MAX_FRAME * 2], out[CIN_OPUS_MAX_FRAME * 2 * 4 + 8];
	int				n, skip;

	if ( !c->opus || len == 0 || len > 0x7fffffff )
		return;
	n = opus_decode( c->opus, data, (opus_int32)len, pcm, CIN_OPUS_MAX_FRAME, 0 );
	if ( n <= 0 )
		return;
	skip = c->audioSkip < n ? c->audioSkip : n;
	c->audioSkip -= skip;
	if ( n <= skip )
		return;
	if ( dma.speed >= CIN_OPUS_RATE / 4 && dma.speed <= CIN_OPUS_RATE * 4 && dma.speed != CIN_OPUS_RATE ) {
		int m = CIN_Resample( c, pcm + skip * c->audioChannels, n - skip, c->audioChannels, out, CIN_OPUS_MAX_FRAME * 4 + 4 );
		S_RawSamples( m, dma.speed, 2, c->audioChannels, (byte *)out, s_volume->value );
	} else {
		S_RawSamples( n - skip, CIN_OPUS_RATE, 2, c->audioChannels, (byte *)( pcm + skip * c->audioChannels ), s_volume->value );
	}
}


/*
==================
CIN_ReadPacket

Reads up to the next video packet into out, decoding audio met on the way;
false at the end of the file or on a broken one.
==================
*/
static qboolean CIN_ReadPacket( cin_cache *c, Dav1dData *out ) {
	nestegg_packet	*pkt;
	unsigned int	track, count, i;
	uint64_t		ts;
	unsigned char	*data;
	size_t			len, total;
	uint8_t			*p;

	while ( !c->demuxDone ) {
		if ( nestegg_read_packet( c->demux, &pkt ) <= 0 ) {
			c->demuxDone = qtrue;
			break;
		}
		if ( nestegg_packet_track( pkt, &track ) != 0 || nestegg_packet_count( pkt, &count ) != 0 ) {
			nestegg_free_packet( pkt );
			continue;
		}
		if ( c->hasAudio && track == c->audioTrack ) {
			for ( i = 0; i < count; i++ ) {
				if ( nestegg_packet_data( pkt, i, &data, &len ) == 0 )
					CIN_DecodeAudio( c, data, len );
			}
			nestegg_free_packet( pkt );
			continue;
		}
		if ( track != c->videoTrack || nestegg_packet_tstamp( pkt, &ts ) != 0 ) {
			nestegg_free_packet( pkt );
			continue;
		}

		// laced frames are one temporal unit's OBUs back to back
		total = 0;
		for ( i = 0; i < count; i++ ) {
			if ( nestegg_packet_data( pkt, i, &data, &len ) == 0 && len <= 0x4000000 - total )
				total += len;
		}
		if ( total == 0 || !( p = dav1d_data_create( out, total ) ) ) {
			nestegg_free_packet( pkt );
			continue;
		}
		total = 0;
		for ( i = 0; i < count; i++ ) {
			if ( nestegg_packet_data( pkt, i, &data, &len ) == 0 && len <= out->sz - total ) {
				memcpy( p + total, data, len );
				total += len;
			}
		}
		out->m.timestamp = (int64_t)( ts / 1000000 );	// ms
		nestegg_free_packet( pkt );
		return qtrue;
	}
	return qfalse;
}


// true while the sound is short of what the mixer is about to paint, with room left in its buffer
static qboolean CIN_WantSound( void ) {
	if ( !dma.speed )
		return qfalse;
	return s_rawend - s_paintedtime < dma.speed / CIN_SOUND_LEAD
		&& s_rawend - s_soundtime < MAX_RAW_SAMPLES - CIN_OPUS_MAX_FRAME * 2;
}


/*
==================
CIN_SoundStart

The mixer has painted s_mixAhead already: the sound starts past that and
the picture waits as long, so they stay together. Milliseconds of wait.
==================
*/
static int CIN_SoundStart( cin_cache *c ) {
	int start;

	if ( c->silent || !dma.speed )
		return 0;
	start = s_paintedtime - s_soundtime;
	if ( start < 0 )
		start = 0;
	start += dma.speed / 50;
	if ( s_rawend - s_soundtime < start )
		s_rawend = s_soundtime + start;
	return (int)( (int64_t)( s_rawend - s_soundtime ) * 1000 / dma.speed );
}


/*
==================
CIN_FillSound

Places the sound past what the mixer has painted the first time, and again
after a stall left it behind, moving the picture by as much; then reads
ahead until enough sound is waiting.
==================
*/
static void CIN_FillSound( cin_cache *c ) {
	int behind;

	if ( !c->hasAudio || c->silent || !dma.speed )
		return;
	if ( !c->soundStarted ) {
		c->soundStarted = qtrue;
		S_Update( 0 );	// the mixer's clock may be stale after loading, as at startup
		c->startTime += CIN_SoundStart( c );
	} else if ( ( behind = s_paintedtime - s_rawend ) > 0 && !c->demuxDone
#ifdef USE_ROQ
		&& !c->roqReadFailed
#endif
		) {
		s_rawend = s_paintedtime + dma.speed / 50;
		c->startTime += (int)( (int64_t)( behind + dma.speed / 50 ) * 1000 / dma.speed );
	}
#ifdef USE_ROQ
	if ( c->isRoq ) {
		if ( !c->roqReadFailed )
			CIN_RoQFillSound( c );
		return;
	}
#endif
	while ( !c->demuxDone && c->queueCount < CIN_QUEUE && CIN_WantSound() ) {
		Dav1dData *d = &c->queue[( c->queueHead + c->queueCount ) % CIN_QUEUE];

		Com_Memset( d, 0, sizeof( *d ) );
		if ( CIN_ReadPacket( c, d ) )
			c->queueCount++;
	}
}


static qboolean CIN_ReadVideo( cin_cache *c ) {
	if ( c->queueCount ) {
		c->data = c->queue[c->queueHead];
		Com_Memset( &c->queue[c->queueHead], 0, sizeof( c->queue[0] ) );
		c->queueHead = ( c->queueHead + 1 ) % CIN_QUEUE;
		c->queueCount--;
		return qtrue;
	}
	return CIN_ReadPacket( c, &c->data );
}


/*
==================
CIN_NextPicture

The next decoded picture into c->pending; false at the end of the stream.
==================
*/
static qboolean CIN_NextPicture( cin_cache *c ) {
	int r;

	while ( !c->hasPending ) {
		Com_Memset( &c->pending, 0, sizeof( c->pending ) );
		r = dav1d_get_picture( c->av1, &c->pending );
		if ( r == 0 ) {
			c->hasPending = qtrue;
			break;
		}
		if ( r != DAV1D_ERR( EAGAIN ) )
			return qfalse;
		if ( c->data.sz == 0 && !CIN_ReadVideo( c ) )
			return qfalse;		// dav1d has handed out all it held
		r = dav1d_send_data( c->av1, &c->data );
		if ( r != 0 && r != DAV1D_ERR( EAGAIN ) )
			dav1d_data_unref( &c->data );	// a broken packet: skip it
	}
	return qtrue;
}


static void CIN_ConvertFrame( cin_cache *c, const Dav1dPicture *pic ) {
	const int	pw = pic->p.w, ph = pic->p.h;
	const int	hdec = pic->p.layout == DAV1D_PIXEL_LAYOUT_I420 || pic->p.layout == DAV1D_PIXEL_LAYOUT_I422;
	const int	vdec = pic->p.layout == DAV1D_PIXEL_LAYOUT_I420;
	const int	gray = pic->p.layout == DAV1D_PIXEL_LAYOUT_I400;
	const int	stepX = ( pw << 16 ) / c->cols, stepY = ( ph << 16 ) / c->rows;
	const int	full = pic->seq_hdr && pic->seq_hdr->color_range;
	const int	bt709 = pic->seq_hdr && pic->seq_hdr->mtrx == DAV1D_MC_BT709;
	// 8.8 fixed point; studio or full range, BT.601 or BT.709
	const int	ky = full ? 256 : 298, yoff = full ? 0 : 16;
	const int	kcr = bt709 ? ( full ? 403 : 459 ) : ( full ? 359 : 409 );
	const int	kcbg = bt709 ? ( full ? 48 : 55 ) : ( full ? 88 : 100 );
	const int	kcrg = bt709 ? ( full ? 120 : 136 ) : ( full ? 183 : 208 );
	const int	kcb = bt709 ? ( full ? 475 : 541 ) : ( full ? 454 : 516 );
	int			x, y;

	for ( y = 0; y < c->rows; y++ ) {
		const int sy = ( y * stepY ) >> 16;
		const uint8_t *yl = (const uint8_t *)pic->data[0] + (ptrdiff_t)sy * pic->stride[0];
		const uint8_t *bl = gray ? NULL : (const uint8_t *)pic->data[1] + (ptrdiff_t)( sy >> vdec ) * pic->stride[1];
		const uint8_t *rl = gray ? NULL : (const uint8_t *)pic->data[2] + (ptrdiff_t)( sy >> vdec ) * pic->stride[1];
		byte *o = c->buf + (size_t)y * c->cols * 4;

		for ( x = 0; x < c->cols; x++, o += 4 ) {
			const int sx = ( x * stepX ) >> 16;
			const int l = ky * ( yl[sx] - yoff );
			const int cb = gray ? 0 : bl[sx >> hdec] - 128;
			const int cr = gray ? 0 : rl[sx >> hdec] - 128;
			int r = ( l + kcr * cr + 128 ) >> 8;
			int g = ( l - kcbg * cb - kcrg * cr + 128 ) >> 8;
			int b = ( l + kcb * cb + 128 ) >> 8;

			o[0] = (byte)( r < 0 ? 0 : r > 255 ? 255 : r );
			o[1] = (byte)( g < 0 ? 0 : g > 255 ? 255 : g );
			o[2] = (byte)( b < 0 ? 0 : b > 255 ? 255 : b );
			o[3] = 255;
		}
	}
	c->dirty = qtrue;
}


#ifdef USE_ROQ
static void CIN_ScaleRoQ( cin_cache *c, const byte *pic ) {
	const int	w = c->roq->width, h = c->roq->height;
	const int	stepX = ( w << 16 ) / c->cols, stepY = ( h << 16 ) / c->rows;
	int			x, y;

	if ( w == c->cols && h == c->rows ) {
		Com_Memcpy( c->buf, pic, (size_t)w * h * 4 );
	} else {
		for ( y = 0; y < c->rows; y++ ) {
			const uint32_t *in = (const uint32_t *)( pic + (size_t)( ( y * stepY ) >> 16 ) * w * 4 );
			uint32_t *o = (uint32_t *)( c->buf + (size_t)y * c->cols * 4 );

			for ( x = 0; x < c->cols; x++ )
				o[x] = in[( x * stepX ) >> 16];
		}
	}
	c->dirty = qtrue;
}


static void CIN_CloseRoQ( cin_cache *c ) {
	if ( c->roq ) {
		if ( c->roq->pic[0] )
			Z_Free( c->roq->pic[0] );
		if ( c->roq->pic[1] )
			Z_Free( c->roq->pic[1] );
		Z_Free( c->roq );
		c->roq = NULL;
	}
	if ( c->chunk ) {
		Z_Free( c->chunk );
		c->chunk = NULL;
	}
	if ( c->pcm ) {
		Z_Free( c->pcm );
		c->pcm = NULL;
	}
	c->chunkMax = 0;
	while ( c->roqQueueCount ) {
		free( c->roqQueue[c->queueHead].data );
		c->roqQueue[c->queueHead].data = NULL;
		c->queueHead = ( c->queueHead + 1 ) % CIN_QUEUE;
		c->roqQueueCount--;
	}
	c->roqReadFailed = qfalse;
}


/*
==================
CIN_RoQChunk

Reads and decodes the next chunk; the result of RoQ_Chunk, ROQ_ERROR at the
end of the file.
==================
*/
static int CIN_RoQDecode( cin_cache *c, unsigned id, unsigned arg, const byte *data, uint32_t size ) {
	int res, samples = 0, channels = 0;

	res = RoQ_Chunk( c->roq, id, arg, data, size, c->silent ? NULL : c->pcm, &samples, &channels );
	if ( res == ROQ_GOT_INFO ) {
		c->roq->pic[0] = Z_Malloc( c->roq->width * c->roq->height * 4 );
		c->roq->pic[1] = Z_Malloc( c->roq->width * c->roq->height * 4 );
	} else if ( res == ROQ_GOT_AUDIO && samples > 0 ) {
		S_RawSamples( samples, ROQ_AUDIO_RATE, 2, channels, (byte *)c->pcm, s_volume->value );
	} else if ( res == ROQ_ERROR ) {
		Com_DPrintf( "%s: bad chunk %04x\n", c->fileName, id );
	}
	return res;
}


// the next chunk of the file into c->chunk; false at the end or on a broken file
static qboolean CIN_RoQRead( cin_cache *c, unsigned *id, unsigned *arg, uint32_t *size ) {
	byte head[ROQ_CHUNK_HEADER];

	if ( c->fileSize - c->filePos < ROQ_CHUNK_HEADER || FS_Read( head, sizeof( head ), c->iFile ) != sizeof( head ) )
		return qfalse;
	c->filePos += ROQ_CHUNK_HEADER;
	RoQ_ParseChunkHeader( head, id, size, arg );
	if ( *size > ROQ_MAX_CHUNK || *size > c->fileSize - c->filePos ) {
		Com_DPrintf( "%s: chunk %04x of %u bytes past the end\n", c->fileName, *id, *size );
		return qfalse;
	}
	if ( *size > c->chunkMax ) {
		uint32_t n = *size < 0x10000 ? 0x10000 : *size;

		if ( c->chunk )
			Z_Free( c->chunk );
		if ( c->pcm )
			Z_Free( c->pcm );
		c->chunk = Z_Malloc( n );
		c->pcm = Z_Malloc( n * sizeof( int16_t ) );
		c->chunkMax = n;
	}
	if ( *size && FS_Read( c->chunk, (int)*size, c->iFile ) != (int)*size )
		return qfalse;
	c->filePos += *size;
	return qtrue;
}


/*
==================
CIN_RoQChunk

Decodes the next chunk, read ahead or from the file; the result of
RoQ_Chunk, ROQ_ERROR at the end of the file.
==================
*/
static int CIN_RoQChunk( cin_cache *c ) {
	unsigned	id, arg;
	uint32_t	size;
	int			res;

	if ( c->roqQueueCount ) {
		roqChunk_t *q = &c->roqQueue[c->queueHead];

		res = CIN_RoQDecode( c, q->id, q->arg, q->data, q->size );
		free( q->data );
		q->data = NULL;
		c->queueHead = ( c->queueHead + 1 ) % CIN_QUEUE;
		c->roqQueueCount--;
		return res;
	}
	if ( c->roqReadFailed || !CIN_RoQRead( c, &id, &arg, &size ) )
		return ROQ_ERROR;
	return CIN_RoQDecode( c, id, arg, c->chunk, size );
}


// sound chunks are played as they are read; the rest waits in the queue
static void CIN_RoQFillSound( cin_cache *c ) {
	unsigned	id, arg;
	uint32_t	size;

	while ( c->roqQueueCount < CIN_QUEUE && CIN_WantSound() ) {
		roqChunk_t *q;

		if ( !CIN_RoQRead( c, &id, &arg, &size ) ) {
			c->roqReadFailed = qtrue;
			return;
		}
		if ( id == ROQ_SOUND_MONO || id == ROQ_SOUND_STEREO ) {
			CIN_RoQDecode( c, id, arg, c->chunk, size );
			continue;
		}
		q = &c->roqQueue[( c->queueHead + c->roqQueueCount ) % CIN_QUEUE];
		q->data = size ? malloc( size ) : NULL;
		if ( size && !q->data ) {
			c->roqReadFailed = qtrue;
			return;
		}
		if ( size )
			Com_Memcpy( q->data, c->chunk, size );
		q->id = id;
		q->arg = arg;
		q->size = size;
		c->roqQueueCount++;
	}
}


static qboolean CIN_OpenRoQ( cin_cache *c, int *width, int *height ) {
	byte	head[ROQ_CHUNK_HEADER];
	int		i;

	if ( c->fileSize < ROQ_CHUNK_HEADER || FS_Read( head, sizeof( head ), c->iFile ) != sizeof( head )
		|| ( head[0] | head[1] << 8 ) != ROQ_FILE_ID ) {
		Com_Printf( S_COLOR_YELLOW "WARNING: %s is not a RoQ file\n", c->fileName );
		return qfalse;
	}
	c->filePos = ROQ_CHUNK_HEADER;
	c->roqFps = head[6] | head[7] << 8;
	if ( c->roqFps <= 0 || c->roqFps > 120 )
		c->roqFps = 30;

	c->roq = Z_Malloc( sizeof( *c->roq ) );
	// the size comes first; a codebook may come before it, sound is not wanted yet
	for ( i = 0; i < 16 && !c->roq->width; i++ ) {
		qboolean silent = c->silent;

		c->silent = qtrue;
		if ( CIN_RoQChunk( c ) == ROQ_ERROR )
			i = 16;
		c->silent = silent;
	}
	if ( !c->roq->width ) {
		Com_Printf( S_COLOR_YELLOW "WARNING: %s: no picture size in the RoQ header\n", c->fileName );
		return qfalse;
	}
	*width = c->roq->width;
	*height = c->roq->height;
	c->hasAudio = !c->silent;
	return qtrue;
}


/*
==================
CIN_RunRoQ

Decodes pictures up to the one due now; audio is sent on the way.
==================
*/
static void CIN_RunRoQ( cin_cache *c, int thisTime, int now ) {
	int		due = (int)( (int64_t)now * c->roqFps / 1000 ), res, w, h, decoded = 0;
	int		width = c->roq->width, height = c->roq->height;

	// the first picture shows at once, while the sound gets ahead
	while ( c->status == FMV_PLAY && ( c->roq->frames <= due || c->roq->frames == 0 ) && decoded < CIN_MAX_CATCHUP ) {
		res = CIN_RoQChunk( c );
		if ( res == ROQ_GOT_FRAME )
			decoded++;
		if ( res != ROQ_ERROR )
			continue;
		if ( c->roq->frames == 0 ) {
			Com_Printf( S_COLOR_YELLOW "WARNING: %s: no picture decoded\n", c->fileName );
			c->status = FMV_EOF;
		} else if ( c->filePos < c->fileSize ) {
			Com_Printf( S_COLOR_YELLOW "WARNING: %s is broken after picture %d\n", c->fileName, c->roq->frames );
			c->status = c->holdAtEnd ? FMV_IDLE : FMV_EOF;
		} else if ( c->holdAtEnd ) {
			c->status = FMV_IDLE;
		} else if ( c->looping ) {
			CIN_CloseStreams( c );
			if ( !CIN_OpenStreams( c, !c->silent, &w, &h ) || w != width || h != height ) {
				c->status = FMV_EOF;
			} else {
				c->startTime = thisTime + CIN_SoundStart( c );
				due = 0;
				continue;
			}
		} else {
			c->status = FMV_EOF;
		}
		break;
	}

	if ( decoded && c->roq && RoQ_Picture( c->roq ) ) {
		if ( decoded == CIN_MAX_CATCHUP && c->roq->frames <= due )
			c->startTime = thisTime - (int)( (int64_t)( c->roq->frames - 1 ) * 1000 / c->roqFps );
		CIN_ScaleRoQ( c, RoQ_Picture( c->roq ) );
		c->frames++;
	}
}
#endif


static void CIN_CloseStreams( cin_cache *c ) {
#ifdef USE_ROQ
	CIN_CloseRoQ( c );
#endif
	if ( c->hasPending ) {
		dav1d_picture_unref( &c->pending );
		c->hasPending = qfalse;
	}
	if ( c->data.sz )
		dav1d_data_unref( &c->data );
	while ( c->queueCount ) {
		dav1d_data_unref( &c->queue[c->queueHead] );
		c->queueHead = ( c->queueHead + 1 ) % CIN_QUEUE;
		c->queueCount--;
	}
	c->queueHead = 0;
	c->resPos = 0;
	c->resLast[0] = c->resLast[1] = 0;
	if ( c->av1 )
		dav1d_close( &c->av1 );
	if ( c->opus ) {
		opus_decoder_destroy( c->opus );
		c->opus = NULL;
	}
	if ( c->demux ) {
		nestegg_destroy( c->demux );
		c->demux = NULL;
	}
	if ( c->iFile != FS_INVALID_HANDLE ) {
		FS_FCloseFile( c->iFile );
		c->iFile = FS_INVALID_HANDLE;
	}
	c->hasAudio = qfalse;
}


/*
==================
CIN_OpenStreams

Opens the file and the decoders; false and closed on any failure.
==================
*/
static qboolean CIN_OpenStreams( cin_cache *c, qboolean wantAudio, int *width, int *height ) {
	nestegg_io				io;
	nestegg_video_params	vp;
	Dav1dSettings			s;
	unsigned int			tracks, t;
	qboolean				haveVideo = qfalse;
	int						size;

	size = FS_FOpenFileRead( c->fileName, &c->iFile, qtrue );
	if ( size <= 0 || c->iFile == FS_INVALID_HANDLE ) {
		if ( c->iFile != FS_INVALID_HANDLE )
			FS_FCloseFile( c->iFile );
		c->iFile = FS_INVALID_HANDLE;
		return qfalse;
	}
	c->fileSize = size;
	c->filePos = 0;

#ifdef USE_ROQ
	if ( c->isRoq ) {
		if ( !CIN_OpenRoQ( c, width, height ) )
			goto fail;
		return qtrue;
	}
#endif

	io.read = CIN_IoRead;
	io.seek = CIN_IoSeek;
	io.tell = CIN_IoTell;
	io.userdata = c;
	if ( nestegg_init( &c->demux, io, NULL, -1 ) != 0 ) {
		c->demux = NULL;
		Com_Printf( S_COLOR_YELLOW "WARNING: %s is not a WebM file\n", c->fileName );
		goto fail;
	}
	if ( nestegg_track_count( c->demux, &tracks ) != 0 )
		goto fail;

	for ( t = 0; t < tracks; t++ ) {
		int type = nestegg_track_type( c->demux, t );
		int codec = nestegg_track_codec_id( c->demux, t );

		if ( !haveVideo && type == NESTEGG_TRACK_VIDEO && codec == NESTEGG_CODEC_AV1
			&& nestegg_track_video_params( c->demux, t, &vp ) == 0 ) {
			c->videoTrack = t;
			haveVideo = qtrue;
		} else if ( wantAudio && !c->hasAudio && type == NESTEGG_TRACK_AUDIO && codec == NESTEGG_CODEC_OPUS ) {
			nestegg_audio_params ap;
			int err;

			if ( nestegg_track_audio_params( c->demux, t, &ap ) != 0 || ap.channels < 1 || ap.channels > 2 )
				continue;
			c->opus = opus_decoder_create( CIN_OPUS_RATE, (int)ap.channels, &err );
			if ( !c->opus || err != OPUS_OK ) {
				c->opus = NULL;
				continue;
			}
			c->audioTrack = t;
			c->audioChannels = (int)ap.channels;
			c->audioSkip = (int)( ap.codec_delay > 1000000000ULL ? CIN_OPUS_RATE : ap.codec_delay * CIN_OPUS_RATE / 1000000000ULL );
			c->hasAudio = qtrue;
		}
	}

	if ( !haveVideo ) {
		Com_Printf( S_COLOR_YELLOW "WARNING: %s has no AV1 video track\n", c->fileName );
		goto fail;
	}
	if ( vp.width == 0 || vp.height == 0 || vp.width > CIN_MAX_PICTURE || vp.height > CIN_MAX_PICTURE ) {
		Com_Printf( S_COLOR_YELLOW "WARNING: %s: unsupported video size %ux%u\n", c->fileName, vp.width, vp.height );
		goto fail;
	}

	dav1d_default_settings( &s );
	s.n_threads = CIN_DECODE_THREADS;
	s.frame_size_limit = CIN_MAX_PICTURE * CIN_MAX_PICTURE;
	s.logger.callback = NULL;
	if ( dav1d_open( &c->av1, &s ) != 0 ) {
		c->av1 = NULL;
		goto fail;
	}

	*width = (int)vp.width;
	*height = (int)vp.height;
	c->demuxDone = qfalse;
	return qtrue;

fail:
	CIN_CloseStreams( c );
	return qfalse;
}


/*
==================
CIN_StopCinematic
==================
*/
e_status CIN_StopCinematic( int handle ) {
	cin_cache *c;

	if ( handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF )
		return FMV_EOF;
	c = &cinTable[handle];

	Com_DPrintf( "CIN_StopCinematic(): closing %s\n", c->fileName );

	if ( !c->buf )
		return FMV_EOF;

	if ( c->alterGameState && cls.state != CA_CINEMATIC )
		return c->status;

	c->status = FMV_EOF;
	CIN_Shutdown( handle );

	return FMV_EOF;
}


static void CIN_Shutdown( int handle ) {
	cin_cache	*c = &cinTable[handle];
	const char	*s;
	qboolean	system = c->alterGameState;

	Com_DPrintf( "finished cinematic %s, %d pictures shown\n", c->fileName, c->frames );
	CIN_CloseStreams( c );
	if ( c->buf ) {
		free( c->buf );
		c->buf = NULL;
	}
	Com_Memset( c, 0, sizeof( *c ) );
	c->iFile = FS_INVALID_HANDLE;
	c->status = FMV_EOF;

	if ( system ) {
		cls.state = CA_DISCONNECTED;
		// not "vstr nextmap": a devmap that aborts the intro has set nextmap already
		s = Cvar_VariableString( "nextmap" );
		if ( s[0] ) {
			Cbuf_ExecuteText( EXEC_APPEND, va( "%s\n", s ) );
			Cvar_Set( "nextmap", "" );
		}
		CL_handle = -1;
	}
}


/*
==================
CIN_RunWebM

Decodes up to the picture due now
==================
*/
static void CIN_RunWebM( cin_cache *c, int thisTime, int now ) {
	Dav1dPicture	show;
	qboolean		haveShow = qfalse;
	int				w, h, taken = 0;

	Com_Memset( &show, 0, sizeof( show ) );
	while ( c->status == FMV_PLAY ) {
		if ( !CIN_NextPicture( c ) ) {
			if ( c->frames == 0 && !haveShow ) {
				Com_Printf( S_COLOR_YELLOW "WARNING: %s: no picture decoded (broken, or not 8-bit AV1)\n", c->fileName );
				c->status = FMV_EOF;
			} else if ( c->holdAtEnd ) {
				c->status = FMV_IDLE;
			} else if ( c->looping ) {
				CIN_CloseStreams( c );
				if ( !CIN_OpenStreams( c, !c->silent, &w, &h ) ) {
					c->status = FMV_EOF;
				} else {
					c->startTime = thisTime + CIN_SoundStart( c );
					now = thisTime - c->startTime;
					continue;
				}
			} else {
				c->status = FMV_EOF;
			}
			break;
		}
		// the first picture shows at once, the rest when due
		if ( ( c->frames > 0 || haveShow ) && c->pending.m.timestamp > now )
			break;
		if ( ++taken > CIN_MAX_CATCHUP ) {
			c->startTime = thisTime - (int)c->pending.m.timestamp;
			now = (int)c->pending.m.timestamp;
		}
		if ( haveShow )
			dav1d_picture_unref( &show );
		show = c->pending;
		haveShow = qtrue;
		c->hasPending = qfalse;
	}

	if ( haveShow ) {
		if ( show.p.bpc == 8 && show.p.w > 0 && show.p.h > 0 && c->buf ) {
			CIN_ConvertFrame( c, &show );
			c->frames++;
		}
		dav1d_picture_unref( &show );
	}
}


/*
==================
CIN_RunCinematic

Decode up to the frame due now
==================
*/
e_status CIN_RunCinematic( int handle )
{
	cin_cache		*c;
	int				thisTime, now;

	if ( handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF )
		return FMV_EOF;
	c = &cinTable[handle];

	if ( c->playonwalls < -1 )
		return c->status;
	if ( c->alterGameState && cls.state != CA_CINEMATIC )
		return c->status;
	if ( c->status == FMV_IDLE )
		return c->status;

	thisTime = CL_ScaledMilliseconds();
	// a video on a wall that was out of sight resumes where it stopped
	if ( c->shader && abs( thisTime - c->lastTime ) > 100 )
		c->startTime += thisTime - c->lastTime;
	c->lastTime = thisTime;
	CIN_FillSound( c );
	now = thisTime - c->startTime;

#ifdef USE_ROQ
	if ( c->isRoq )
		CIN_RunRoQ( c, thisTime, now );
	else
#endif
	CIN_RunWebM( c, thisTime, now );

	if ( c->status == FMV_EOF ) {
		CIN_Shutdown( handle );
		return FMV_EOF;
	}

	return c->status;
}


/*
==================
CIN_ResolveName

Gives name the extension of the file to play; true for RoQ.
==================
*/
static qboolean CIN_ResolveName( char *name, int size ) {
	char		base[MAX_OSPATH];
#ifdef USE_ROQ
	static const char *roqExt[] = { ".roq", ".RoQ", ".ROQ" };
	int				i;
#endif

	COM_StripExtension( name, base, sizeof( base ) );
	Com_sprintf( name, size, "%s.webm", base );
#ifdef USE_ROQ
	if ( FS_FOpenFileRead( name, NULL, qtrue ) > 0 )
		return qfalse;
	for ( i = 0; i < (int)ARRAY_LEN( roqExt ); i++ ) {
		Com_sprintf( name, size, "%s%s", base, roqExt[i] );
		if ( FS_FOpenFileRead( name, NULL, qtrue ) > 0 )
			return qtrue;
	}
	Com_sprintf( name, size, "%s.webm", base );
#endif
	return qfalse;
}


/*
==================
CIN_PlayCinematic
==================
*/
int CIN_PlayCinematic( const char *arg, int x, int y, int w, int h, int systemBits ) {
	char		name[MAX_OSPATH];
	cin_cache	*c;
	int			i, handle, vw, vh;
	qboolean	isRoq;

	if ( strchr( arg, '/' ) == NULL && strchr( arg, '\\' ) == NULL ) {
		Com_sprintf( name, sizeof( name ), "video/%s", arg );
	} else {
		Q_strncpyz( name, arg, sizeof( name ) );
	}
	isRoq = CIN_ResolveName( name, sizeof( name ) );

	if ( !( systemBits & CIN_system ) ) {
		for ( i = 0 ; i < MAX_VIDEO_HANDLES ; i++ ) {
			if ( !strcmp( cinTable[i].fileName, name ) ) {
				return i;
			}
		}
	}

	Com_DPrintf( "CIN_PlayCinematic( %s )\n", name );

	handle = CIN_HandleForVideo();
	c = &cinTable[handle];
	Com_Memset( c, 0, sizeof( *c ) );
	c->iFile = FS_INVALID_HANDLE;
	Q_strncpyz( c->fileName, name, sizeof( c->fileName ) );
#ifdef USE_ROQ
	c->isRoq = isRoq;
#else
	(void)isRoq;
#endif

	c->silent = ( systemBits & CIN_silent ) != 0;
	if ( !CIN_OpenStreams( c, !c->silent, &vw, &vh ) ) {
		Com_DPrintf( "CIN_PlayCinematic(): can't play %s\n", name );
		c->fileName[0] = '\0';
		c->status = FMV_EOF;
		return -1;
	}

	// outside the zone: a 1080p frame alone would take a third of it
	CIN_TextureSize( c, vw, vh );
	c->buf = calloc( (size_t)c->cols * c->rows, 4 );
	if ( !c->buf ) {
		Com_Printf( S_COLOR_YELLOW "WARNING: %s: no memory for a %dx%d picture\n", name, c->cols, c->rows );
		CIN_CloseStreams( c );
		Com_Memset( c, 0, sizeof( *c ) );
		c->iFile = FS_INVALID_HANDLE;
		c->status = FMV_EOF;
		return -1;
	}
	Com_DPrintf( "CIN_PlayCinematic(): %s is %dx%d, texture %dx%d\n", name, vw, vh, c->cols, c->rows );

	CIN_SetExtents( handle, x, y, w, h );
	c->looping = ( systemBits & CIN_loop ) != 0;
	c->holdAtEnd = ( systemBits & CIN_hold ) != 0;
	c->alterGameState = ( systemBits & CIN_system ) != 0;
	c->shader = ( systemBits & CIN_shader ) != 0;
	c->playonwalls = 1;
	c->startTime = c->lastTime = CL_ScaledMilliseconds();
	c->status = FMV_PLAY;

	if ( c->alterGameState ) {
		// close the menu
		if ( uivm ) {
			VM_Call( uivm, 1, UI_SET_ACTIVE_MENU, UIMENU_NONE );
		}
		cls.state = CA_CINEMATIC;
	} else {
		c->playonwalls = cl_inGameVideo->integer;
	}

	Con_Close();

	if ( !c->silent ) {
		s_rawend = s_soundtime;
	}

	return handle;
}


void CIN_SetExtents( int handle, int x, int y, int w, int h ) {
	if ( handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF ) return;
	cinTable[handle].xpos = x;
	cinTable[handle].ypos = y;
	cinTable[handle].width = w;
	cinTable[handle].height = h;
	cinTable[handle].dirty = qtrue;
}


/*
==================
CIN_DrawCinematic
==================
*/
void CIN_DrawCinematic( int handle ) {
	float	x, y, w, h;

	if ( handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF ) return;

	if ( !cinTable[handle].buf || cinTable[handle].frames == 0 ) {
		return;
	}

	x = cinTable[handle].xpos;
	y = cinTable[handle].ypos;
	w = cinTable[handle].width;
	h = cinTable[handle].height;
	SCR_AdjustFrom640( &x, &y, &w, &h );

	re.DrawStretchRaw( x, y, w, h, cinTable[handle].cols, cinTable[handle].rows, cinTable[handle].buf, handle, cinTable[handle].dirty );
	cinTable[handle].dirty = qfalse;
}


void CL_PlayCinematic_f( void ) {
	const char	*arg, *s;
	int bits = CIN_system;

	Com_DPrintf( "CL_PlayCinematic_f\n" );
	if ( cls.state == CA_CINEMATIC ) {
		SCR_StopCinematic();
	}

	arg = Cmd_Argv( 1 );
	s = Cmd_Argv( 2 );

	if ( ( s && s[0] == '1' ) || Q_stricmpn( arg, "demoend.", 8 ) == 0 || Q_stricmpn( arg, "end.", 4 ) == 0 ) {
		bits |= CIN_hold;
	}
	if ( s && s[0] == '2' ) {
		bits |= CIN_loop;
	}

	S_StopAllSounds();

	CL_handle = CIN_PlayCinematic( arg, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, bits );
	if ( CL_handle >= 0 ) {
		SCR_RunCinematic();
	}
}


void SCR_DrawCinematic( void ) {
	if ( CL_handle >= 0 && CL_handle < MAX_VIDEO_HANDLES ) {
		CIN_DrawCinematic( CL_handle );
	}
}


void SCR_RunCinematic( void ) {
	if ( CL_handle >= 0 && CL_handle < MAX_VIDEO_HANDLES ) {
		CIN_RunCinematic( CL_handle );
	}
}


void SCR_StopCinematic( void ) {
	if ( CL_handle >= 0 && CL_handle < MAX_VIDEO_HANDLES ) {
		CIN_StopCinematic( CL_handle );
		S_StopAllSounds();
		CL_handle = -1;
	}
}


void CIN_UploadCinematic( int handle ) {
	cin_cache *c;

	if ( handle < 0 || handle >= MAX_VIDEO_HANDLES )
		return;
	c = &cinTable[handle];
	if ( !c->buf || c->frames == 0 )
		return;

	if ( c->playonwalls <= 0 && c->dirty ) {
		if ( c->playonwalls == 0 ) {
			c->playonwalls = -1;
		} else if ( c->playonwalls == -1 ) {
			c->playonwalls = -2;
		} else {
			c->dirty = qfalse;
		}
	}

	re.UploadCinematic( c->cols, c->rows, c->cols, c->rows, c->buf, handle, c->dirty );
	c->dirty = qfalse;

	if ( cl_inGameVideo->integer == 0 && c->playonwalls == 1 ) {
		c->playonwalls--;
	} else if ( cl_inGameVideo->integer != 0 && c->playonwalls != 1 ) {
		c->playonwalls = 1;
	}
}
