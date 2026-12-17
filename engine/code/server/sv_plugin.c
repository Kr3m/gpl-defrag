/*
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L. It is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software Foundation; either
version 2 of the License, or (at your option) any later version.
*/
// sv_plugin.c -- one server plugin library (sv_plugin), between the engine and the game module

#include "server.h"
#include "../qcommon/vm_local.h"
#include "../plugin/plugin_api.h"

#ifdef DEDICATED

static struct {
	void				*lib;
	const pluginHooks_t	*hooks;
	vmMainFunc_t		gameMain;
	char				installPath[MAX_OSPATH];
	int					connecting;	// client in GAME_CLIENT_CONNECT, its slot still CS_FREE, or -1
	int					depth;		// hooks running: what a plugin sends itself is not offered to it again
} plugin = { .connecting = -1 };


static void Plugin_Print( const char *text ) {
	Com_Printf( "%s", text );
}

// a plugin's console command runs at once when it only reads or sets cvars, so that its output reaches the plugin
// (minqlx's !rcon); anything else may change the map or drop a client under the game module and waits for the buffer
static qboolean Plugin_CommandNow( const char *text ) {
	static const char *const now[] = { "set", "seta", "sets", "setu", "reset", "toggle", "cvarlist", "serverinfo",
		"systeminfo", "status", "dumpuser", "echo" };
	char word[MAX_CVAR_VALUE_STRING];
	int i;

	if ( strchr( text, ';' ) || strchr( text, '\n' ) || strchr( text, '\r' ) ) {
		return qfalse;
	}
	while ( *text == ' ' || *text == '\t' ) {
		text++;
	}
	for ( i = 0; i < (int)sizeof( word ) - 1 && text[i] && text[i] != ' ' && text[i] != '\t'; i++ ) {
		word[i] = text[i];
	}
	word[i] = '\0';
	for ( i = 0; i < (int)ARRAY_LEN( now ); i++ ) {
		if ( !Q_stricmp( word, now[i] ) ) {
			return qtrue;
		}
	}
	return word[0] && Cvar_Flags( word ) != CVAR_NONEXISTENT;
}

static void Plugin_Command( const char *text ) {
	char saved[BIG_INFO_STRING];

	if ( Plugin_CommandNow( text ) ) {
		// the game may still read the tokens of the command it is running
		Q_strncpyz( saved, Cmd_Cmd(), sizeof( saved ) );
		Cmd_ExecuteString( text );
		Cmd_TokenizeString( saved );
		return;
	}
	Cbuf_AddText( text );
	Cbuf_AddText( "\n" );
}

static int Plugin_Cvar( const char *name, pluginCvar_t *out ) {
	const unsigned flags = Cvar_Flags( name );
	const cvar_t *cv;

	if ( flags == CVAR_NONEXISTENT ) {
		return 0;
	}
	cv = Cvar_Get( name, "", 0 );
	out->flags = cv->flags;
	out->modified = cv->modified;
	out->modificationCount = cv->modificationCount;
	Q_strncpyz( out->string, cv->string, sizeof( out->string ) );
	Q_strncpyz( out->resetString, cv->resetString ? cv->resetString : "", sizeof( out->resetString ) );
	Q_strncpyz( out->latchedString, cv->latchedString ? cv->latchedString : "", sizeof( out->latchedString ) );
	out->hasLatched = cv->latchedString != NULL;
	return 1;
}

static int Plugin_CvarSet( const char *name, const char *value, int flags, int force ) {
	const unsigned have = Cvar_Flags( name );

	if ( have == CVAR_NONEXISTENT ) {
		Cvar_Get( name, value, flags );
		return 1;
	}
	// the locked tick stays locked, whoever asks
	if ( have & ( CVAR_ROM | CVAR_INIT | CVAR_PROTECTED ) ) {
		return 0;
	}
	Cvar_Set2( name, value, force ? qtrue : qfalse );
	return 1;
}

// Quake Live's limits take fractions, and minqlxtended's plugins use byte counts past 2^31
static qboolean Plugin_Integral( const char *s ) {
	char *end;
	long long n = strtoll( s, &end, 10 );

	return *s && !*end && n >= INT_MIN && n <= INT_MAX;
}

