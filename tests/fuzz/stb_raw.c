/*
NOTQ3L: stb_truetype on its own, without the renderer's checks, making the calls R_RegisterTTF makes.
ttf_cves.py runs it under AddressSanitizer to show that each hostile font is one stb_truetype misreads.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../engine/code/libstb/stb_truetype.h"

int main( int argc, char **argv ) {
	stbtt_fontinfo info;
	unsigned char *d;
	float scale;
	long n;
	int cp, offset;
	FILE *f;

	if ( argc != 2 || !( f = fopen( argv[1], "rb" ) ) )
		return 2;
	fseek( f, 0, SEEK_END );
	n = ftell( f );
	fseek( f, 0, SEEK_SET );
	d = malloc( n );
	if ( fread( d, 1, n, f ) != (size_t)n )
		return 2;
	fclose( f );
	offset = stbtt_GetFontOffsetForIndex( d, 0 );
	if ( offset < 0 || !stbtt_InitFont( &info, d, offset ) )
		return 3;
	scale = stbtt_ScaleForMappingEmToPixels( &info, 24.0f );
	for ( cp = 32; cp < 256; cp++ ) {
		int g = stbtt_FindGlyphIndex( &info, cp ), adv, lsb, x0, y0, x1, y1, w, h;
		unsigned char *bm;

		if ( g <= 0 )
			continue;
		stbtt_GetGlyphHMetrics( &info, g, &adv, &lsb );
		stbtt_GetGlyphBox( &info, g, &x0, &y0, &x1, &y1 );
		bm = stbtt_GetGlyphBitmap( &info, scale, scale, g, &w, &h, &x0, &y0 );
		stbtt_FreeBitmap( bm, NULL );
	}
	free( d );
	return 0;
}
