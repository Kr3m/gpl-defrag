/*
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L. It is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software Foundation; either
version 2 of the License, or (at your option) any later version.
*/
// sv_stats.c -- Quake Live's zmq_stats feed: the game's events as JSON on a ZeroMQ PUB socket

#include "server.h"

/*
libzmq is opened when the feed is switched on, so the game neither links nor ships it.
Constants and signatures are the published C interface of libzmq 4 (zmq.h).
*/
#ifdef _WIN32
#define ZMQ_LIBRARY		"libzmq.dll"
#else
#define ZMQ_LIBRARY		"libzmq.so.5"
#endif

enum {
	ZMQ_PUB = 1, ZMQ_REP = 4,
	ZMQ_DONTWAIT = 1, ZMQ_SNDMORE = 2,
	ZMQ_RCVMORE = 13, ZMQ_LINGER = 17, ZMQ_SNDHWM = 23, ZMQ_IPV6 = 42,
	ZMQ_PLAIN_SERVER = 44, ZMQ_ZAP_DOMAIN = 55
};

#define STATS_USER			"stats"
#define STATS_DOMAIN		"stats"
#define MAX_STATS_EVENT		65536
#define MAX_ZAP_FRAMES		8
#define MAX_ZAP_FRAME		256

static struct {
	void	*lib;
	void	*context;
	void	*pub;
	void	*zap;
	char	password[MAX_ZAP_FRAME];

	void	*(*ctx_new)( void );
	int		(*ctx_term)( void *context );
	void	*(*socket)( void *context, int type );
	int		(*close)( void *socket );
	int		(*setsockopt)( void *socket, int option, const void *value, size_t len );
	int		(*getsockopt)( void *socket, int option, void *value, size_t *len );
	int		(*bind)( void *socket, const char *endpoint );
	int		(*send)( void *socket, const void *buf, size_t len, int flags );
	int		(*recv)( void *socket, void *buf, size_t len, int flags );
	int		(*lasterror)( void );
	const char *(*strerror)( int errnum );
} zmq;

static cvar_t *zmq_stats_enable;
static cvar_t *zmq_stats_ip;
static cvar_t *zmq_stats_port;
static cvar_t *zmq_stats_password;


static void SV_StatsInit( void ) {
	if ( zmq_stats_enable ) {
		return;
	}
	zmq_stats_enable = Cvar_Get( "zmq_stats_enable", "0", CVAR_PROTECTED );
	Cvar_SetDescription( zmq_stats_enable, "Send the match events as JSON on a ZeroMQ socket, as Quake Live does. Read when a map of a module that sends them loads; needs " ZMQ_LIBRARY "." );
	zmq_stats_ip = Cvar_Get( "zmq_stats_ip", "", CVAR_PROTECTED );
	Cvar_SetDescription( zmq_stats_ip, "Address the stats socket listens on. Empty: this machine only. 0.0.0.0: every address." );
	zmq_stats_port = Cvar_Get( "zmq_stats_port", "", CVAR_PROTECTED );
	Cvar_SetDescription( zmq_stats_port, "TCP port of the stats socket. Empty: the number in net_port." );
	zmq_stats_password = Cvar_Get( "zmq_stats_password", "", CVAR_PROTECTED | CVAR_PRIVATE );
	Cvar_SetDescription( zmq_stats_password, "Password a listener must give, with the user name \"" STATS_USER "\". Empty: none." );
}


void SV_StatsShutdown( void ) {
	const int linger = 200;

	if ( zmq.pub ) {
		zmq.setsockopt( zmq.pub, ZMQ_LINGER, &linger, sizeof( linger ) );
		zmq.close( zmq.pub );
	}
	if ( zmq.zap ) {
		zmq.close( zmq.zap );
	}
	if ( zmq.context ) {
		zmq.ctx_term( zmq.context );
	}
	if ( zmq.lib ) {
		Sys_UnloadLibrary( zmq.lib );
	}
	Com_Memset( &zmq, 0, sizeof( zmq ) );
}


static qboolean SV_StatsLoadLibrary( void ) {
#ifdef _WIN32
	// the full path: LoadLibrary would also look in the current folder
	const char *name = va( "%s%c" ZMQ_LIBRARY, Cvar_VariableString( "fs_basepath" ), PATH_SEP );
#else
	const char *name = ZMQ_LIBRARY;
#endif

	zmq.lib = Sys_LoadLibrary( name );
	if ( !zmq.lib ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats: %s was not found: install ZeroMQ 4 to use the stats feed.\n", name );
		return qfalse;
	}

	Sys_LoadFunctionErrors(); // reset
	zmq.ctx_new = Sys_LoadFunction( zmq.lib, "zmq_ctx_new" );
	zmq.ctx_term = Sys_LoadFunction( zmq.lib, "zmq_ctx_term" );
	zmq.socket = Sys_LoadFunction( zmq.lib, "zmq_socket" );
	zmq.close = Sys_LoadFunction( zmq.lib, "zmq_close" );
	zmq.setsockopt = Sys_LoadFunction( zmq.lib, "zmq_setsockopt" );
	zmq.getsockopt = Sys_LoadFunction( zmq.lib, "zmq_getsockopt" );
	zmq.bind = Sys_LoadFunction( zmq.lib, "zmq_bind" );
	zmq.send = Sys_LoadFunction( zmq.lib, "zmq_send" );
	zmq.recv = Sys_LoadFunction( zmq.lib, "zmq_recv" );
	zmq.lasterror = Sys_LoadFunction( zmq.lib, "zmq_errno" );
	zmq.strerror = Sys_LoadFunction( zmq.lib, "zmq_strerror" );
	if ( Sys_LoadFunctionErrors() ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats: %s is not a ZeroMQ 4 library.\n", name );
		return qfalse;
	}
	return qtrue;
}


