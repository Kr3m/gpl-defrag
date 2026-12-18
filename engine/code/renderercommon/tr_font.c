/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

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
// tr_font.c
// 
//
// The font system uses FreeType 2.x to render TrueType fonts for use within the game.
// As of this writing ( Nov, 2000 ) Team Arena uses these fonts for all of the ui and 
// about 90% of the cgame presentation. A few areas of the CGAME were left uses the old 
// fonts since the code is shared with standard Q3A.
//
// If you include this font rendering code in a commercial product you MUST include the
// following somewhere with your product, see www.freetype.org for specifics or changes.
// The Freetype code also uses some hinting techniques that MIGHT infringe on patents 
// held by apple so be aware of that also.
//
// As of Q3A 1.25+ and Team Arena, we are shipping the game with the font rendering code
// disabled. This removes any potential patent issues and it keeps us from having to 
// distribute an actual TrueTrype font which is 1. expensive to do and 2. seems to require
// an act of god to accomplish. 
//
// What we did was pre-render the fonts using FreeType ( which is why we leave the FreeType
// credit in the credits ) and then saved off the glyph data and then hand touched up the 
// font bitmaps so they scale a bit better in GL.
//
// There are limitations in the way fonts are saved and reloaded in that it is based on 
// point size and not name. So if you pre-render Helvetica in 18 point and Impact in 18 point
// you will end up with a single 18 point data file and image set. Typically you will want to 
// choose 3 sizes to best approximate the scaling you will be doing in the ui scripting system
// 
// In the UI Scripting code, a scale of 1.0 is equal to a 48 point font. In Team Arena, we
// use three or four scales, most of them exactly equaling the specific rendered size. We 
// rendered three sizes in Team Arena, 12, 16, and 20. 
//
// To generate new font data you need to go through the following steps.
// 1. delete the fontImage_x_xx.tga files and fontImage_xx.dat files from the fonts path.
// 2. in a ui script, specificy a font, smallFont, and bigFont keyword with font name and 
//    point size. the original TrueType fonts must exist in fonts at this point.
// 3. run the game, you should see things normally.
// 4. Exit the game and there will be three dat files and at least three tga files. The 
//    tga's are in 256x256 pages so if it takes three images to render a 24 point font you 
//    will end up with fontImage_0_24.tga through fontImage_2_24.tga
// 5. In future runs of the game, the system looks for these images and data files when a
//    specific point sized font is rendered and loads them for use. 
// 6. Because of the original beta nature of the FreeType code you will probably want to hand
//    touch the font bitmaps.
// 
// Currently a define in the project turns on or off the FreeType code which is currently 
// defined out. To pre-render new fonts you need enable the define ( BUILD_FREETYPE ) and 
// uncheck the exclude from build check box in the FreeType2 area of the Renderer project. 


#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include "../renderercommon/tr_public.h"

extern void R_IssuePendingRenderCommands( void );
extern qhandle_t RE_RegisterShaderNoMip( const char *name );
extern qhandle_t R_RegisterFontImage( const char *name, byte *rgba, int width, int height );	// NOTQ3L

#ifndef BUILD_FREETYPE
// NOTQ3L: TrueType fonts (Quake Live's) rasterised with stb_truetype
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_malloc( x, u ) ( (void)( u ), ri.Malloc( (int)( x ) ) )
#define STBTT_free( x, u ) ( (void)( u ), ( ( x ) ? ri.Free( x ) : (void)0 ) )
#define STBTT_assert( x ) ( (void)0 )
#include "../libstb/stb_truetype.h"
#endif

#ifdef BUILD_FREETYPE
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_ERRORS_H
#include FT_SYSTEM_H
#include FT_IMAGE_H
#include FT_OUTLINE_H

#define _FLOOR(x)  ((x) & -64)
#define _CEIL(x)   (((x)+63) & -64)
#define _TRUNC(x)  ((x) >> 6)

FT_Library ftLibrary = NULL;  
#endif

#define MAX_FONTS 16
static int registeredFontCount = 0;
static fontInfo_t registeredFont[MAX_FONTS];

#ifdef BUILD_FREETYPE
void R_GetGlyphInfo(FT_GlyphSlot glyph, int *left, int *right, int *width, int *top, int *bottom, int *height, int *pitch) {
	*left  = _FLOOR( glyph->metrics.horiBearingX );
	*right = _CEIL( glyph->metrics.horiBearingX + glyph->metrics.width );
	*width = _TRUNC(*right - *left);

	*top    = _CEIL( glyph->metrics.horiBearingY );
	*bottom = _FLOOR( glyph->metrics.horiBearingY - glyph->metrics.height );
	*height = _TRUNC( *top - *bottom );
	*pitch  = ( qtrue ? (*width+3) & -4 : (*width+7) >> 3 );
}


FT_Bitmap *R_RenderGlyph(FT_GlyphSlot glyph, glyphInfo_t* glyphOut) {
	FT_Bitmap  *bit2;
	int left, right, width, top, bottom, height, pitch, size;

	R_GetGlyphInfo(glyph, &left, &right, &width, &top, &bottom, &height, &pitch);

	if ( glyph->format == ft_glyph_format_outline ) {
		size   = pitch*height; 

		bit2 = ri.Malloc(sizeof(FT_Bitmap));

		bit2->width      = width;
		bit2->rows       = height;
		bit2->pitch      = pitch;
		bit2->pixel_mode = ft_pixel_mode_grays;
		//bit2->pixel_mode = ft_pixel_mode_mono;
		bit2->buffer     = ri.Malloc(pitch*height);
		bit2->num_grays = 256;

		Com_Memset( bit2->buffer, 0, size );

		FT_Outline_Translate( &glyph->outline, -left, -bottom );

		FT_Outline_Get_Bitmap( ftLibrary, &glyph->outline, bit2 );

		glyphOut->height = height;
		glyphOut->pitch = pitch;
		glyphOut->top = (glyph->metrics.horiBearingY >> 6) + 1;
		glyphOut->bottom = bottom;

		return bit2;
	} else {
		ri.Printf(PRINT_ALL, "Non-outline fonts are not supported\n");
	}
	return NULL;
}

