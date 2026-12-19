/*
NOTQ3L fuzz target: the text tokenizer shaders, entity strings, configs and arenas go through, and info strings.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	char *text = malloc( size + 1 );
	const char *p;
	char info[MAX_INFO_STRING];
	char key[BIG_INFO_KEY], value[BIG_INFO_VALUE];
	const char *s;
	int i;

	memcpy( text, data, size );
	text[size] = 0;

	p = text;
	COM_BeginParseSession( "fuzz" );
	for ( i = 0; i < 100000; i++ ) {
		const char *t = COM_ParseExt( &p, qtrue );
		if ( !t[0] && !p )
			break;
		if ( !t[0] && !*p )
			break;
	}
	p = text;
	SkipBracedSection( &p, 0 );

	Q_strncpyz( info, text, sizeof( info ) );
	s = info;
	for ( i = 0; i < 256 && s; i++ ) {
		s = Info_NextPair( s, key, value );
		if ( !key[0] )
			break;
	}
	Info_ValueForKey( info, "name" );
	Info_SetValueForKey( info, "fuzz", "1" );
	Info_RemoveKey( info, "fuzz" );
	free( text );
	return 0;
}
