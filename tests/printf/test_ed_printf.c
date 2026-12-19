/*
gpl-defrag: the game code's own printf (ED_vsnprintf in bg_misc.c) and Com_sprintf, with the sanitizers.
Each case is formatted at every buffer size from 0 to past its length: the result must be the full output cut to
size - 1 and closed, never a byte more, and the return value the full length.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../code/game/q_shared.h"
#include "../../code/game/bg_public.h"

void QDECL Com_Error( int level, const char *fmt, ... ) { fprintf( stderr, "Com_Error: %s\n", fmt ); abort(); }
void QDECL Com_Printf( const char *fmt, ... ) { }

static int failed;

static int Fmt( char *buf, int size, const char *fmt, ... ) {
	va_list ap;
	int n;

	va_start( ap, fmt );
	n = ED_vsnprintf( buf, size, fmt, ap );
	va_end( ap );
	return n;
}

#define CASE( want, ... ) Check( __LINE__, want, __VA_ARGS__ )

static void Check( int line, const char *want, const char *fmt, ... ) {
	char full[4096];
	int len = (int)strlen( want ), size;
	va_list ap;

	for ( size = 0; size <= len + 2; size++ ) {
		char *buf = malloc( size ? size : 1 );	/* exactly size bytes: ASan sees a write past them */
		int n;

		va_start( ap, fmt );
		n = ED_vsnprintf( size ? buf : NULL, size, fmt, ap );
		va_end( ap );
		if ( n != len || ( size && ( strncmp( buf, want, size - 1 ) || buf[ size - 1 < len ? size - 1 : len ] ) ) ) {
			printf( "line %d, size %d: got %d \"%.*s\", want %d \"%s\"\n", line, size, n, size, size ? buf : "", len, want );
			failed++;
		}
		free( buf );
	}
	va_start( ap, fmt );
	ED_vsnprintf( full, sizeof( full ), fmt, ap );
	va_end( ap );
	if ( strcmp( full, want ) ) {
		printf( "line %d: got \"%s\", want \"%s\"\n", line, full, want );
		failed++;
	}
}

int main( void ) {
	char small[8], big[300];
	int n;

	CASE( "", "" );
	CASE( "plain text", "plain text" );
	CASE( "100%", "100%%" );
	CASE( "42 -7 0", "%i %d %i", 42, -7, 0 );
	CASE( "-2147483648 2147483647", "%i %i", INT_MIN, INT_MAX );
	CASE( "  42|42   |00042", "%4i|%-5i|%05i", 42, 42, 42 );
	CASE( "x", "%c", 'x' );
	CASE( "abc|abc  |abc  |ab", "%s|%5s|%-5s|%.2s", "abc", "abc", "abc", "abc" );
	CASE( "(null)", "%s", (char *)NULL );
	CASE( "1.500000 -2.25 3", "%f %.2f %.0f", 1.5, -2.25, 3.0 );
	CASE( "  1.5", "%5.1f", 1.5 );
	CASE( "ab|a7b", "a%Rib|a%Rib", 0, 7 );	/* %R: nothing for a zero; %s always pads on the right */
	CASE( "scores 1 2 3", "scores %i %i %i", 1, 2, 3 );
	CASE( "map \"st1\"\n", "map \"%s\"\n", "st1" );
	CASE( "end", "end%" );

	/* Com_sprintf cuts to fit and returns what it wrote */
	n = Com_sprintf( small, sizeof( small ), "%s", "a long string" );
	if ( n != 7 || strcmp( small, "a long " ) ) {
		printf( "Com_sprintf: got %d \"%s\"\n", n, small );
		failed++;
	}
	memset( big, 'h', sizeof( big ) - 1 );
	big[ sizeof( big ) - 1 ] = '\0';
	n = Com_sprintf( small, sizeof( small ), "hud/%s.cfg", big );
	if ( n != 7 || strcmp( small, "hud/hhh" ) ) {
		printf( "Com_sprintf: got %d \"%s\"\n", n, small );
		failed++;
	}
	/* a width too long to hold in an int is held back, not overflowed; the output is still cut to fit */
	n = Fmt( small, sizeof( small ), "%99999999999i", 0 );
	if ( n < 100000 || strcmp( small, "       " ) ) {
		printf( "huge width: got %d \"%s\"\n", n, small );
		failed++;
	}
	printf( "%s\n", failed ? "FAILED" : "ok" );
	return failed != 0;
}