static void WriteTGA (const char *filename, byte *data, int width, int height) {
	byte			*buffer;
	int				i, c;
	int             row;
	unsigned char  *flip;
	unsigned char  *src, *dst;

	buffer = ri.Malloc(width*height*4 + 18);
	Com_Memset (buffer, 0, 18);
	buffer[2] = 2;		// uncompressed type
	buffer[12] = width&255;
	buffer[13] = width>>8;
	buffer[14] = height&255;
	buffer[15] = height>>8;
	buffer[16] = 32;	// pixel size

	// swap rgb to bgr
	c = 18 + width * height * 4;
	for (i=18 ; i<c ; i+=4)
	{
		buffer[i] = data[i-18+2];		// blue
		buffer[i+1] = data[i-18+1];		// green
		buffer[i+2] = data[i-18+0];		// red
		buffer[i+3] = data[i-18+3];		// alpha
	}

	// flip upside down
	flip = (unsigned char *)ri.Malloc(width*4);
	for(row = 0; row < height/2; row++)
	{
		src = buffer + 18 + row * 4 * width;
		dst = buffer + 18 + (height - row - 1) * 4 * width;

		Com_Memcpy(flip, src, width*4);
		Com_Memcpy(src, dst, width*4);
		Com_Memcpy(dst, flip, width*4);
	}
	ri.Free(flip);

	ri.FS_WriteFile(filename, buffer, c);

	//f = fopen (filename, "wb");
	//fwrite (buffer, 1, c, f);
	//fclose (f);

	ri.Free (buffer);
}

static glyphInfo_t *RE_ConstructGlyphInfo(unsigned char *imageOut, int *xOut, int *yOut, int *maxHeight, FT_Face face, const unsigned char c, qboolean calcHeight) {
	int i;
	static glyphInfo_t glyph;
	unsigned char *src, *dst;
	float scaled_width, scaled_height;
	FT_Bitmap *bitmap = NULL;

	Com_Memset(&glyph, 0, sizeof(glyphInfo_t));
	// make sure everything is here
	if (face != NULL) {
		FT_Load_Glyph(face, FT_Get_Char_Index( face, c), FT_LOAD_DEFAULT );
		bitmap = R_RenderGlyph(face->glyph, &glyph);
		if (bitmap) {
			glyph.xSkip = (face->glyph->metrics.horiAdvance >> 6) + 1;
		} else {
			return &glyph;
		}

		if (glyph.height > *maxHeight) {
			*maxHeight = glyph.height;
		}

		if (calcHeight) {
			ri.Free(bitmap->buffer);
			ri.Free(bitmap);
			return &glyph;
		}

/*
		// need to convert to power of 2 sizes so we do not get 
		// any scaling from the gl upload
		for (scaled_width = 1 ; scaled_width < glyph.pitch ; scaled_width<<=1)
			;
		for (scaled_height = 1 ; scaled_height < glyph.height ; scaled_height<<=1)
			;
*/

		scaled_width = glyph.pitch;
		scaled_height = glyph.height;

		// we need to make sure we fit
		if (*xOut + scaled_width + 1 >= 255) {
			*xOut = 0;
			*yOut += *maxHeight + 1;
		}

		if (*yOut + *maxHeight + 1 >= 255) {
			*yOut = -1;
			*xOut = -1;
			ri.Free(bitmap->buffer);
			ri.Free(bitmap);
			return &glyph;
		}


		src = bitmap->buffer;
		dst = imageOut + (*yOut * 256) + *xOut;

		if (bitmap->pixel_mode == ft_pixel_mode_mono) {
			for (i = 0; i < glyph.height; i++) {
				int j;
				unsigned char *_src = src;
				unsigned char *_dst = dst;
				unsigned char mask = 0x80;
				unsigned char val = *_src;
				for (j = 0; j < glyph.pitch; j++) {
					if (mask == 0x80) {
						val = *_src++;
					}
					if (val & mask) {
						*_dst = 0xff;
					}
					mask >>= 1;

					if ( mask == 0 ) {
						mask = 0x80;
					}
					_dst++;
				}

				src += glyph.pitch;
				dst += 256;
			}
		} else {
			for (i = 0; i < glyph.height; i++) {
				Com_Memcpy(dst, src, glyph.pitch);
				src += glyph.pitch;
				dst += 256;
			}
		}

		// we now have an 8 bit per pixel grey scale bitmap 
		// that is width wide and pf->ftSize->metrics.y_ppem tall

		glyph.imageHeight = scaled_height;
		glyph.imageWidth = scaled_width;
		glyph.s = (float)*xOut / 256;
		glyph.t = (float)*yOut / 256;
		glyph.s2 = glyph.s + (float)scaled_width / 256;
		glyph.t2 = glyph.t + (float)scaled_height / 256;

		*xOut += scaled_width + 1;

		ri.Free(bitmap->buffer);
		ri.Free(bitmap);
	}

	return &glyph;
}
#endif

static int fdOffset;
static byte	*fdFile;

static int readInt( void ) {
	int i = ((unsigned int)fdFile[fdOffset] | ((unsigned int)fdFile[fdOffset+1]<<8) | ((unsigned int)fdFile[fdOffset+2]<<16) | ((unsigned int)fdFile[fdOffset+3]<<24));
	fdOffset += 4;
	return i;
}

typedef union {
	byte	fred[4];
	float	ffred;
} poor;

