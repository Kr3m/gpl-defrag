/*
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L. It is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software Foundation; either
version 2 of the License, or (at your option) any later version.
*/
// plugin_api.h -- what the dedicated server, the game module and a server plugin library share.
// Plain C types only: each side compiles it without the others' headers. Append, never reorder.

#ifndef PLUGIN_API_H
#define PLUGIN_API_H

#include <stddef.h>
#include <stdint.h>

#define PLUGIN_API_VERSION	2
#define GAME_PLUGIN_API		0x4e51		// vmMain command: returns a pluginGame_t, or -1 from a module without one

typedef struct {
	int			state;			// clientState_t
	int			bot;
	int			ping;
	int			rate;
	int			port;
	int			qport;
	uint64_t	id;				// SV_ClientStatsId
	char		name[64];
	char		address[64];
	char		userinfo[1024];
} pluginClient_t;

typedef struct {
	int			flags;
	int			modified;
	int			modificationCount;
	char		string[1024];
	char		resetString[1024];
	char		latchedString[1024];
	int			hasLatched;
} pluginCvar_t;

// the engine, for the plugin
typedef struct {
	int		version;
	const char	*installPath;	// the folder the library came from
	void	(*Print)( const char *text );
	void	(*Command)( const char *text );
	int		(*Cvar)( const char *name, pluginCvar_t *out );		// 0: no such cvar
	int		(*CvarSet)( const char *name, const char *value, int flags, int force );
	int		(*CvarLimit)( const char *name, const char *value, const char *low, const char *high, int flags );
	int		(*Client)( int clientNum, pluginClient_t *out );	// 0: free slot
	void	(*ClientCommand)( int clientNum, const char *text );
	void	(*ServerCommand)( int clientNum, const char *text );	// -1: everyone
	void	(*Drop)( int clientNum, const char *reason );
	int		(*GetConfigstring)( int index, char *buf, int size );
	int		(*SetConfigstring)( int index, const char *value );
	int		(*AddCommand)( const char *name );
	int		(*ServerState)( void );		// serverState_t
	int		(*MaxClients)( void );
	int		(*MapExists)( const char *name );	// version 2: maps/<name>.bsp in the game data
} pluginEngine_t;

struct pluginGame_s;

// The plugin's hooks; any may be NULL. A hook that returns int lets the event happen with 1, stops it
// with 0; text it gets in a buffer may be changed in place.
typedef struct {
	int		version;
	void	(*Shutdown)( void );
	void	(*SpawnServer)( void );
	void	(*NewGame)( const struct pluginGame_s *game, int restart );
	void	(*GameShutdown)( void );
	void	(*Frame)( void );
	int		(*ClientConnect)( int clientNum, int firstTime, int bot, char *refusal, int size );
	void	(*ClientBegin)( int clientNum );
	void	(*ClientDisconnect)( int clientNum );
	int		(*ClientCommand)( int clientNum, char *text, int size );
	int		(*ServerCommand)( int clientNum, char *text, int size );
	int		(*Configstring)( int index, char *value, int size );
	void	(*ConsoleCommand)( const char *text );
	int		(*ConsolePrint)( const char *text );
} pluginHooks_t;

// the library's one export: "PluginMain"
typedef const pluginHooks_t *(*pluginMain_t)( const pluginEngine_t *engine );

enum { PF_INT, PF_FLOAT, PF_BOOL, PF_VECTOR, PF_CHARS, PF_STRING, PF_ENTITY };
enum { PO_LEVEL, PO_ENTITY, PO_ENTITY_STATE, PO_ENTITY_SHARED, PO_CLIENT, PO_PLAYERSTATE, PO_SESSION,
	PO_PERSISTANT, PO_NUM };

typedef struct {
	int			object;		// PO_*
	const char	*name;
	int			type;		// PF_*
	int			count;		// array elements, or the size of PF_CHARS
	size_t		offset;
	int			writable;
} pluginField_t;

typedef struct {
	const char	*name;
	int			value;
} pluginConst_t;

typedef struct {
	const char	*classname, *pickupName, *icon;
	int			quantity, type, tag;
} pluginItem_t;

// the game module, for the plugin; valid from NewGame to GameShutdown
typedef struct pluginGame_s {
	int		version;
	const pluginField_t	*fields;
	int		numFields;
	const pluginConst_t	*constants;
	int		numConstants;
	int		numItems;
	void	*(*Object)( int object, int index );	// NULL: nothing there
	int		(*EntityNum)( const void *ent );		// -1: none
	void	*(*EntityAt)( int num );
	int		(*Item)( int index, pluginItem_t *out );
	int		(*CallVote)( const char *vote, const char *display, int msec );
	int		(*ForceVote)( int pass );
	int		(*Kill)( int clientNum, int mod );
	int		(*Spawn)( int clientNum );
	int		(*SetTeam)( int clientNum, const char *team );
	int		(*Place)( int clientNum, const float *origin );
	int		(*DropHoldable)( int clientNum );
	int		(*RemoveEntity)( int entityNum );
	int		(*SpawnItem)( int item, const float *origin );
	int		(*AddEvent)( int entityNum, int event, int parm );
	void	(*Stats)( int clientNum, int *out, int count );	// PSTAT_*
	// set by the plugin
	void	(*OnDeath)( int victim, int killer, int mod );	// killer -1: nobody
	void	(*OnPickup)( int clientNum, const char *classname );
	void	(*OnSpawn)( int clientNum );
	void	(*OnRound)( int state, int round, int winner, int msec );	// 0 countdown, 1 start, 2 end
	void	(*OnExit)( const char *reason );
} pluginGame_t;

enum { PSTAT_SCORE, PSTAT_KILLS, PSTAT_DEATHS, PSTAT_DEALT, PSTAT_TAKEN, PSTAT_TIME, PSTAT_PING, PSTAT_NUM };

#endif
