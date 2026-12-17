/*
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.

mappool.h -- one reader of Quake Live's map pool lines ("mapname|factoryid"), for the engine's
startRandomMap and the modules' g_mappool.c. Blank lines and # or // comments are skipped.
*/
#ifndef MAPPOOL_H
#define MAPPOOL_H

#define MAPPOOL_MAX_FILE	32768
#define MAPPOOL_MAX_ENTRIES	512
#define MAPPOOL_FACTORY_LEN	64

typedef enum {
	MAPPOOL_END,
	MAPPOOL_ENTRY,
	MAPPOOL_BAD	/* a line that is not "mapname|factoryid" */
} mapPoolLine_t;

static qboolean MapPool_Name( const char *s, int len, char *out, int size ) {
	int i;

	if ( len <= 0 || len >= size ) {
		return qfalse;
	}
	for ( i = 0; i < len; i++ ) {
		char c = s[i];
		if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) || c == '_' || c == '-' ) ) {
			return qfalse;
		}
	}
	memcpy( out, s, len );
	out[len] = '\0';
	return qtrue;
}

/* the next entry from *text, which it advances; *line counts the lines read */
static mapPoolLine_t MapPool_NextLine( const char **text, int *line, char *map, int mapSize, char *factory, int factorySize ) {
	const char *s = *text;

	while ( *s ) {
		const char *end, *a, *b, *bar;

		( *line )++;
		end = strchr( s, '\n' );
		if ( !end ) {
			end = s + strlen( s );
		}
		*text = *end ? end + 1 : end;
		for ( a = s; a < end && ( *a == ' ' || *a == '\t' ); a++ ) ;
		for ( b = end; b > a && ( b[-1] == '\r' || b[-1] == ' ' || b[-1] == '\t' ); b-- ) ;
		s = *text;
		if ( a == b || *a == '#' || ( b - a >= 2 && a[0] == '/' && a[1] == '/' ) ) {
			continue;
		}
		bar = memchr( a, '|', b - a );
		if ( !bar || !MapPool_Name( a, (int)( bar - a ), map, mapSize )
			|| !MapPool_Name( bar + 1, (int)( b - bar - 1 ), factory, factorySize ) ) {
			return MAPPOOL_BAD;
		}
		return MAPPOOL_ENTRY;
	}
	*text = s;
	return MAPPOOL_END;
}

#endif