float readFloat( void ) {
	poor	me;
#if defined Q3_BIG_ENDIAN
	me.fred[0] = fdFile[fdOffset+3];
	me.fred[1] = fdFile[fdOffset+2];
	me.fred[2] = fdFile[fdOffset+1];
	me.fred[3] = fdFile[fdOffset+0];
#elif defined Q3_LITTLE_ENDIAN
	me.fred[0] = fdFile[fdOffset+0];
	me.fred[1] = fdFile[fdOffset+1];
	me.fred[2] = fdFile[fdOffset+2];
	me.fred[3] = fdFile[fdOffset+3];
#endif
	fdOffset += 4;
	return me.ffred;
}

#ifndef BUILD_FREETYPE
#define TTF_MIN_POINTS 6
#define TTF_MAX_POINTS 128
#define TTF_MAX_FILE ( 16 << 20 )

/*
NOTQ3L: stb_truetype reads a font where its tables point, unchecked. Before it does, check what it
will read for the glyphs drawn here: the table directory, head, maxp, hhea, hmtx, loca, the cmap
subtable it picks, and each outline, with composites of bounded depth and size whose transformed
points still fit its shorts. TrueType outlines only: no CFF.
*/
#define TTF_MAX_DEPTH 8
#define TTF_MAX_VERTS 32768
#define TTF_MAX_COORD 32000.0f

typedef struct {
	byte	state;	// 0 unchecked, 1 being checked, 2 good, 3 bad
	byte	depth;	// composite levels below it
	int		verts;	// the most vertices stb_truetype can build for it
	float	pts[4];	// its points: x0, y0, x1, y1
	float	all[4];	// the same box with the origin, which unused control points sit on
} ttfGlyph_t;

typedef struct {
	const byte	*d;
	unsigned	len, fontstart;
	unsigned	glyf, glyfLen, loca;
	int			longLoca, numGlyphs;
	ttfGlyph_t	*glyphs;
} ttfCheck_t;

typedef enum { TTF_GOOD, TTF_BAD, TTF_DEEP } ttfResult_t;

static unsigned TTF_U16( const byte *p ) { return ( p[0] << 8 ) | p[1]; }
static int TTF_S16( const byte *p ) { return (short)TTF_U16( p ); }
static unsigned TTF_U32( const byte *p ) { return ( (unsigned)p[0] << 24 ) | ( (unsigned)p[1] << 16 ) | ( (unsigned)p[2] << 8 ) | p[3]; }

// the table stb_truetype uses for a tag, the first one listed; 0 when missing or outside the file
static unsigned TTF_Table( const ttfCheck_t *t, const char *tag, unsigned *length ) {
	unsigned i, n = TTF_U16( t->d + t->fontstart + 4 );

	for ( i = 0; i < n; i++ ) {
		const byte *r = t->d + t->fontstart + 12 + 16 * i;
		if ( !memcmp( r, tag, 4 ) ) {
			unsigned off = TTF_U32( r + 8 ), l = TTF_U32( r + 12 );
			if ( off > t->len || l > t->len - off ) {
				return 0;
			}
			*length = l;
			return off;
		}
	}
	return 0;
}

// the subtable stbtt_InitFont picks, and every read stbtt_FindGlyphIndex makes in it
static qboolean TTF_CheckCmap( const ttfCheck_t *t ) {
	unsigned cmapLen, cmap, n, i, o = 0, avail, format;
	qboolean found = qfalse;
	const byte *sub;

	cmap = TTF_Table( t, "cmap", &cmapLen );
	if ( !cmap || cmapLen < 4 ) {
		return qfalse;
	}
	n = TTF_U16( t->d + cmap + 2 );
	if ( 4 + 8 * n > cmapLen ) {
		return qfalse;
	}
	for ( i = 0; i < n; i++ ) {
		const byte *r = t->d + cmap + 4 + 8 * i;
		unsigned platform = TTF_U16( r ), enc = TTF_U16( r + 2 );
		if ( platform == STBTT_PLATFORM_ID_UNICODE || ( platform == STBTT_PLATFORM_ID_MICROSOFT
			&& ( enc == STBTT_MS_EID_UNICODE_BMP || enc == STBTT_MS_EID_UNICODE_FULL ) ) ) {
			o = TTF_U32( r + 4 );
			found = qtrue;
		}
	}
	if ( !found || o >= cmapLen || cmapLen - o < 2 ) {
		return qfalse;
	}
	sub = t->d + cmap + o;
	avail = cmapLen - o;
	format = TTF_U16( sub );
	switch ( format ) {
	case 0:
		return avail >= 6 && TTF_U16( sub + 2 ) <= avail;
	case 6:
		return avail >= 10 && 10 + 2 * TTF_U16( sub + 8 ) <= avail;
	case 4: {
		unsigned segs, range, steps, reach;
		if ( avail < 16 ) {
			return qfalse;
		}
		segs = TTF_U16( sub + 6 ) >> 1;
		if ( !segs || 16 + 8 * segs > avail ) {
			return qfalse;
		}
		// the binary search steps by the font's own numbers: the farthest segment it can reach must exist
		range = TTF_U16( sub + 8 ) >> 1;
		steps = TTF_U16( sub + 10 );
		reach = TTF_U16( sub + 12 ) >> 1;
		if ( reach >= segs ) {
			return qfalse;
		}
		for ( i = 0; i < steps && range; i++ ) {
			range >>= 1;
			reach += range;
		}
		if ( reach >= segs ) {
			return qfalse;
		}
		for ( i = 0; i < segs; i++ ) {
			unsigned end = TTF_U16( sub + 14 + 2 * i );
			unsigned start = TTF_U16( sub + 16 + 2 * segs + 2 * i );
			unsigned at = 16 + 6 * segs + 2 * i, ro = TTF_U16( sub + at );
			if ( ro && start <= end && at + ro + 2 * ( end - start ) + 2 > avail ) {
				return qfalse;
			}
		}
		return qtrue;
	}
	case 12:
	case 13:
		return avail >= 16 && TTF_U32( sub + 12 ) <= ( avail - 16 ) / 12;
	default:
		return qtrue;	// stb_truetype maps nothing through it
	}
}