static int Plugin_CvarLimit(const char *name, const char *value, const char *low, const char *high, int flags ) {
	cvar_t *cv;

	if ( Cvar_Flags( name ) != CVAR_NONEXISTENT && ( Cvar_Flags( name ) & ( CVAR_ROM | CVAR_INIT | CVAR_PROTECTED ) ) ) {
		return 0;
	}
	cv = Cvar_Get( name, value, flags );
	Cvar_CheckRange( cv, low, high, Plugin_Integral( value ) && Plugin_Integral( low ) && Plugin_Integral( high )
		? CV_INTEGER : CV_FLOAT );
	return 1;
}

static client_t *Plugin_ClientSlot( int clientNum ) {
	if ( !svs.clients || clientNum < 0 || clientNum >= sv.maxclients 
		|| ( svs.clients[clientNum].state == CS_FREE && clientNum != plugin.connecting ) ) {
		return NULL;
	}
	return &svs.clients[clientNum];
}

static int Plugin_Client( int clientNum, pluginClient_t *out ) {
	const client_t *cl = Plugin_ClientSlot( clientNum );
	char id[32];

	Com_Memset( out, 0, sizeof( *out ) );
	if ( !cl ) {
		return 0;
	}
	out->state = cl->state;
	out->bot = cl->netchan.remoteAddress.type == NA_BOT;
	out->ping = cl->ping;
	out->rate = cl->rate;
	out->port = BigShort( cl->netchan.remoteAddress.port ) & 0xffff;
	out->qport = cl->netchan.qport;
	SV_ClientStatsId( clientNum, id, sizeof( id ) );
	out->id = strtoull( id, NULL, 10 );
	Q_strncpyz( out->name, cl->name, sizeof( out->name ) );
	Q_strncpyz( out->address, out->bot ? "bot" : NET_AdrToString( &cl->netchan.remoteAddress ), sizeof( out->address ) );
	Q_strncpyz( out->userinfo, cl->userinfo, sizeof( out->userinfo ) );
	return 1;
}

static void Plugin_ClientCommand( int clientNum, const char *text ) {
	client_t *cl = Plugin_ClientSlot( clientNum );

	if ( cl ) {
		plugin.depth++;
		SV_ExecuteClientCommand( cl, text );
		plugin.depth--;
	}
}

static void Plugin_ServerCommand( int clientNum, const char *text ) {
	client_t *cl;

	if ( clientNum < 0 ) {
		SV_SendServerCommand( NULL, "%s", text );
	} else if ( ( cl = Plugin_ClientSlot( clientNum ) ) != NULL ) {
		SV_SendServerCommand( cl, "%s", text );
	}
}

static void Plugin_Drop( int clientNum, const char *reason ) {
	client_t *cl = Plugin_ClientSlot( clientNum );

	if ( cl && cl->netchan.remoteAddress.type != NA_LOOPBACK ) {
		SV_DropClient( cl, reason );
	}
}

static int Plugin_GetConfigstring( int index, char *buf, int size ) {
	if ( index < 0 || index >= MAX_CONFIGSTRINGS || !sv.configstrings[index] ) {
		return 0;
	}
	Q_strncpyz( buf, sv.configstrings[index], size );
	return 1;
}

static int Plugin_SetConfigstring( int index, const char *value ) {
	// the server's own two are built from cvars
	if ( index <= CS_SYSTEMINFO || index >= MAX_CONFIGSTRINGS || !sv.configstrings[index] ) {
		return 0;
	}
	SV_SetConfigstring( index, value );
	return 1;
}

static void Plugin_ConsoleCommand_f( void ) {
	char text[MAX_STRING_CHARS];

	if ( plugin.hooks && plugin.hooks->ConsoleCommand ) {
		Q_strncpyz( text, Cmd_Argv( 0 ), sizeof( text ) );
		if ( Cmd_Argc() > 1 ) {
			Q_strcat( text, sizeof( text ), " " );
			Q_strcat( text, sizeof( text ), Cmd_ArgsFrom( 1 ) );
		}
		plugin.hooks->ConsoleCommand( text );
	}
}

