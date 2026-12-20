/*
gpl-defrag fuzz target (from NOTQ3L): a player name from userinfo through Q_CleanName, then drawn code by code with Q_TextCode.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "q_shared.h"

void QDECL Com_Error( int level, const char *fmt, ... ) {
	abort();
}

void QDECL Com_Printf( const char *fmt, ... ) {
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	char *in;
	char out[36];	/* MAX_NETNAME */
	textState_t st;
	vec4_t c;
	const char *p;
	int n, outSize, open;

	if ( size < 1 ) {
		return 0;
	}
	outSize = 1 + data[0] % sizeof( out );
	in = malloc( size );
	memcpy( in, data + 1, size - 1 );
	in[size - 1] = 0;

	Q_CleanName( in, out, outSize, size & 1 ? "UnnamedPlayer" : NULL );
	if ( (int)strlen( out ) >= outSize ) {
		abort();
	}

	/* what is left: printable, every caret run ending in a digit colour or a whole effect, no effect open at the end */
	open = 0;
	for ( p = out; *p; ) {
		if ( (unsigned char)*p < ' ' || (unsigned char)*p > '~' ) {
			abort();
		}
		/* a caret before a caret is drawn; the last of a run starts a code */
		if ( *p != Q_COLOR_ESCAPE || p[1] == Q_COLOR_ESCAPE ) {
			p++;
			continue;
		}
		n = Q_TextCodeLen( p );
		if ( n == 2 ? !( p[1] >= '0' && p[1] <= '9' ) : n < 3 ) {
			abort();
		}
		if ( n > 2 ) {
			open = p[2] != 'n';
		}
		p += n;
	}
	if ( open && !( size & 1 && !strncmp( out, "UnnamedPlayer", strlen( out ) ) ) ) {
		abort();
	}

	/* the raw input drawn, as a cgame draws any text */
	q_textEffects = size & 2 ? 1 : 0;
	Q_TextStateInit( &st, colorWhite, (int)size * 977 - 50000 );
	for ( p = in; *p; ) {
		if ( ( n = Q_TextCode( p, &st ) ) != 0 ) {
			p += n;
			continue;
		}
		Q_TextGlyph( &st, 1.0f, c );
		if ( c[3] < 0.0f || c[3] > 1.0f || c[0] < 0.0f || c[0] > 1.0f || c[1] < 0.0f || c[1] > 1.0f || c[2] < 0.0f || c[2] > 1.0f ) {
			abort();
		}
		p++;
	}
	free( in );
	return 0;
}