static void TTF_Grow( float *box, float x, float y ) {
	if ( x < box[0] ) box[0] = x;
	if ( y < box[1] ) box[1] = y;
	if ( x > box[2] ) box[2] = x;
	if ( y > box[3] ) box[3] = y;
}

// walks a simple outline the way stbtt__GetGlyphShapeTT does
static qboolean TTF_CheckSimple( const ttfCheck_t *t, unsigned g, unsigned end, int contours, ttfGlyph_t *out ) {
	const byte *d = t->d;
	unsigned p = g + 10, i, n, last = 0, ins, start;
	byte *flags, f = 0, repeat = 0;
	int x, y;
	qboolean ok = qfalse;

	if ( p + 2 * contours + 2 > end ) {
		return qfalse;
	}
	for ( i = 0; i < (unsigned)contours; i++ ) {
		unsigned e = TTF_U16( d + p + 2 * i );
		if ( i && e <= last ) {
			return qfalse;	// stb_truetype starts a contour at each end point in turn
		}
		last = e;
	}
	n = last + 1;
	ins = TTF_U16( d + p + 2 * contours );
	p += 2 * contours + 2 + ins;
	if ( p > end ) {
		return qfalse;
	}
	flags = ri.Malloc( n );
	for ( i = 0; i < n; i++ ) {
		if ( !repeat ) {
			if ( p >= end ) goto done;
			f = d[p++];
			if ( f & 8 ) {
				if ( p >= end ) goto done;
				repeat = d[p++];
			}
		} else {
			repeat--;
		}
		flags[i] = f;
	}
	// a contour of one point off the curve makes stb_truetype read past the outline
	for ( start = i = 0; i < (unsigned)contours; i++ ) {
		unsigned e = TTF_U16( d + g + 10 + 2 * i );
		if ( e == start && !( flags[e] & 1 ) ) {
			goto done;
		}
		start = e + 1;
	}
	out->pts[0] = out->pts[1] = 32767.0f;
	out->pts[2] = out->pts[3] = -32768.0f;
	for ( x = i = 0; i < n; i++ ) {
		if ( flags[i] & 2 ) {
			if ( p >= end ) goto done;
			x += ( flags[i] & 16 ) ? d[p] : -d[p];
			p++;
		} else if ( !( flags[i] & 16 ) ) {
			if ( p + 2 > end ) goto done;
			x += TTF_S16( d + p );
			p += 2;
		}
		out->pts[0] = MIN( out->pts[0], (short)x );
		out->pts[2] = MAX( out->pts[2], (short)x );
	}
	for ( y = i = 0; i < n; i++ ) {
		if ( flags[i] & 4 ) {
			if ( p >= end ) goto done;
			y += ( flags[i] & 32 ) ? d[p] : -d[p];
			p++;
		} else if ( !( flags[i] & 32 ) ) {
			if ( p + 2 > end ) goto done;
			y += TTF_S16( d + p );
			p += 2;
		}
		out->pts[1] = MIN( out->pts[1], (short)y );
		out->pts[3] = MAX( out->pts[3], (short)y );
	}
	out->verts = n + 2 * contours;
	ok = qtrue;
done:
	ri.Free( flags );
	return ok;
}

static ttfResult_t TTF_CheckGlyph( ttfCheck_t *t, int index, int level );

// walks a composite the way stbtt__GetGlyphShapeTT does, through each part's transform
static ttfResult_t TTF_CheckComposite( ttfCheck_t *t, unsigned g, unsigned end, int level, ttfGlyph_t *out ) {
	const byte *d = t->d;
	unsigned p = g + 10, flags;
	int part, depth = 0, verts = 0;
	ttfResult_t r;

	out->pts[0] = out->pts[1] = 32767.0f;
	out->pts[2] = out->pts[3] = -32768.0f;
	do {
		float m[6] = { 1, 0, 0, 1, 0, 0 }, sx, sy, corner[2][4];
		const ttfGlyph_t *c;
		int j, k;

		if ( p + 4 > end ) {
			return TTF_BAD;
		}
		flags = TTF_U16( d + p );
		part = TTF_U16( d + p + 2 );
		p += 4;
		if ( !( flags & 2 ) ) {
			return TTF_BAD;	// point matching, which stb_truetype misreads
		}
		if ( flags & 1 ) {
			if ( p + 4 > end ) return TTF_BAD;
			m[4] = TTF_S16( d + p );
			m[5] = TTF_S16( d + p + 2 );
			p += 4;
		} else {
			if ( p + 2 > end ) return TTF_BAD;
			m[4] = (signed char)d[p];
			m[5] = (signed char)d[p + 1];
			p += 2;
		}
		if ( flags & 8 ) {
			if ( p + 2 > end ) return TTF_BAD;
			m[0] = m[3] = TTF_S16( d + p ) / 16384.0f;
			p += 2;
		} else if ( flags & 64 ) {
			if ( p + 4 > end ) return TTF_BAD;
			m[0] = TTF_S16( d + p ) / 16384.0f;
			m[3] = TTF_S16( d + p + 2 ) / 16384.0f;
			p += 4;
		} else if ( flags & 128 ) {
			if ( p + 8 > end ) return TTF_BAD;
			for ( j = 0; j < 4; j++ ) {
				m[j] = TTF_S16( d + p + 2 * j ) / 16384.0f;
			}
			p += 8;
		}
		if ( part >= t->numGlyphs ) {
			return TTF_BAD;
		}
		r = TTF_CheckGlyph( t, part, level + 1 );
		if ( r != TTF_GOOD ) {
			return r;
		}
		c = &t->glyphs[part];
		depth = MAX( depth, c->depth + 1 );
		if ( !c->verts ) {
			continue;
		}
		verts += c->verts;
		if ( verts > TTF_MAX_VERTS ) {
			return TTF_BAD;
		}
		// a box maps inside its corners' images; stb_truetype stores each transformed coordinate in a short
		sx = sqrtf( m[0] * m[0] + m[1] * m[1] );
		sy = sqrtf( m[2] * m[2] + m[3] * m[3] );
		for ( k = 0; k < 2; k++ ) {
			const float *b = k ? c->all : c->pts;
			corner[k][0] = corner[k][1] = 1e9f;
			corner[k][2] = corner[k][3] = -1e9f;
			for ( j = 0; j < 4; j++ ) {
				float x = b[( j & 1 ) ? 2 : 0], y = b[( j & 2 ) ? 3 : 1];
				TTF_Grow( corner[k], sx * ( m[0] * x + m[2] * y + m[4] ), sy * ( m[1] * x + m[3] * y + m[5] ) );
			}
		}
		for ( j = 0; j < 4; j++ ) {
			if ( corner[1][j] < -TTF_MAX_COORD || corner[1][j] > TTF_MAX_COORD ) {
				return TTF_BAD;
			}
		}
		TTF_Grow( out->pts, corner[0][0], corner[0][1] );
		TTF_Grow( out->pts, corner[0][2], corner[0][3] );
	} while ( flags & 32 );
	out->depth = depth;
	out->verts = verts;
	return TTF_GOOD;
}