static int Plugin_AddCommand( const char *name ) {
	if ( !name[0] || strlen( name ) > 64 ) {
		return 0;
	}
	Cmd_AddCommand( name, Plugin_ConsoleCommand_f );
	return 1;
}

static int Plugin_ServerState( void ) {
	return sv.state;
}

static int Plugin_MaxClients( void ) {
	return sv.maxclients;
}

static int Plugin_MapExists( const char *name ) {
	char path[MAX_QPATH];

	if ( !name[0] || strpbrk( name, "/\\:" ) || strstr( name, ".." ) || strlen( name ) > MAX_QPATH - 10 ) {
		return 0;
	}
	Com_sprintf( path, sizeof( path ), "maps/%s.bsp", name );
	return FS_FOpenFileRead( path, NULL, qfalse ) > 0;
}

static pluginEngine_t pluginEngine = {
	PLUGIN_API_VERSION, plugin.installPath,
	Plugin_Print, Plugin_Command, Plugin_Cvar, Plugin_CvarSet, Plugin_CvarLimit, Plugin_Client,
	Plugin_ClientCommand, Plugin_ServerCommand, Plugin_Drop, Plugin_GetConfigstring, Plugin_SetConfigstring,
	Plugin_AddCommand, Plugin_ServerState, Plugin_MaxClients, Plugin_MapExists
};


/*
Stands in for the game module's vmMain while a plugin is loaded.
*/
static intptr_t QDECL Plugin_GameMain( int command, int arg0, int arg1, int arg2 ) {
	static char	refusal[256];
	const pluginHooks_t	*h = plugin.hooks;
	char		text[MAX_STRING_CHARS];
	intptr_t	result;
	int			allow;

	switch ( command ) {
	case GAME_INIT:
		result = plugin.gameMain( command, arg0, arg1, arg2 );
		if ( h->NewGame ) {
			const intptr_t api = plugin.gameMain( GAME_PLUGIN_API, 0, 0, 0 );
			if ( api && api != -1 && ( (const pluginGame_t *)api )->version == PLUGIN_API_VERSION ) {
				h->NewGame( (const pluginGame_t *)api, arg2 );
			} else {
				Com_Printf( S_COLOR_YELLOW "sv_plugin: this game module takes no plugin; NOTQL does (+set fs_game notql).\n" );
			}
		}
		return result;

	case GAME_SHUTDOWN:
		if ( h->GameShutdown ) {
			h->GameShutdown();
		}
		break;

	case GAME_CLIENT_CONNECT:
		result = plugin.gameMain( command, arg0, arg1, arg2 );
		if ( !result && h->ClientConnect ) {
			refusal[0] = '\0';
			plugin.connecting = arg0;
			allow = h->ClientConnect( arg0, arg1, arg2, refusal, sizeof( refusal ) );
			plugin.connecting = -1;
			if ( !allow && !arg2 ) {
				plugin.gameMain( GAME_CLIENT_DISCONNECT, arg0, 0, 0 );
				return (intptr_t)refusal;
			}
		}
		return result;

	case GAME_CLIENT_BEGIN:
		result = plugin.gameMain( command, arg0, arg1, arg2 );
		if ( h->ClientBegin ) {
			h->ClientBegin( arg0 );
		}
		return result;

	case GAME_CLIENT_DISCONNECT:
		if ( h->ClientDisconnect ) {
			h->ClientDisconnect( arg0 );
		}
		break;

	case GAME_CLIENT_COMMAND:
		if ( h->ClientCommand && !plugin.depth ) {
			Q_strncpyz( text, Cmd_Cmd(), sizeof( text ) );
			plugin.depth++;
			result = h->ClientCommand( arg0, text, sizeof( text ) );
			plugin.depth--;
			if ( !result ) {
				return 0;
			}
			// the hook may have run other commands, so the tokens are made again in any case
			Cmd_TokenizeString( text );
			Cmd_Args_Sanitize( "\n\r" );
		}
		break;

	case GAME_RUN_FRAME:
		if ( h->Frame ) {
			h->Frame();
		}
		break;
	}

	return plugin.gameMain( command, arg0, arg1, arg2 );
}