/*
Opens or closes the feed to match the cvars. A module that sends events calls it at its start, so a
module without them has neither the cvars nor the socket.
*/
qboolean SV_StatsOpen( void ) {
	const int one = 1, linger = 0, highWater = 4096;
	const char *ip;
	char	endpoint[128];
	int		port;

	SV_StatsInit();
	if ( zmq.pub && !zmq_stats_enable->modified && !zmq_stats_ip->modified
		&& !zmq_stats_port->modified && !zmq_stats_password->modified ) {
		return qtrue;
	}
	zmq_stats_enable->modified = qfalse;
	zmq_stats_ip->modified = qfalse;
	zmq_stats_port->modified = qfalse;
	zmq_stats_password->modified = qfalse;

	SV_StatsShutdown();
	if ( !zmq_stats_enable->integer ) {
		return qfalse;
	}

	ip = zmq_stats_ip->string[0] ? zmq_stats_ip->string : "127.0.0.1";
	port = zmq_stats_port->string[0] ? zmq_stats_port->integer : Cvar_VariableIntegerValue( "net_port" );
	if ( strspn( ip, "0123456789abcdefABCDEF.:[]" ) != strlen( ip ) || strlen( ip ) > 64 ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats_ip must be a numeric address; the stats feed is off.\n" );
		return qfalse;
	}
	if ( port < 1 || port > 65535 ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats_port must be 1 to 65535; the stats feed is off.\n" );
		return qfalse;
	}
	if ( strlen( zmq_stats_password->string ) >= sizeof( zmq.password ) ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats_password is too long; the stats feed is off.\n" );
		return qfalse;
	}

	if ( !SV_StatsLoadLibrary() ) {
		SV_StatsShutdown();
		return qfalse;
	}

	zmq.context = zmq.ctx_new();
	if ( zmq.context ) {
		zmq.pub = zmq.socket( zmq.context, ZMQ_PUB );
	}
	if ( !zmq.pub ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats: %s; the stats feed is off.\n", zmq.strerror( zmq.lasterror() ) );
		SV_StatsShutdown();
		return qfalse;
	}
	zmq.setsockopt( zmq.pub, ZMQ_LINGER, &linger, sizeof( linger ) );
	zmq.setsockopt( zmq.pub, ZMQ_SNDHWM, &highWater, sizeof( highWater ) );
	if ( strchr( ip, ':' ) ) {
		zmq.setsockopt( zmq.pub, ZMQ_IPV6, &one, sizeof( one ) );
	}

	if ( zmq_stats_password->string[0] ) {
		Q_strncpyz( zmq.password, zmq_stats_password->string, sizeof( zmq.password ) );
		zmq.zap = zmq.socket( zmq.context, ZMQ_REP );
		// without the handler libzmq would let every password through
		if ( !zmq.zap
			|| zmq.setsockopt( zmq.zap, ZMQ_LINGER, &linger, sizeof( linger ) )
			|| zmq.bind( zmq.zap, "inproc://zeromq.zap.01" )
			|| zmq.setsockopt( zmq.pub, ZMQ_ZAP_DOMAIN, STATS_DOMAIN, strlen( STATS_DOMAIN ) )
			|| zmq.setsockopt( zmq.pub, ZMQ_PLAIN_SERVER, &one, sizeof( one ) ) ) {
			Com_Printf( S_COLOR_YELLOW "zmq_stats: cannot set the password (%s); the stats feed is off.\n", zmq.strerror( zmq.lasterror() ) );
			SV_StatsShutdown();
			return qfalse;
		}
	}

	if ( strchr( ip, ':' ) && ip[0] != '[' ) {
		Com_sprintf( endpoint, sizeof( endpoint ), "tcp://[%s]:%i", ip, port );
	} else {
		Com_sprintf( endpoint, sizeof( endpoint ), "tcp://%s:%i", ip, port );
	}
	if ( zmq.bind( zmq.pub, endpoint ) ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats: cannot listen on %s (%s); the stats feed is off.\n", endpoint, zmq.strerror( zmq.lasterror() ) );
		SV_StatsShutdown();
		return qfalse;
	}

	Com_Printf( "zmq_stats: sending match events on %s%s\n", endpoint, zmq.zap ? ", password set" : "" );
	if ( !zmq.zap && strncmp( ip, "127.", 4 ) && strcmp( ip, "::1" ) && strcmp( ip, "[::1]" ) ) {
		Com_Printf( S_COLOR_YELLOW "zmq_stats: anyone who can reach %s can listen; set zmq_stats_password to prevent that.\n", endpoint );
	}
	return qtrue;
}