static ttfResult_t TTF_CheckGlyph( ttfCheck_t *t, int index, int level ) {
	ttfGlyph_t *gl = &t->glyphs[index];
	unsigned g, end;
	ttfResult_t r = TTF_GOOD;

	if ( gl->state == 2 ) {
		return level + gl->depth >= TTF_MAX_DEPTH ? TTF_DEEP : TTF_GOOD;
	}
	if ( gl->state == 1 || gl->state == 3 ) {
		return TTF_BAD;
	}
	if ( level >= TTF_MAX_DEPTH ) {
		return TTF_DEEP;
	}
	if ( t->longLoca ) {
		g = TTF_U32( t->d + t->loca + 4 * index );
		end = TTF_U32( t->d + t->loca + 4 * index + 4 );
	} else {
		g = 2 * TTF_U16( t->d + t->loca + 2 * index );
		end = 2 * TTF_U16( t->d + t->loca + 2 * index + 2 );
	}
	Com_Memset( gl, 0, sizeof( *gl ) );
	if ( g > end || end > t->glyfLen || ( g < end && end - g < 10 ) ) {
		gl->state = 3;
		return TTF_BAD;
	}
	if ( g < end ) {
		int contours = TTF_S16( t->d + t->glyf + g );
		gl->state = 1;
		if ( contours > 0 ) {
			r = TTF_CheckSimple( t, t->glyf + g, t->glyf + end, contours, gl ) ? TTF_GOOD : TTF_BAD;
		} else if ( contours < 0 ) {
			r = TTF_CheckComposite( t, t->glyf + g, t->glyf + end, level, gl );
		}
	}
	if ( r == TTF_DEEP ) {
		gl->state = 0;	// too deep from here; it may still be drawn on its own
		return r;
	}
	if ( r == TTF_GOOD ) {
		if ( !gl->verts ) {
			gl->pts[0] = gl->pts[1] = gl->pts[2] = gl->pts[3] = 0;
		}
		Com_Memcpy( gl->all, gl->pts, sizeof( gl->all ) );
		TTF_Grow( gl->all, 0, 0 );
	}
	gl->state = r == TTF_GOOD ? 2 : 3;
	return r;
}

// the font's tables; ri.Free( t->glyphs ) when done
static qboolean TTF_CheckFont( ttfCheck_t *t, const byte *data, unsigned len ) {
	unsigned headLen, head, maxpLen, maxp, hheaLen, hhea, hmtxLen, locaLen, numLong, upem;

	Com_Memset( t, 0, sizeof( *t ) );
	if ( len < 64 || len > TTF_MAX_FILE ) {
		return qfalse;
	}
	t->d = data;
	t->len = len;
	if ( stbtt_GetFontOffsetForIndex( data, 0 ) < 0 ) {
		return qfalse;
	}
	t->fontstart = (unsigned)stbtt_GetFontOffsetForIndex( data, 0 );
	if ( t->fontstart > len - 12 || 16 * TTF_U16( data + t->fontstart + 4 ) > len - 12 - t->fontstart ) {
		return qfalse;
	}
	head = TTF_Table( t, "head", &headLen );
	maxp = TTF_Table( t, "maxp", &maxpLen );
	hhea = TTF_Table( t, "hhea", &hheaLen );
	t->loca = TTF_Table( t, "loca", &locaLen );
	t->glyf = TTF_Table( t, "glyf", &t->glyfLen );
	if ( !head || headLen < 54 || !maxp || maxpLen < 6 || !hhea || hheaLen < 36
		|| !TTF_Table( t, "hmtx", &hmtxLen ) || !t->loca || !t->glyf || !TTF_CheckCmap( t ) ) {
		return qfalse;
	}
	upem = TTF_U16( data + head + 18 );
	t->longLoca = TTF_U16( data + head + 50 );
	t->numGlyphs = TTF_U16( data + maxp + 4 );
	numLong = TTF_U16( data + hhea + 34 );
	if ( upem < 16 || upem > 16384 || t->longLoca > 1 || !t->numGlyphs || !numLong || numLong > (unsigned)t->numGlyphs
		|| hmtxLen < 4 * numLong + 2 * ( t->numGlyphs - numLong )
		|| locaLen < ( t->numGlyphs + 1u ) * ( t->longLoca ? 4 : 2 ) ) {
		return qfalse;
	}
	t->glyphs = ri.Malloc( t->numGlyphs * sizeof( *t->glyphs ) );
	Com_Memset( t->glyphs, 0, t->numGlyphs * sizeof( *t->glyphs ) );
	return qtrue;
}

