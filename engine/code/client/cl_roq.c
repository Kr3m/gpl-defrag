/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L, based on the Quake III Arena source code.

NOTQ3L is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 2 of the License, or (at your option)
any later version.

NOTQ3L is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License along
with NOTQ3L; if not, write to the Free Software Foundation, Inc.,
51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

#include <string.h>
#include "cl_roq.h"

static int		roqTables;
static long		ROQ_YY_tab[256], ROQ_UB_tab[256], ROQ_UG_tab[256], ROQ_VG_tab[256], ROQ_VR_tab[256];
static int16_t	sqrTable[256];

// the same tables and rounding as id's player, so pictures come out as they did
static void RoQ_Tables( void ) {
	float	t_ub = ( 1.77200f / 2.0f ) * (float)( 1 << 6 ) + 0.5f;
	float	t_vr = ( 1.40200f / 2.0f ) * (float)( 1 << 6 ) + 0.5f;
	float	t_ug = ( 0.34414f / 2.0f ) * (float)( 1 << 6 ) + 0.5f;
	float	t_vg = ( 0.71414f / 2.0f ) * (float)( 1 << 6 ) + 0.5f;
	int		i;

	for ( i = 0; i < 256; i++ ) {
		float x = (float)( 2 * i - 255 );

		ROQ_UB_tab[i] = (long)( ( t_ub * x ) + ( 1 << 5 ) );
		ROQ_VR_tab[i] = (long)( ( t_vr * x ) + ( 1 << 5 ) );
		ROQ_UG_tab[i] = (long)( ( -t_ug * x ) );
		ROQ_VG_tab[i] = (long)( ( -t_vg * x ) + ( 1 << 5 ) );
		ROQ_YY_tab[i] = (long)( ( i << 6 ) | ( i >> 2 ) );
	}
	for ( i = 0; i < 128; i++ ) {
		sqrTable[i] = (int16_t)( i * i );
		sqrTable[i + 128] = (int16_t)( -i * i );
	}
	roqTables = 1;
}


static void RoQ_YUV( uint8_t *o, int y, int u, int v ) {
	long YY = ROQ_YY_tab[y];
	long r = ( YY + ROQ_VR_tab[v] ) >> 6;
	long g = ( YY + ROQ_UG_tab[u] + ROQ_VG_tab[v] ) >> 6;
	long b = ( YY + ROQ_UB_tab[u] ) >> 6;

	o[0] = (uint8_t)( r < 0 ? 0 : r > 255 ? 255 : r );
	o[1] = (uint8_t)( g < 0 ? 0 : g > 255 ? 255 : g );
	o[2] = (uint8_t)( b < 0 ? 0 : b > 255 ? 255 : b );
	o[3] = 255;
}


void RoQ_ParseChunkHeader( const uint8_t *p, unsigned *id, uint32_t *size, unsigned *arg ) {
	*id = p[0] | p[1] << 8;
	*size = (uint32_t)p[2] | (uint32_t)p[3] << 8 | (uint32_t)p[4] << 16 | (uint32_t)p[5] << 24;
	*arg = p[6] | p[7] << 8;
	// these two only announce the chunks that follow them
	if ( *id == ROQ_PACKET || *id == ROQ_QUAD_HANG )
		*size = 0;
}


static int RoQ_CodeBook( roq_t *r, unsigned arg, const uint8_t *d, uint32_t len ) {
	uint32_t	n2 = ( arg >> 8 ) & 0xff, n4 = arg & 0xff, i;
	int			j;

	if ( n2 == 0 )
		n2 = 256;
	if ( n4 == 0 && n2 * 6 + 256 * 4 <= len )
		n4 = 256;
	if ( n2 * 6 + n4 * 4 > len )
		return ROQ_ERROR;

	for ( i = 0; i < n2; i++, d += 6 ) {
		for ( j = 0; j < 4; j++ )
			RoQ_YUV( r->cb2[i] + j * 4, d[j], d[4], d[5] );
	}
	for ( i = 0; i < n4; i++, d += 4 )
		memcpy( r->cb4[i], d, 4 );
	return ROQ_NONE;
}