static qboolean SV_ZapFrameIs( const char *frame, int len, const char *text ) {
	const int n = (int)strlen( text );
	int i, diff = len ^ n;

	for ( i = 0; i < n; i++ ) {
		diff |= ( i < len ? frame[i] : 0 ) ^ text[i];
	}
	return diff == 0;
}


/*
Answers libzmq's questions about who may connect (ZeroMQ RFC 27). Frames of a request: version,
request id, domain, address, identity, mechanism, user name, password.
*/
void SV_StatsFrame( void ) {
	char	frame[MAX_ZAP_FRAMES][MAX_ZAP_FRAME];
	int		len[MAX_ZAP_FRAMES];
	char	scrap[MAX_ZAP_FRAME];
	int		requests, count, more, n;
	size_t	size;
	qboolean	valid, allowed;

	if ( !zmq.zap ) {
		return;
	}

	for ( requests = 0; requests < 16; requests++ ) {
		count = 0;
		valid = qtrue;
		do {
			char *buf = count < MAX_ZAP_FRAMES ? frame[count] : scrap;
			n = zmq.recv( zmq.zap, buf, MAX_ZAP_FRAME, ZMQ_DONTWAIT );
			if ( n < 0 ) {
				return;
			}
			if ( count >= MAX_ZAP_FRAMES || n > MAX_ZAP_FRAME ) {
				valid = qfalse;
			} else {
				len[count] = n;
			}
			count++;
			more = 0;
			size = sizeof( more );
			zmq.getsockopt( zmq.zap, ZMQ_RCVMORE, &more, &size );
		} while ( more );

		valid = valid && count == MAX_ZAP_FRAMES;
		allowed = valid
			&& SV_ZapFrameIs( frame[5], len[5], "PLAIN" )
			&& SV_ZapFrameIs( frame[6], len[6], STATS_USER )
			&& SV_ZapFrameIs( frame[7], len[7], zmq.password );

		zmq.send( zmq.zap, "1.0", 3, ZMQ_SNDMORE );
		zmq.send( zmq.zap, valid ? frame[1] : "", valid ? len[1] : 0, ZMQ_SNDMORE );
		zmq.send( zmq.zap, allowed ? "200" : "400", 3, ZMQ_SNDMORE );
		zmq.send( zmq.zap, "", 0, ZMQ_SNDMORE );
		zmq.send( zmq.zap, allowed ? STATS_USER : "", allowed ? strlen( STATS_USER ) : 0, ZMQ_SNDMORE );
		zmq.send( zmq.zap, "", 0, 0 );
	}
}


qboolean SV_StatsEvent( const char *json ) {
	size_t len;

	if ( !zmq.pub ) {
		return qfalse;
	}
	len = strlen( json );
	if ( len >= MAX_STATS_EVENT ) {
		Com_DPrintf( "zmq_stats: event of %i bytes dropped\n", (int)len );
		return qfalse;
	}
	zmq.send( zmq.pub, json, len, ZMQ_DONTWAIT );
	return qtrue;
}


/*
The number that stands where Quake Live has a Steam ID: from the player's cl_guid, "0" for a bot.
Not a proof of identity: whoever has a player's guid has the number. MD5 rather than a plain hash,
so that a guid cannot simply be computed for a wanted number.
*/
void SV_ClientStatsId( int clientNum, char *buf, int size ) {
	const client_t	*cl;
	const char	*guid;
	char		hex[17];
	char		source[128];
	uint64_t	id;

	Q_strncpyz( buf, "0", size );
	if ( clientNum < 0 || clientNum >= sv.maxclients || !svs.clients ) {
		return;
	}
	cl = &svs.clients[clientNum];
	// the slot of a client that is just connecting is still CS_FREE
	if ( !cl->userinfo[0] || cl->netchan.remoteAddress.type == NA_BOT ) {
		return;
	}

	guid = Info_ValueForKey( cl->userinfo, "cl_guid" );
	if ( strlen( guid ) == 32 && strspn( guid, "0123456789abcdefABCDEF" ) == 32 ) {
		Com_sprintf( source, sizeof( source ), "guid:%s", guid );
		Q_strupr( source );
	} else {
		Com_sprintf( source, sizeof( source ), "address:%s", NET_AdrToString( &cl->netchan.remoteAddress ) );
	}
	Q_strncpyz( hex, Com_MD5Buf( source, (int)strlen( source ), NULL, 0 ), sizeof( hex ) );
	id = strtoull( hex, NULL, 16 ) >> 1;	// positive in a signed 64-bit column
	if ( !id ) {
		id = 1;
	}
	Com_sprintf( buf, size, "%llu", (unsigned long long)id );
}