/*
NOTQ3L: a .ttf from the game data, rasterised once per point size into one atlas.
Metrics follow the FreeType path: pixels at 72 dpi, glyphScale relative to 48 points.
*/
static qboolean R_RegisterTTF( const char *fontName, int pointSize, fontInfo_t *font, const char *cacheName ) {
	static const int atlasSizes[] = { 256, 512, 1024, 2048 };
	stbtt_fontinfo info;
	ttfCheck_t check;
	unsigned char *bitmaps[GLYPHS_PER_FONT];
	int boxes[GLYPHS_PER_FONT][4];	// x offset, width, top, height
	void *faceData;
	byte *atlas = NULL, *rgba;
	float scale;
	int len, i, a, size = 0, x, y, rowH;
	qhandle_t h;

	if ( pointSize < TTF_MIN_POINTS || pointSize > TTF_MAX_POINTS ) {
		ri.Printf( PRINT_WARNING, "RE_RegisterFont: %s at %i points is outside %i-%i.\n", fontName, pointSize, TTF_MIN_POINTS, TTF_MAX_POINTS );
		return qfalse;
	}
	len = ri.FS_ReadFile( fontName, &faceData );
	if ( len <= 0 || !faceData ) {
		return qfalse;
	}
	if ( !TTF_CheckFont( &check, faceData, len ) || !stbtt_InitFont( &info, faceData, check.fontstart ) ) {
		ri.Printf( PRINT_WARNING, "RE_RegisterFont: %s is not a TrueType font this game can read.\n", fontName );
		if ( check.glyphs ) {
			ri.Free( check.glyphs );
		}
		ri.FS_FreeFile( faceData );
		return qfalse;
	}
	scale = stbtt_ScaleForMappingEmToPixels( &info, (float)pointSize );

	Com_Memset( font, 0, sizeof( *font ) );
	Com_Memset( bitmaps, 0, sizeof( bitmaps ) );
	Com_Memset( boxes, 0, sizeof( boxes ) );
	for ( i = GLYPH_START; i <= GLYPH_END; i++ ) {
		int cp, g, adv, lsb, x0, y0, x1, y1, w, hgt, left;
		unsigned char *bm;

		if ( i < 32 || ( i >= 127 && i < 160 ) ) {
			continue;
		}
		cp = i;	// Latin-1
		g = stbtt_FindGlyphIndex( &info, cp );
		if ( ( g <= 0 && cp != ' ' ) || g < 0 || g >= check.numGlyphs || TTF_CheckGlyph( &check, g, 0 ) != TTF_GOOD ) {
			continue;
		}
		stbtt_GetGlyphHMetrics( &info, g, &adv, &lsb );
		font->glyphs[i].xSkip = (int)( adv * scale + 0.5f );
		if ( !check.glyphs[g].verts ) {
			continue;
		}
		// the font's box for the glyph, grown to every point, so nothing is drawn outside the bitmap
		{
			float b[4];
			x0 = y0 = x1 = y1 = 0;
			stbtt_GetGlyphBox( &info, g, &x0, &y0, &x1, &y1 );
			b[0] = x0; b[1] = y0; b[2] = x1; b[3] = y1;
			TTF_Grow( b, check.glyphs[g].pts[0], check.glyphs[g].pts[1] );
			TTF_Grow( b, check.glyphs[g].pts[2], check.glyphs[g].pts[3] );
			x0 = (int)floorf( b[0] * scale );
			y0 = (int)floorf( -b[3] * scale );
			x1 = (int)ceilf( b[2] * scale );
			y1 = (int)ceilf( -b[1] * scale );
		}
		left = x0 < 0 ? x0 : 0;
		w = x1 - left;
		hgt = y1 - y0;
		if ( x1 <= x0 || hgt <= 0 || w > 4 * TTF_MAX_POINTS || hgt > 4 * TTF_MAX_POINTS ) {
			continue;
		}
		bm = ri.Malloc( w * hgt );
		Com_Memset( bm, 0, w * hgt );
		{
			stbtt__bitmap out;
			stbtt_vertex *v;
			int nv = stbtt_GetGlyphShape( &info, g, &v );
			out.w = x1 - x0;
			out.h = hgt;
			out.stride = w;
			out.pixels = bm + ( x0 - left );
			if ( nv > 0 ) {
				stbtt_Rasterize( &out, 0.35f, v, nv, scale, scale, 0.0f, 0.0f, x0, y0, 1, NULL );
			}
			stbtt_FreeShape( &info, v );
		}
		bitmaps[i] = bm;
		boxes[i][0] = left;
		boxes[i][1] = w;
		boxes[i][2] = -y0;
		boxes[i][3] = hgt;
	}
	ri.Free( check.glyphs );
	ri.FS_FreeFile( faceData );

	// shelf packing with a pixel of space around each glyph
	for ( a = 0; a < ARRAY_LEN( atlasSizes ) && !size; a++ ) {
		int s = atlasSizes[a];
		x = y = rowH = 0;
		for ( i = GLYPH_START; i <= GLYPH_END; i++ ) {
			if ( !bitmaps[i] ) {
				continue;
			}
			if ( x + boxes[i][1] + 2 > s ) {
				x = 0;
				y += rowH;
				rowH = 0;
			}
			if ( boxes[i][3] + 2 > rowH ) {
				rowH = boxes[i][3] + 2;
			}
			x += boxes[i][1] + 2;
		}
		if ( y + rowH <= s ) {
			size = s;
		}
	}
	if ( !size ) {
		ri.Printf( PRINT_WARNING, "RE_RegisterFont: %s at %i points does not fit a 2048 atlas.\n", fontName, pointSize );
		for ( i = GLYPH_START; i <= GLYPH_END; i++ ) {
			if ( bitmaps[i] ) {
				ri.Free( bitmaps[i] );
			}
		}
		return qfalse;
	}

	atlas = ri.Malloc( size * size );
	Com_Memset( atlas, 0, size * size );
	x = y = rowH = 0;
	for ( i = GLYPH_START; i <= GLYPH_END; i++ ) {
		glyphInfo_t *gl = &font->glyphs[i];
		int r;

		if ( !bitmaps[i] ) {
			continue;
		}
		if ( x + boxes[i][1] + 2 > size ) {
			x = 0;
			y += rowH;
			rowH = 0;
		}
		if ( boxes[i][3] + 2 > rowH ) {
			rowH = boxes[i][3] + 2;
		}
		for ( r = 0; r < boxes[i][3]; r++ ) {
			Com_Memcpy( atlas + ( y + 1 + r ) * size + x + 1, bitmaps[i] + r * boxes[i][1], boxes[i][1] );
		}
		gl->height = boxes[i][3];
		gl->top = boxes[i][2];
		gl->bottom = boxes[i][2] - boxes[i][3];
		gl->pitch = boxes[i][1];
		gl->imageWidth = boxes[i][1];
		gl->imageHeight = boxes[i][3];
		gl->s = (float)( x + 1 ) / size;
		gl->t = (float)( y + 1 ) / size;
		gl->s2 = (float)( x + 1 + boxes[i][1] ) / size;
		gl->t2 = (float)( y + 1 + boxes[i][3] ) / size;
		x += boxes[i][1] + 2;
		ri.Free( bitmaps[i] );
	}

	rgba = ri.Malloc( size * size * 4 );
	for ( i = 0; i < size * size; i++ ) {
		rgba[i*4+0] = rgba[i*4+1] = rgba[i*4+2] = 255;
		rgba[i*4+3] = atlas[i];
	}
	ri.Free( atlas );
	h = R_RegisterFontImage( va( "*%s", cacheName ), rgba, size, size );
	ri.Free( rgba );

	for ( i = GLYPH_START; i <= GLYPH_END; i++ ) {
		font->glyphs[i].glyph = h;
		Q_strncpyz( font->glyphs[i].shaderName, va( "*%s", cacheName ), sizeof( font->glyphs[i].shaderName ) );
	}
	font->glyphScale = 48.0f / pointSize;
	Q_strncpyz( font->name, cacheName, sizeof( font->name ) );
	return qtrue;
}
#endif

