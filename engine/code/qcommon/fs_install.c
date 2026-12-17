/*
===========================================================================
NOTQ3L: finding the player's game installs.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
Detection order and the libraryfolders.vdf reader from LG Trainer (q3lgbot, files.c), same author.

An install is the path cvar's folder, or else the first of: every Steam client folder's own
library and the libraries its steamapps/libraryfolders.vdf lists, then well-known folders. A
folder counts only when it holds the install's check file. Nothing is written to or copied from it.
===========================================================================
*/
#include "q_shared.h"
#include "qcommon.h"

#define VDF_MAX_SIZE	( 1024 * 1024 )

static const char *const fs_q3Dirs[] = {
#ifdef _WIN32
	"C:\\Program Files (x86)\\Quake III Arena",
	"C:\\Program Files\\Quake III Arena",
	"C:\\GOG Games\\Quake III Arena",
	"C:\\Program Files (x86)\\GOG Galaxy\\Games\\Quake III Arena",
	"C:\\Quake III Arena",
	"C:\\quake3",
	"C:\\Games\\Quake III Arena",
	"C:\\Games\\quake3",
#else
	"/usr/share/games/quake3",
	"/usr/local/games/quake3",
	"/usr/lib/ioquake3",
#endif
	NULL
};

static const gameInstall_t fs_installs[] = {
	{ "q3", "Quake 3 Arena", "fs_q3path", "baseq3", "pak0.pk3", "Quake 3 Arena", "2200", fs_q3Dirs },
	{ "ql", "Quake Live", "fs_qlpath", "baseq3", "pak00.pk3", "Quake Live", "282440", NULL },
};

const gameInstall_t *FS_InstallByName( const char *name ) {
	int i;

	for ( i = 0; i < (int)ARRAY_LEN( fs_installs ); i++ ) {
		if ( !Q_stricmp( name, fs_installs[i].name ) )
			return &fs_installs[i];
	}
	return NULL;
}

/*
Next "quoted" token of a VDF text; \ escapes the next character. Tokens longer than tokSize are cut.
Returns NULL at the end of the text.
*/
const char *FS_VdfToken( const char **text, char *tok, int tokSize ) {
	const char *p = *text;
	int n = 0;

	if ( tokSize < 1 )
		return NULL;
	while ( *p && *p != '"' )
		p++;
	if ( *p != '"' )
		return NULL;
	p++;
	while ( *p && *p != '"' ) {
		char c = *p++;
		if ( c == '\\' && *p )
			c = *p++;
		if ( n < tokSize - 1 )
			tok[n++] = c;
	}
	tok[n] = '\0';
	if ( *p == '"' )
		p++;
	*text = p;
	return tok;
}

#ifndef FS_INSTALL_TEST

static void FS_FixPathSeps( char *s ) {
	for ( ; *s; s++ ) {
		if ( *s == '/' || *s == '\\' )
			*s = PATH_SEP;
	}
}

qboolean FS_InstallValid( const gameInstall_t *inst, const char *dir ) {
	char path[MAX_OSPATH * 2];
	FILE *f;

	if ( !dir || !dir[0] || strlen( dir ) >= MAX_OSPATH - 32 )
		return qfalse;
	Com_sprintf( path, sizeof( path ), "%s%c%s%c%s", dir, PATH_SEP, inst->dataDir, PATH_SEP, inst->checkFile );
	f = Sys_FOpen( path, "rb" );
	if ( !f )
		return qfalse;
	fclose( f );
	return qtrue;
}

// <library>/steamapps/common/<game>; older clients wrote SteamApps
static qboolean FS_InstallInLibrary( const gameInstall_t *inst, const char *library, char *out, int outSize ) {
	static const char *const appsDirs[] = { "steamapps", "SteamApps" };
	char dir[MAX_OSPATH];
	int i;

	for ( i = 0; i < (int)ARRAY_LEN( appsDirs ); i++ ) {
		Com_sprintf( dir, sizeof( dir ), "%s/%s/common/%s", library, appsDirs[i], inst->steamName );
		FS_FixPathSeps( dir );
		if ( FS_InstallValid( inst, dir ) ) {
			Q_strncpyz( out, dir, outSize );
			return qtrue;
		}
	}
	return qfalse;
}

// steamapps/libraryfolders.vdf of a Steam client folder, NUL-terminated, Z_Free it; NULL if none
static char *FS_ReadLibraryFolders( const char *steamRoot ) {
	char vdfPath[MAX_OSPATH];
	char *buf;
	FILE *f;
	long len;

	Com_sprintf( vdfPath, sizeof( vdfPath ), "%s/steamapps/libraryfolders.vdf", steamRoot );
	FS_FixPathSeps( vdfPath );
	f = Sys_FOpen( vdfPath, "rb" );
	if ( !f )
		return NULL;
	if ( fseek( f, 0, SEEK_END ) != 0 || ( len = ftell( f ) ) <= 0 || len > VDF_MAX_SIZE || fseek( f, 0, SEEK_SET ) != 0 ) {
		fclose( f );
		return NULL;
	}
	buf = Z_Malloc( len + 1 );
	len = (long)fread( buf, 1, len, f );
	fclose( f );
	buf[len] = '\0';
	return buf;
}

