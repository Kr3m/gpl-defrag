/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)
Filter weights from Challenge Quake 3 (CNQ3), Copyright (C) 2022-2026
Gian 'myT' Schellenbaum, GPL-2-or-later.

This file is part of NOTQ3L.

NOTQ3L is free software; you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation; either version 2 of the License, or (at your option) any later
version.

NOTQ3L is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
A PARTICULAR PURPOSE. See the GNU General Public License for more details.
===========================================================================
*/
// mip levels made in light-linear space with a separable 8-tap filter

#include "../qcommon/q_shared.h"
#include "../renderercommon/tr_public.h"
#include "tr_mipgen.h"

extern refimport_t ri;

#define LINEAR_STEPS 65536

typedef struct {
	const char	*name;
	float		w[4];	// outermost first; the 8 taps are w0 w1 w2 w3 w3 w2 w1 w0
} mipFilter_t;

static const mipFilter_t mipFilters[] = {
	{ "L4", { -0.0491683967f, -0.0816986337f, 0.151636884f, 0.479230106f } },
	{ "L3", { 0.0f, -0.0646646321f, 0.131493837f, 0.433170795f } },
	{ "BL", { 0.0f, 0.0f, 0.0f, 0.5f } },
	{ "MN2", { 0.0f, 0.0f, 0.123327762f, 0.376672268f } },
	{ "BH4", { 0.00106591149f, 0.0288433302f, 0.151539952f, 0.318550885f } }
};

static float	toLinear[256];
static byte		toGamma[LINEAR_STEPS];
static float	setupGamma;
static int		filterIndex = -1;


qboolean R_MipGenSetup( const char *filter, float gamma )
{
	int i;

	filterIndex = -1;
	if ( !filter || !filter[0] || !strcmp( filter, "0" ) ) {
		return qfalse;
	}
	for ( i = 0; i < ARRAY_LEN( mipFilters ); i++ ) {
		if ( !Q_stricmp( filter, mipFilters[i].name ) ) {
			filterIndex = i;
			break;
		}
	}
	if ( filterIndex < 0 ) {
		ri.Printf( PRINT_WARNING, "r_mipGenFilter: unknown filter \"%s\", using L4 (L4 L3 BL MN2 BH4, 0 for the old box filter)\n", filter );
		filterIndex = 0;
	}

	if ( !( gamma >= 1.0f && gamma <= 3.0f ) ) {
		gamma = 1.8f;
	}
	if ( gamma != setupGamma ) {
		for ( i = 0; i < 256; i++ ) {
			toLinear[i] = powf( i / 255.0f, gamma );
		}
		for ( i = 0; i < LINEAR_STEPS; i++ ) {
			toGamma[i] = (byte)( powf( i / (float)( LINEAR_STEPS - 1 ), 1.0f / gamma ) * 255.0f + 0.5f );
		}
		setupGamma = gamma;
	}
	return qtrue;
}


static int Wrap( int i, int n, int clamp )
{
	if ( clamp ) {
		return i < 0 ? 0 : ( i >= n ? n - 1 : i );
	}
	i %= n;
	return i < 0 ? i + n : i;
}


void R_MipGenBegin( mipGen_t *mg, const byte *pic, int width, int height, qboolean clamp )
{
	const int n = width * height * 4;
	int i;

	Com_Memset( mg, 0, sizeof( *mg ) );
	mg->width = width;
	mg->height = height;
	mg->clamp = clamp;
	Com_Memcpy( mg->weights, mipFilters[ filterIndex < 0 ? 0 : filterIndex ].w, sizeof( mg->weights ) );

	mg->level = ri.Hunk_AllocateTempMemory( n * sizeof( float ) );
	mg->scratch = ri.Hunk_AllocateTempMemory( ( ( width + 1 ) / 2 ) * height * 4 * sizeof( float ) );
	for ( i = 0; i < n; i += 4 ) {
		mg->level[i+0] = toLinear[ pic[i+0] ];
		mg->level[i+1] = toLinear[ pic[i+1] ];
		mg->level[i+2] = toLinear[ pic[i+2] ];
		mg->level[i+3] = pic[i+3] * ( 1.0f / 255.0f );
	}
}


static void Filter( float *dst, const float *src, int count, int srcCount, int stride, const float *w, int clamp )
{
	int i, t, c;

	for ( i = 0; i < count; i++ ) {
		const int base = i * 2;
		float sum[4] = { 0, 0, 0, 0 };
		for ( t = 0; t < 8; t++ ) {
			const float wt = w[ t < 4 ? t : 7 - t ];
			const float *s;
			if ( wt == 0.0f ) {
				continue;
			}
			s = src + Wrap( base - 3 + t, srcCount, clamp ) * stride;
			for ( c = 0; c < 4; c++ ) {
				sum[c] += s[c] * wt;
			}
		}
		for ( c = 0; c < 4; c++ ) {
			dst[ i * stride + c ] = sum[c];
		}
	}
}


void R_MipGenNext( mipGen_t *mg, byte *out )
{
	const int w = mg->width, h = mg->height;
	const int ow = MAX( 1, w >> 1 ), oh = MAX( 1, h >> 1 );
	int x, y, i;

	// horizontal: level (w x h) -> scratch (ow x h)
	if ( w > 1 ) {
		for ( y = 0; y < h; y++ ) {
			Filter( mg->scratch + y * ow * 4, mg->level + y * w * 4, ow, w, 4, mg->weights, mg->clamp );
		}
	} else {
		Com_Memcpy( mg->scratch, mg->level, h * 4 * sizeof( float ) );
	}

	// vertical: scratch (ow x h) -> level (ow x oh), one column at a time
	if ( h > 1 ) {
		for ( x = 0; x < ow; x++ ) {
			Filter( mg->level + x * 4, mg->scratch + x * 4, oh, h, ow * 4, mg->weights, mg->clamp );
		}
	} else {
		Com_Memcpy( mg->level, mg->scratch, ow * 4 * sizeof( float ) );
	}

	mg->width = ow;
	mg->height = oh;

	for ( i = 0; i < ow * oh * 4; i += 4 ) {
		int c;
		for ( c = 0; c < 3; c++ ) {
			const float v = mg->level[i+c];
			out[i+c] = toGamma[ v <= 0.0f ? 0 : ( v >= 1.0f ? LINEAR_STEPS - 1 : (int)( v * ( LINEAR_STEPS - 1 ) + 0.5f ) ) ];
		}
		{
			const float a = mg->level[i+3];
			out[i+3] = a <= 0.0f ? 0 : ( a >= 1.0f ? 255 : (byte)( a * 255.0f + 0.5f ) );
		}
	}
}


void R_MipGenEnd( mipGen_t *mg )
{
	if ( mg->scratch ) {
		ri.Hunk_FreeTempMemory( mg->scratch );
	}
	if ( mg->level ) {
		ri.Hunk_FreeTempMemory( mg->level );
	}
	Com_Memset( mg, 0, sizeof( *mg ) );
}