void RE_RegisterFont(const char *fontName, int pointSize, fontInfo_t *font) {
#ifdef BUILD_FREETYPE
	FT_Face face;
	int j, k, xOut, yOut, lastStart, imageNumber;
	int scaledSize, newSize, maxHeight, left;
	unsigned char *out, *imageBuff;
	glyphInfo_t *glyph;
	image_t *image;
	qhandle_t h;
	float max;
	float dpi = 72;
	float glyphScale;
#endif
	void *faceData;
	int i, len;
	char name[1024];

	if (!fontName) {
		ri.Printf(PRINT_ALL, "RE_RegisterFont: called with empty name\n");
		return;
	}

	if (pointSize <= 0) {
		pointSize = 12;
	}

	//R_IssuePendingRenderCommands();

	if (registeredFontCount >= MAX_FONTS) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: Too many fonts registered already.\n");
		return;
	}

#ifndef BUILD_FREETYPE
	if (COM_CompareExtension(fontName, ".ttf")) {
		Com_sprintf(name, sizeof(name), "%s_%i", fontName, pointSize);
		for (i = 0; i < registeredFontCount; i++) {
			if (Q_stricmp(name, registeredFont[i].name) == 0) {
				Com_Memcpy(font, &registeredFont[i], sizeof(fontInfo_t));
				return;
			}
		}
		if (R_RegisterTTF(fontName, pointSize, font, name)) {
			Com_Memcpy(&registeredFont[registeredFontCount++], font, sizeof(fontInfo_t));
		}
		return;
	}
#endif

	Com_sprintf(name, sizeof(name), "fonts/fontImage_%i.dat",pointSize);
	for (i = 0; i < registeredFontCount; i++) {
		if (Q_stricmp(name, registeredFont[i].name) == 0) {
			Com_Memcpy(font, &registeredFont[i], sizeof(fontInfo_t));
			return;
		}
	}

	len = ri.FS_ReadFile(name, NULL);
	if (len == sizeof(fontInfo_t)) {
		ri.FS_ReadFile(name, &faceData);
		fdOffset = 0;
		fdFile = faceData;
		for(i=0; i<GLYPHS_PER_FONT; i++) {
			font->glyphs[i].height		= readInt();
			font->glyphs[i].top			= readInt();
			font->glyphs[i].bottom		= readInt();
			font->glyphs[i].pitch		= readInt();
			font->glyphs[i].xSkip		= readInt();
			font->glyphs[i].imageWidth	= readInt();
			font->glyphs[i].imageHeight = readInt();
			font->glyphs[i].s			= readFloat();
			font->glyphs[i].t			= readFloat();
			font->glyphs[i].s2			= readFloat();
			font->glyphs[i].t2			= readFloat();
			font->glyphs[i].glyph		= readInt();
			Q_strncpyz(font->glyphs[i].shaderName, (const char *)&fdFile[fdOffset], sizeof(font->glyphs[i].shaderName));
			fdOffset += sizeof(font->glyphs[i].shaderName);
		}
		font->glyphScale = readFloat();
		Com_Memcpy(font->name, &fdFile[fdOffset], MAX_QPATH);

//		Com_Memcpy(font, faceData, sizeof(fontInfo_t));
		Q_strncpyz(font->name, name, sizeof(font->name));
		for (i = GLYPH_START; i <= GLYPH_END; i++) {
			font->glyphs[i].glyph = RE_RegisterShaderNoMip(font->glyphs[i].shaderName);
		}
		Com_Memcpy(&registeredFont[registeredFontCount++], font, sizeof(fontInfo_t));
		ri.FS_FreeFile(faceData);
		return;
	}

