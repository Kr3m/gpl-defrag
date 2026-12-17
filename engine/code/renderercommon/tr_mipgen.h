/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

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
#ifndef TR_MIPGEN_H
#define TR_MIPGEN_H

typedef struct {
	float	*level;		// current level, linear RGBA
	float	*scratch;	// horizontal pass
	int		width;
	int		height;
	int		clamp;
	float	weights[4];
} mipGen_t;

// Returns qfalse when the filter name is empty or "0": the caller keeps its old box filter.
qboolean R_MipGenSetup( const char *filter, float gamma );

// Each call to R_MipGenNext writes the next smaller level as RGBA bytes into out.
void R_MipGenBegin( mipGen_t *mg, const byte *pic, int width, int height, qboolean clamp );
void R_MipGenNext( mipGen_t *mg, byte *out );
void R_MipGenEnd( mipGen_t *mg );

#endif