typedef struct {
	const uint8_t	*p, *end;
	unsigned		flags;
	int				left;
} roqReader_t;

static int RoQ_Code( roqReader_t *b ) {
	if ( b->left == 0 ) {
		if ( b->end - b->p < 2 )
			return -1;
		b->flags = b->p[0] | b->p[1] << 8;
		b->p += 2;
		b->left = 8;
	}
	b->left--;
	return ( b->flags >> ( b->left * 2 ) ) & 3;
}

static int RoQ_Byte( roqReader_t *b ) {
	if ( b->p >= b->end )
		return -1;
	return *b->p++;
}


static void RoQ_Cell2( roq_t *r, uint8_t *dst, int x, int y, int cell ) {
	const uint8_t	*c = r->cb2[cell];
	const int		stride = r->width * 4;
	uint8_t			*o = dst + ( (size_t)y * r->width + x ) * 4;

	memcpy( o, c, 8 );
	memcpy( o + stride, c + 8, 8 );
}

// a 4x4 cell, drawn at its size or doubled to 8x8
static void RoQ_Cell4( roq_t *r, uint8_t *dst, int x, int y, int cell, int scale ) {
	const int	stride = r->width * 4;
	int			i, px, py;

	if ( scale == 1 ) {
		for ( i = 0; i < 4; i++ )
			RoQ_Cell2( r, dst, x + ( i & 1 ) * 2, y + ( i >> 1 ) * 2, r->cb4[cell][i] );
		return;
	}
	for ( py = 0; py < 8; py++ ) {
		uint8_t *o = dst + (size_t)( y + py ) * stride + (size_t)x * 4;

		for ( px = 0; px < 8; px++, o += 4 ) {
			int sx = px >> 1, sy = py >> 1;
			const uint8_t *c = r->cb2[r->cb4[cell][( sy >> 1 ) * 2 + ( sx >> 1 )]];

			memcpy( o, c + ( ( sy & 1 ) * 2 + ( sx & 1 ) ) * 4, 4 );
		}
	}
}

// out-of-picture vectors leave the block as it is
static void RoQ_Motion( roq_t *r, uint8_t *dst, const uint8_t *src, int x, int y, int size, int code, unsigned arg ) {
	const int	sx = x + 8 - ( code >> 4 ) - (signed char)( arg >> 8 );
	const int	sy = y + 8 - ( code & 15 ) - (signed char)( arg & 0xff );
	const int	stride = r->width * 4;
	int			row;

	if ( sx < 0 || sy < 0 || sx > r->width - size || sy > r->height - size )
		return;
	for ( row = 0; row < size; row++ )
		memcpy( dst + (size_t)( y + row ) * stride + (size_t)x * 4, src + (size_t)( sy + row ) * stride + (size_t)sx * 4, (size_t)size * 4 );
}