void SV_PluginShutdown( void ) {
	if ( plugin.gameMain && plugin.hooks->Shutdown ) {
		plugin.hooks->Shutdown();
	}
	// the library stays loaded for the next map: an embedded interpreter cannot be unloaded safely
	plugin.gameMain = NULL;
}


static void SV_PluginLoad( void ) {
	static qboolean	tried;
	const cvar_t	*name;
	char			file[MAX_QPATH];
	pluginMain_t	entry;

	name = Cvar_Get( "sv_plugin", "", CVAR_INIT | CVAR_PROTECTED );
	Cvar_SetDescription( name ? (cvar_t *)name : NULL, "Server plugin library to load from the module's folder in the install, such as minqlx. Empty: none." );
	if ( !name->string[0] || tried ) {
		return;
	}
	tried = qtrue;
	if ( strspn( name->string, "abcdefghijklmnopqrstuvwxyz0123456789_" ) != strlen( name->string ) || strlen( name->string ) > 32 ) {
		Com_Printf( S_COLOR_YELLOW "sv_plugin must be a plain name in lower case, such as minqlx.\n" );
		return;
	}

	Com_sprintf( file, sizeof( file ), "%s" ARCH_STRING DLL_EXT, name->string );
	Com_sprintf( plugin.installPath, sizeof( plugin.installPath ), "%s%c%s", Cvar_VariableString( "fs_basepath" ),
		PATH_SEP, FS_GetCurrentGameDir() );
	plugin.lib = FS_LoadLibrary( file );
	entry = plugin.lib ? (pluginMain_t)Sys_LoadFunction( plugin.lib, "PluginMain" ) : NULL;
	if ( !entry ) {
		Com_Printf( S_COLOR_YELLOW "sv_plugin: could not load %s from %s; the server runs without it.\n", file, plugin.installPath );
		return;
	}
	plugin.hooks = entry( &pluginEngine );
	if ( !plugin.hooks || plugin.hooks->version != PLUGIN_API_VERSION ) {
		Com_Printf( S_COLOR_YELLOW "sv_plugin: %s did not start; the server runs without it.\n", file );
		plugin.hooks = NULL;
		return;
	}
	Com_Printf( "sv_plugin: %s loaded\n", file );
}


/*
After the game module was loaded or loaded again, before its GAME_INIT.
*/
void SV_PluginAttach( vm_t *vm ) {
	SV_PluginLoad();
	if ( plugin.hooks ) {
		plugin.gameMain = vm->entryPoint;
		vm->entryPoint = Plugin_GameMain;
	}
}


void SV_PluginSpawnServer( void ) {
	if ( plugin.hooks && plugin.hooks->SpawnServer ) {
		plugin.hooks->SpawnServer();
	}
}


qboolean SV_PluginServerCommand( int clientNum, char *text, int size ) {
	qboolean allow = qtrue;

	if ( plugin.hooks && plugin.gameMain && plugin.hooks->ServerCommand && plugin.depth < 4 ) {
		plugin.depth++;
		allow = plugin.hooks->ServerCommand( clientNum, text, size ) ? qtrue : qfalse;
		plugin.depth--;
	}
	return allow;
}


const char *SV_PluginConfigstring( int index, const char *value ) {
	static char text[BIG_INFO_STRING];

	if ( !plugin.hooks || !plugin.gameMain || !plugin.hooks->Configstring || plugin.depth >= 4
		|| strlen( value ) >= sizeof( text ) ) {
		return value;
	}
	Q_strncpyz( text, value, sizeof( text ) );
	plugin.depth++;
	if ( !plugin.hooks->Configstring( index, text, sizeof( text ) ) ) {
		value = NULL;
	} else {
		value = text;
	}
	plugin.depth--;
	return value;
}


qboolean SV_PluginPrint( const char *text ) {
	static qboolean	printing;
	qboolean		allow = qtrue;

	if ( plugin.hooks && plugin.gameMain && plugin.hooks->ConsolePrint && !printing ) {
		printing = qtrue;
		allow = plugin.hooks->ConsolePrint( text ) ? qtrue : qfalse;
		printing = qfalse;
	}
	return allow;
}

#endif // DEDICATED