static qboolean FS_InstallFromLibraryFolders( const gameInstall_t *inst, const char *steamRoot, char *out, int outSize ) {
	char library[MAX_OSPATH];
	char tok[MAX_OSPATH];
	const char *p;
	char *buf;
	qboolean found = qfalse;

	buf = FS_ReadLibraryFolders( steamRoot );
	if ( !buf )
		return qfalse;

	library[0] = '\0';
	p = buf;
	while ( !found && FS_VdfToken( &p, tok, sizeof( tok ) ) ) {
		if ( !Q_stricmp( tok, "path" ) ) {
			if ( !FS_VdfToken( &p, library, sizeof( library ) ) )
				break;
		} else if ( !strcmp( tok, inst->steamAppId ) && library[0] ) {
			found = FS_InstallInLibrary( inst, library, out, outSize );
		}
	}
	// a library that does not list the app may still hold it (a stale vdf)
	p = buf;
	while ( !found && FS_VdfToken( &p, tok, sizeof( tok ) ) ) {
		if ( !Q_stricmp( tok, "path" ) && FS_VdfToken( &p, library, sizeof( library ) ) )
			found = FS_InstallInLibrary( inst, library, out, outSize );
	}
	Z_Free( buf );
	return found;
}

qboolean FS_FindInstall( const gameInstall_t *inst, char *out, int outSize ) {
	const char *root;
	int i;

	// the program put into the game's own folder
	root = Sys_DefaultBasePath();
	if ( FS_InstallValid( inst, root ) ) {
		Q_strncpyz( out, root, outSize );
		return qtrue;
	}
	if ( inst->steamName ) {
		for ( i = 0; ( root = Sys_SteamRootPath( i ) ) != NULL; i++ ) {
			char steamRoot[MAX_OSPATH];
			if ( !root[0] )
				continue;
			Q_strncpyz( steamRoot, root, sizeof( steamRoot ) );
			if ( FS_InstallInLibrary( inst, steamRoot, out, outSize ) )
				return qtrue;
			if ( FS_InstallFromLibraryFolders( inst, steamRoot, out, outSize ) )
				return qtrue;
		}
	}
	for ( i = 0; inst->dirs && inst->dirs[i]; i++ ) {
		if ( FS_InstallValid( inst, inst->dirs[i] ) ) {
			Q_strncpyz( out, inst->dirs[i], outSize );
			return qtrue;
		}
	}
	return qfalse;
}

typedef struct {
	char id[24];
	char path[MAX_OSPATH];
} workshopItem_t;

typedef struct {
	const char *appId;
	workshopItem_t *items;
	int count;
	int max;
} workshopScan_t;

static qboolean FS_WorkshopId( const char *s ) {
	int n;

	for ( n = 0; s[n]; n++ ) {
		if ( s[n] < '0' || s[n] > '9' || n >= 20 )
			return qfalse;
	}
	return n > 0;
}

// <library>/steamapps/workshop/content/<app>/<item id>; an id already found in another library is skipped
static void FS_WorkshopInLibrary( workshopScan_t *scan, const char *library ) {
	char content[MAX_OSPATH];
	char **list;
	int i, j, n;

	Com_sprintf( content, sizeof( content ), "%s/steamapps/workshop/content/%s", library, scan->appId );
	FS_FixPathSeps( content );
	list = Sys_ListFiles( content, "/", NULL, &n, qfalse );
	if ( !list )
		return;
	for ( i = 0; i < n && scan->count < scan->max; i++ ) {
		if ( !FS_WorkshopId( list[i] ) )
			continue;
		for ( j = 0; j < scan->count; j++ ) {
			if ( !strcmp( scan->items[j].id, list[i] ) )
				break;
		}
		if ( j < scan->count )
			continue;
		Q_strncpyz( scan->items[scan->count].id, list[i], sizeof( scan->items[0].id ) );
		Com_sprintf( scan->items[scan->count].path, sizeof( scan->items[0].path ), "%s%c%s", content, PATH_SEP, list[i] );
		scan->count++;
	}
	Sys_FreeFileList( list );
}

static int FS_WorkshopCompare( const void *a, const void *b ) {
	const char *x = ( (const workshopItem_t *)a )->id;
	const char *y = ( (const workshopItem_t *)b )->id;
	size_t lx = strlen( x ), ly = strlen( y );

	if ( lx != ly )
		return lx < ly ? -1 : 1;
	return strcmp( x, y );
}

/*
Every Steam Workshop item of an app in every library of every Steam client folder, oldest
item (lowest id) first. Calls mount once per item folder; returns how many there were.
*/
int FS_ForEachWorkshopItem( const char *appId, int maxItems, void ( *mount )( const char *folder ) ) {
	workshopScan_t scan;
	char library[MAX_OSPATH];
	char tok[MAX_OSPATH];
	const char *root, *p;
	char *buf;
	int i;

	if ( !appId || !appId[0] || maxItems <= 0 )
		return 0;
	scan.appId = appId;
	scan.max = maxItems;
	scan.count = 0;
	scan.items = Z_Malloc( maxItems * sizeof( scan.items[0] ) );

	for ( i = 0; ( root = Sys_SteamRootPath( i ) ) != NULL; i++ ) {
		if ( !root[0] )
			continue;
		Q_strncpyz( library, root, sizeof( library ) );
		FS_WorkshopInLibrary( &scan, library );
		buf = FS_ReadLibraryFolders( library );
		if ( !buf )
			continue;
		p = buf;
		while ( FS_VdfToken( &p, tok, sizeof( tok ) ) ) {
			if ( !Q_stricmp( tok, "path" ) && FS_VdfToken( &p, library, sizeof( library ) ) )
				FS_WorkshopInLibrary( &scan, library );
		}
		Z_Free( buf );
	}

	qsort( scan.items, scan.count, sizeof( scan.items[0] ), FS_WorkshopCompare );
	for ( i = 0; i < scan.count; i++ )
		mount( scan.items[i].path );
	i = scan.count;
	Z_Free( scan.items );
	return i;
}

#endif