static int RoQ_Quad( roq_t *r, unsigned arg, const uint8_t *d, uint32_t len ) {
	uint8_t			*cur = r->pic[r->frames & 1];
	const uint8_t	*prev = r->pic[( r->frames & 1 ) ^ 1];
	roqReader_t		b;
	int				mx, my, k, s, x, y, sx, sy, code, v;

	b.p = d;
	b.end = d + len;
	b.left = 0;
	b.flags = 0;

	// 16x16 macroblocks of four 8x8 blocks; an 8x8 block that does not fit is not coded
	for ( my = 0; my < r->height; my += 16 ) {
		for ( mx = 0; mx < r->width; mx += 16 ) {
			for ( k = 0; k < 4; k++ ) {
				x = mx + ( k & 1 ) * 8;
				y = my + ( k >> 1 ) * 8;
				if ( x + 8 > r->width || y + 8 > r->height )
					continue;
				if ( ( code = RoQ_Code( &b ) ) < 0 )
					return ROQ_ERROR;
				switch ( code ) {
				case 0:
					break;
				case 1:
					if ( ( v = RoQ_Byte( &b ) ) < 0 )
						return ROQ_ERROR;
					RoQ_Motion( r, cur, prev, x, y, 8, v, arg );
					break;
				case 2:
					if ( ( v = RoQ_Byte( &b ) ) < 0 )
						return ROQ_ERROR;
					RoQ_Cell4( r, cur, x, y, v, 2 );
					break;
				case 3:
					for ( s = 0; s < 4; s++ ) {
						sx = x + ( s & 1 ) * 4;
						sy = y + ( s >> 1 ) * 4;
						if ( ( code = RoQ_Code( &b ) ) < 0 )
							return ROQ_ERROR;
						switch ( code ) {
						case 0:
							break;
						case 1:
							if ( ( v = RoQ_Byte( &b ) ) < 0 )
								return ROQ_ERROR;
							RoQ_Motion( r, cur, prev, sx, sy, 4, v, arg );
							break;
						case 2:
							if ( ( v = RoQ_Byte( &b ) ) < 0 )
								return ROQ_ERROR;
							RoQ_Cell4( r, cur, sx, sy, v, 1 );
							break;
						case 3:
							if ( b.end - b.p < 4 )
								return ROQ_ERROR;
							RoQ_Cell2( r, cur, sx, sy, b.p[0] );
							RoQ_Cell2( r, cur, sx + 2, sy, b.p[1] );
							RoQ_Cell2( r, cur, sx, sy + 2, b.p[2] );
							RoQ_Cell2( r, cur, sx + 2, sy + 2, b.p[3] );
							b.p += 4;
							break;
						}
					}
					break;
				}
			}
		}
	}

	// two pictures in turn: an uncoded block keeps what its buffer held two frames ago
	if ( r->frames == 0 )
		memcpy( r->pic[1], r->pic[0], (size_t)r->width * r->height * 4 );
	r->frames++;
	return ROQ_GOT_FRAME;
}


int RoQ_Chunk( roq_t *r, unsigned id, unsigned arg, const uint8_t *data, uint32_t len,
	int16_t *pcm, int *samples, int *channels ) {
	uint32_t	i;
	int			w, h, prev, prevL, prevR;

	if ( !roqTables )
		RoQ_Tables();
	if ( len > ROQ_MAX_CHUNK )
		return ROQ_ERROR;

	switch ( id ) {
	case ROQ_INFO:
		if ( len < 4 )
			return ROQ_ERROR;
		if ( r->width )
			return ROQ_NONE;
		w = data[0] | data[1] << 8;
		h = data[2] | data[3] << 8;
		if ( w < 8 || h < 8 || w > ROQ_MAX_SIZE || h > ROQ_MAX_SIZE )
			return ROQ_ERROR;
		r->width = w;
		r->height = h;
		return ROQ_GOT_INFO;

	case ROQ_CODEBOOK:
		return RoQ_CodeBook( r, arg, data, len );

	case ROQ_QUAD_VQ:
		if ( !r->width || !r->pic[0] || !r->pic[1] )
			return ROQ_ERROR;
		return RoQ_Quad( r, arg, data, len );

	case ROQ_SOUND_MONO:
		if ( !pcm )
			return ROQ_NONE;
		prev = (int)arg;
		for ( i = 0; i < len; i++ )
			pcm[i] = (int16_t)( prev = (int16_t)( prev + sqrTable[data[i]] ) );
		*samples = (int)len;
		*channels = 1;
		return ROQ_GOT_AUDIO;

	case ROQ_SOUND_STEREO:
		if ( !pcm )
			return ROQ_NONE;
		prevL = (int)( arg & 0xff00 );
		prevR = (int)( ( arg & 0xff ) << 8 );
		for ( i = 0; i + 1 < len; i += 2 ) {
			pcm[i] = (int16_t)( prevL = (int16_t)( prevL + sqrTable[data[i]] ) );
			pcm[i + 1] = (int16_t)( prevR = (int16_t)( prevR + sqrTable[data[i + 1]] ) );
		}
		*samples = (int)( len / 2 );
		*channels = 2;
		return ROQ_GOT_AUDIO;

	case ROQ_QUAD_JPEG:
	case ROQ_QUAD_HANG:
	case ROQ_PACKET:
		return ROQ_NONE;

	default:
		return ROQ_ERROR;
	}
}


const uint8_t *RoQ_Picture( const roq_t *r ) {
	if ( r->frames == 0 )
		return NULL;
	return r->pic[( r->frames - 1 ) & 1];
}