#ifndef BUILD_FREETYPE
	ri.Printf(PRINT_WARNING, "RE_RegisterFont: FreeType code not available\n");
#else
	if (ftLibrary == NULL) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: FreeType not initialized.\n");
		return;
	}

	len = ri.FS_ReadFile(fontName, &faceData);
	if (len <= 0) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: Unable to read font file '%s'\n", fontName);
		return;
	}

	// allocate on the stack first in case we fail
	if (FT_New_Memory_Face( ftLibrary, faceData, len, 0, &face )) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: FreeType, unable to allocate new face.\n");
		return;
	}


	if (FT_Set_Char_Size( face, pointSize << 6, pointSize << 6, dpi, dpi)) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: FreeType, unable to set face char size.\n");
		return;
	}

	//*font = &registeredFonts[registeredFontCount++];

	// make a 256x256 image buffer, once it is full, register it, clean it and keep going 
	// until all glyphs are rendered

	out = ri.Malloc(256*256);
	if (out == NULL) {
		ri.Printf(PRINT_WARNING, "RE_RegisterFont: ri.Malloc failure during output image creation.\n");
		return;
	}
	Com_Memset(out, 0, 256*256);

	maxHeight = 0;

	for (i = GLYPH_START; i <= GLYPH_END; i++) {
		RE_ConstructGlyphInfo(out, &xOut, &yOut, &maxHeight, face, (unsigned char)i, qtrue);
	}

	xOut = 0;
	yOut = 0;
	i = GLYPH_START;
	lastStart = i;
	imageNumber = 0;

	while ( i <= GLYPH_END + 1 ) {

		if ( i == GLYPH_END + 1 ) {
			// upload/save current image buffer
			xOut = yOut = -1;
		} else {
			glyph = RE_ConstructGlyphInfo(out, &xOut, &yOut, &maxHeight, face, (unsigned char)i, qfalse);
		}

		if (xOut == -1 || yOut == -1)  {
			// ran out of room
			// we need to create an image from the bitmap, set all the handles in the glyphs to this point
			// 

			scaledSize = 256*256;
			newSize = scaledSize * 4;
			imageBuff = ri.Malloc(newSize);
			left = 0;
			max = 0;
			for ( k = 0; k < (scaledSize) ; k++ ) {
				if (max < out[k]) {
					max = out[k];
				}
			}

			if (max > 0) {
				max = 255/max;
			}

			for ( k = 0; k < (scaledSize) ; k++ ) {
				imageBuff[left++] = 255;
				imageBuff[left++] = 255;
				imageBuff[left++] = 255;

				imageBuff[left++] = ((float)out[k] * max);
			}

			Com_sprintf (name, sizeof(name), "fonts/fontImage_%i_%i.tga", imageNumber++, pointSize);
			if (r_saveFontData->integer) { 
				WriteTGA(name, imageBuff, 256, 256);
			}

			//Com_sprintf (name, sizeof(name), "fonts/fontImage_%i_%i", imageNumber++, pointSize);
			image = R_CreateImage(name, NULL, imageBuff, 256, 256, IMGFLAG_CLAMPTOEDGE );
			h = RE_RegisterShaderFromImage(name, LIGHTMAP_2D, image, qfalse);
			for (j = lastStart; j < i; j++) {
				font->glyphs[j].glyph = h;
				Q_strncpyz(font->glyphs[j].shaderName, name, sizeof(font->glyphs[j].shaderName));
			}
			lastStart = i;
			Com_Memset(out, 0, 256*256);
			xOut = 0;
			yOut = 0;
			ri.Free(imageBuff);
			if ( i == GLYPH_END + 1 )
				i++;
		} else {
			Com_Memcpy(&font->glyphs[i], glyph, sizeof(glyphInfo_t));
			i++;
		}
	}

	// change the scale to be relative to 1 based on 72 dpi ( so dpi of 144 means a scale of .5 )
	glyphScale = 72.0f / dpi;

	// we also need to adjust the scale based on point size relative to 48 points as the ui scaling is based on a 48 point font
	glyphScale *= 48.0f / pointSize;

	registeredFont[registeredFontCount].glyphScale = glyphScale;
	font->glyphScale = glyphScale;
	Com_Memcpy(&registeredFont[registeredFontCount++], font, sizeof(fontInfo_t));

	if (r_saveFontData->integer) {
		ri.FS_WriteFile(va("fonts/fontImage_%i.dat", pointSize), font, sizeof(fontInfo_t));
	}

	ri.Free(out);

	ri.FS_FreeFile(faceData);
#endif
}



void R_InitFreeType(void) {
#ifdef BUILD_FREETYPE
	if (FT_Init_FreeType( &ftLibrary )) {
		ri.Printf(PRINT_WARNING, "R_InitFreeType: Unable to initialize FreeType.\n");
	}
#endif
	registeredFontCount = 0;
}


void R_DoneFreeType(void) {
#ifdef BUILD_FREETYPE
	if (ftLibrary) {
		FT_Done_FreeType( ftLibrary );
		ftLibrary = NULL;
	}
#endif
	registeredFontCount = 0;
}

