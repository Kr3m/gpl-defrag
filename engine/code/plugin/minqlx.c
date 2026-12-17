/*
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L. It is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free Software Foundation; either
version 2 of the License, or (at your option) any later version.
*/
// minqlx.c -- a server plugin that embeds Python. The module _notq3l below is the bare interface;
// minqlx/_minqlxtended.py builds what the minqlxtended package expects on top of it.

#define _GNU_SOURCE
#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <dlfcn.h>
#include <string.h>
#include "plugin_api.h"

static const pluginEngine_t	*eng;
static pluginGame_t			*game;		// NULL between games
static PyObject				*hook;		// _minqlxtended._hook( name, ... )
static unsigned long		mainThread;

#define ON_MAIN() \
	if ( PyThread_get_thread_ident() != mainThread ) { \
		PyErr_SetString( PyExc_RuntimeError, "the engine can only be used from the server's own thread" ); \
		return NULL; \
	}
#define IN_GAME() \
	ON_MAIN() \
	if ( !game ) { \
		PyErr_SetString( PyExc_RuntimeError, "no game is running" ); \
		return NULL; \
	}

// Game text is not always valid UTF-8; every byte survives the trip to Python and back.
static PyObject *Text( const char *s ) {
	return PyUnicode_DecodeLatin1( s, strlen( s ), NULL );
}

static int Bytes( PyObject *o, void *out ) {
	PyObject *b;

	if ( o == NULL ) {
		Py_XDECREF( *(PyObject **)out );
		return 1;
	}
	if ( !PyUnicode_Check( o ) ) {
		PyErr_SetString( PyExc_TypeError, "expected a string" );
		return 0;
	}
	b = PyUnicode_AsEncodedString( o, "latin-1", "replace" );
	if ( !b ) {
		return 0;
	}
	if ( strlen( PyBytes_AS_STRING( b ) ) != (size_t)PyBytes_GET_SIZE( b ) ) {
		Py_DECREF( b );
		PyErr_SetString( PyExc_ValueError, "the string holds a zero byte" );
		return 0;
	}
	*(PyObject **)out = b;
	return Py_CLEANUP_SUPPORTED;
}
#define STR( b )	PyBytes_AS_STRING( b )


static PyObject *py_print( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&", Bytes, &s ) ) {
		return NULL;
	}
	eng->Print( STR( s ) );
	Py_DECREF( s );
	Py_RETURN_NONE;
}

static PyObject *py_command( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&", Bytes, &s ) ) {
		return NULL;
	}
	eng->Command( STR( s ) );
	Py_DECREF( s );
	Py_RETURN_NONE;
}

static PyObject *py_cvar( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	pluginCvar_t cv;
	int have;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&", Bytes, &s ) ) {
		return NULL;
	}
	have = eng->Cvar( STR( s ), &cv );
	Py_DECREF( s );
	if ( !have ) {
		Py_RETURN_NONE;
	}
	return Py_BuildValue( "NNNiii", Text( cv.string ), Text( cv.resetString ),
		cv.hasLatched ? Text( cv.latchedString ) : Py_NewRef( Py_None ), cv.flags, cv.modified, cv.modificationCount );
}

static PyObject *py_cvar_set( PyObject *self, PyObject *args ) {
	PyObject *n = NULL, *v = NULL;
	int flags, force, done;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&O&ip", Bytes, &n, Bytes, &v, &flags, &force ) ) {
		return NULL;
	}
	done = eng->CvarSet( STR( n ), STR( v ), flags, force );
	Py_DECREF( n );
	Py_DECREF( v );
	return PyBool_FromLong( done );
}

static PyObject *py_cvar_limit( PyObject *self, PyObject *args ) {
	PyObject *n = NULL, *v = NULL, *lo = NULL, *hi = NULL;
	int flags, done;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&O&O&O&i", Bytes, &n, Bytes, &v, Bytes, &lo, Bytes, &hi, &flags ) ) {
		return NULL;
	}
	done = eng->CvarLimit( STR( n ), STR( v ), STR( lo ), STR( hi ), flags );
	Py_DECREF( n );
	Py_DECREF( v );
	Py_DECREF( lo );
	Py_DECREF( hi );
	return PyBool_FromLong( done );
}

static PyObject *py_client( PyObject *self, PyObject *args ) {
	pluginClient_t c;
	int num;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "i", &num ) ) {
		return NULL;
	}
	if ( !eng->Client( num, &c ) ) {
		Py_RETURN_NONE;
	}
	return Py_BuildValue( "iiiiiiKNNN", c.state, c.bot, c.ping, c.rate, c.port, c.qport, (unsigned long long)c.id,
		Text( c.name ), Text( c.address ), Text( c.userinfo ) );
}

static PyObject *py_client_command( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iO&", &num, Bytes, &s ) ) {
		return NULL;
	}
	eng->ClientCommand( num, STR( s ) );
	Py_DECREF( s );
	Py_RETURN_NONE;
}

static PyObject *py_server_command( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iO&", &num, Bytes, &s ) ) {
		return NULL;
	}
	eng->ServerCommand( num, STR( s ) );
	Py_DECREF( s );
	Py_RETURN_NONE;
}

static PyObject *py_drop( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iO&", &num, Bytes, &s ) ) {
		return NULL;
	}
	eng->Drop( num, STR( s ) );
	Py_DECREF( s );
	Py_RETURN_NONE;
}

static PyObject *py_get_configstring( PyObject *self, PyObject *args ) {
	char buf[8192];
	int num;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "i", &num ) ) {
		return NULL;
	}
	if ( !eng->GetConfigstring( num, buf, sizeof( buf ) ) ) {
		buf[0] = '\0';
	}
	return Text( buf );
}

static PyObject *py_set_configstring( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int num, done;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iO&", &num, Bytes, &s ) ) {
		return NULL;
	}
	done = eng->SetConfigstring( num, STR( s ) );
	Py_DECREF( s );
	return PyBool_FromLong( done );
}

static PyObject *py_add_command( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int done;

	ON_MAIN()
	if ( !PyArg_ParseTuple( args, "O&", Bytes, &s ) ) {
		return NULL;
	}
	done = eng->AddCommand( STR( s ) );
	Py_DECREF( s );
	return PyBool_FromLong( done );
}

static PyObject *py_server( PyObject *self, PyObject *args ) {
	ON_MAIN()
	return Py_BuildValue( "iiN", eng->ServerState(), eng->MaxClients(), PyBool_FromLong( game != NULL ) );
}

static PyObject *py_constants( PyObject *self, PyObject *args ) {
	PyObject *d;
	int i;

	IN_GAME()
	d = PyDict_New();
	for ( i = 0; d && i < game->numConstants; i++ ) {
		PyObject *v = PyLong_FromLong( game->constants[i].value );

		if ( !v || PyDict_SetItemString( d, game->constants[i].name, v ) ) {
			Py_CLEAR( d );
		}
		Py_XDECREF( v );
	}
	return d;
}

static PyObject *py_fields( PyObject *self, PyObject *args ) {
	PyObject *l;
	int i;

	IN_GAME()
	l = PyList_New( game->numFields );
	for ( i = 0; l && i < game->numFields; i++ ) {
		const pluginField_t *f = &game->fields[i];
		PyObject *t = Py_BuildValue( "isiii", f->object, f->name, f->type, f->count, f->writable );

		if ( !t ) {
			Py_CLEAR( l );
			break;
		}
		PyList_SET_ITEM( l, i, t );
	}
	return l;
}

static char *FieldAt( int index, int field, int element, const pluginField_t **f ) {
	char *base;

	if ( field < 0 || field >= game->numFields ) {
		PyErr_SetString( PyExc_IndexError, "no such field" );
		return NULL;
	}
	*f = &game->fields[field];
	if ( element < 0 || ( element > 0 && ( ( *f )->type != PF_INT || element >= ( *f )->count ) ) ) {
		PyErr_SetString( PyExc_IndexError, "no such element" );
		return NULL;
	}
	base = game->Object( ( *f )->object, index );
	if ( !base ) {
		PyErr_SetString( PyExc_IndexError, "no such entity or client" );
		return NULL;
	}
	return base + ( *f )->offset + element * sizeof( int );
}

static PyObject *py_get( PyObject *self, PyObject *args ) {
	const pluginField_t *f;
	int index, field, element, num;
	const char *p;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iii", &index, &field, &element ) || !( p = FieldAt( index, field, element, &f ) ) ) {
		return NULL;
	}
	switch ( f->type ) {
	case PF_INT:	return PyLong_FromLong( *(const int *)p );
	case PF_BOOL:	return PyBool_FromLong( *(const int *)p );
	case PF_FLOAT:	return PyFloat_FromDouble( *(const float *)p );
	case PF_VECTOR:	return Py_BuildValue( "fff", ( (const float *)p )[0], ( (const float *)p )[1], ( (const float *)p )[2] );
	case PF_CHARS:	return PyUnicode_DecodeLatin1( p, strnlen( p, f->count ), NULL );
	case PF_STRING:
		p = *(const char *const *)p;
		return p ? Text( p ) : Py_NewRef( Py_None );
	case PF_ENTITY:
		num = game->EntityNum( *(const void *const *)p );
		return num < 0 ? Py_NewRef( Py_None ) : PyLong_FromLong( num );
	}
	Py_RETURN_NONE;
}

static PyObject *py_set( PyObject *self, PyObject *args ) {
	const pluginField_t *f;
	int index, field, element, i;
	float v[3];
	PyObject *value;
	char *p;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iiiO", &index, &field, &element, &value ) || !( p = FieldAt( index, field, element, &f ) ) ) {
		return NULL;
	}
	if ( !f->writable ) {
		PyErr_Format( PyExc_AttributeError, "%s is read-only", f->name );
		return NULL;
	}
	switch ( f->type ) {
	case PF_INT:
		i = (int)PyLong_AsLong( value );
		if ( i == -1 && PyErr_Occurred() ) {
			return NULL;
		}
		*(int *)p = i;
		break;
	case PF_BOOL:
		i = PyObject_IsTrue( value );
		if ( i < 0 ) {
			return NULL;
		}
		*(int *)p = i;
		break;
	case PF_FLOAT:
		v[0] = (float)PyFloat_AsDouble( value );
		if ( PyErr_Occurred() ) {
			return NULL;
		}
		*(float *)p = v[0];
		break;
	case PF_VECTOR:
		value = PySequence_Tuple( value );
		if ( !value || !PyArg_ParseTuple( value, "fff", &v[0], &v[1], &v[2] ) ) {
			Py_XDECREF( value );
			return NULL;
		}
		Py_DECREF( value );
		memcpy( p, v, sizeof( v ) );
		break;
	default:
		PyErr_Format( PyExc_AttributeError, "%s is read-only", f->name );
		return NULL;
	}
	Py_RETURN_NONE;
}

static PyObject *py_item( PyObject *self, PyObject *args ) {
	pluginItem_t it;
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "i", &num ) ) {
		return NULL;
	}
	if ( !game->Item( num, &it ) ) {
		Py_RETURN_NONE;
	}
	return Py_BuildValue( "NNNiii", Text( it.classname ), Text( it.pickupName ), Text( it.icon ), it.quantity, it.type, it.tag );
}

static PyObject *py_stats( PyObject *self, PyObject *args ) {
	int v[PSTAT_NUM], num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "i", &num ) ) {
		return NULL;
	}
	game->Stats( num, v, PSTAT_NUM );
	return Py_BuildValue( "iiiiiii", v[0], v[1], v[2], v[3], v[4], v[5], v[6] );
}

static PyObject *py_callvote( PyObject *self, PyObject *args ) {
	PyObject *a = NULL, *b = NULL;
	int msec, done;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "O&O&i", Bytes, &a, Bytes, &b, &msec ) ) {
		return NULL;
	}
	done = game->CallVote( STR( a ), STR( b ), msec );
	Py_DECREF( a );
	Py_DECREF( b );
	return PyBool_FromLong( done );
}

static PyObject *py_set_team( PyObject *self, PyObject *args ) {
	PyObject *s = NULL;
	int num, done;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iO&", &num, Bytes, &s ) ) {
		return NULL;
	}
	done = game->SetTeam( num, STR( s ) );
	Py_DECREF( s );
	return PyBool_FromLong( done );
}

#define GAME_INT1( name, fn ) \
static PyObject *name( PyObject *self, PyObject *args ) { \
	int a; \
	IN_GAME() \
	if ( !PyArg_ParseTuple( args, "i", &a ) ) { \
		return NULL; \
	} \
	return PyBool_FromLong( game->fn( a ) ); \
}
GAME_INT1( py_force_vote, ForceVote )
GAME_INT1( py_spawn, Spawn )
GAME_INT1( py_drop_holdable, DropHoldable )
GAME_INT1( py_remove_entity, RemoveEntity )

static PyObject *py_kill( PyObject *self, PyObject *args ) {
	int num, mod;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "ii", &num, &mod ) ) {
		return NULL;
	}
	return PyBool_FromLong( game->Kill( num, mod ) );
}

static PyObject *py_place( PyObject *self, PyObject *args ) {
	float v[3];
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "ifff", &num, &v[0], &v[1], &v[2] ) ) {
		return NULL;
	}
	return PyBool_FromLong( game->Place( num, v ) );
}

static PyObject *py_spawn_item( PyObject *self, PyObject *args ) {
	float v[3];
	int num;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "ifff", &num, &v[0], &v[1], &v[2] ) ) {
		return NULL;
	}
	return PyBool_FromLong( game->SpawnItem( num, v ) );
}

static PyObject *py_add_event( PyObject *self, PyObject *args ) {
	int num, event, parm;

	IN_GAME()
	if ( !PyArg_ParseTuple( args, "iii", &num, &event, &parm ) ) {
		return NULL;
	}
	return PyBool_FromLong( game->AddEvent( num, event, parm ) );
}

static PyObject *py_map_exists( PyObject *self, PyObject *args ) {
	const char *name;

	if ( !PyArg_ParseTuple( args, "s", &name ) ) {
		return NULL;
	}
	return PyBool_FromLong( eng->MapExists( name ) );
}

#define M( n )	{ #n, py_##n, METH_VARARGS, NULL }
static PyMethodDef methods[] = {
	M( print ), M( command ), M( cvar ), M( cvar_set ), M( cvar_limit ), M( client ), M( client_command ),
	M( server_command ), M( drop ), M( get_configstring ), M( set_configstring ), M( add_command ), M( server ),
	M( constants ), M( fields ), M( get ), M( set ), M( item ), M( stats ), M( callvote ), M( force_vote ),
	M( kill ), M( spawn ), M( set_team ), M( place ), M( drop_holdable ), M( remove_entity ), M( spawn_item ),
	M( add_event ), M( map_exists ),
	{ NULL, NULL, 0, NULL }
};

static struct PyModuleDef moduleDef = { PyModuleDef_HEAD_INIT, "_notq3l", NULL, -1, methods };

static PyObject *InitModule( void ) {
	return PyModule_Create( &moduleDef );
}


// Takes args; the result is 1 to go on, 0 to stop. A string result replaces text.
static int Call( PyObject *args, char *text, int size ) {
	PyObject *result = args && hook ? PyObject_CallObject( hook, args ) : NULL;
	int allow = 1;

	Py_XDECREF( args );
	if ( !result ) {
		if ( PyErr_Occurred() ) {
			PyErr_Print();
		}
		return 1;
	}
	if ( result == Py_False ) {
		allow = 0;
	} else if ( text && PyUnicode_Check( result ) ) {
		PyObject *b = PyUnicode_AsEncodedString( result, "latin-1", "replace" );

		if ( b ) {
			snprintf( text, size, "%s", STR( b ) );
			Py_DECREF( b );
		} else {
			PyErr_Clear();
		}
	}
	Py_DECREF( result );
	return allow;
}

#define ENTER()		PyGILState_STATE gil = PyGILState_Ensure()
#define LEAVE()		PyGILState_Release( gil )

static void OnDeath( int victim, int killer, int mod ) {
	ENTER();
	Call( Py_BuildValue( "siii", "death", victim, killer, mod ), NULL, 0 );
	LEAVE();
}

static void OnPickup( int clientNum, const char *classname ) {
	ENTER();
	Call( Py_BuildValue( "siN", "pickup", clientNum, Text( classname ) ), NULL, 0 );
	LEAVE();
}

static void OnSpawn( int clientNum ) {
	ENTER();
	Call( Py_BuildValue( "si", "spawn", clientNum ), NULL, 0 );
	LEAVE();
}

static void OnRound( int state, int round, int winner, int msec ) {
	ENTER();
	Call( Py_BuildValue( "siiii", "round", state, round, winner, msec ), NULL, 0 );
	LEAVE();
}

static void OnExit( const char *reason ) {
	ENTER();
	Call( Py_BuildValue( "sN", "exit", Text( reason ) ), NULL, 0 );
	LEAVE();
}

static void H_SpawnServer( void ) {
	ENTER();
	Call( Py_BuildValue( "(s)", "spawn_server" ), NULL, 0 );
	LEAVE();
}

static void H_NewGame( const pluginGame_t *g, int restart ) {
	ENTER();
	game = (pluginGame_t *)g;
	game->OnDeath = OnDeath;
	game->OnPickup = OnPickup;
	game->OnSpawn = OnSpawn;
	game->OnRound = OnRound;
	game->OnExit = OnExit;
	Call( Py_BuildValue( "sN", "new_game", PyBool_FromLong( restart ) ), NULL, 0 );
	LEAVE();
}

static void H_GameShutdown( void ) {
	ENTER();
	if ( game ) {
		Call( Py_BuildValue( "(s)", "game_shutdown" ), NULL, 0 );
	}
	game = NULL;
	LEAVE();
}

static void H_Frame( void ) {
	ENTER();
	if ( game ) {
		Call( Py_BuildValue( "(s)", "frame" ), NULL, 0 );
	}
	LEAVE();
}

static int H_ClientConnect( int clientNum, int firstTime, int bot, char *refusal, int size ) {
	int allow;
	ENTER();
	// a string refuses with that text, and False with the usual one
	allow = Call( Py_BuildValue( "siii", "connect", clientNum, firstTime, bot ), refusal, size );
	if ( !allow ) {
		snprintf( refusal, size, "You are banned from this server." );
	} else if ( refusal[0] ) {
		allow = 0;
	}
	LEAVE();
	return allow;
}

static void H_ClientBegin( int clientNum ) {
	ENTER();
	Call( Py_BuildValue( "si", "begin", clientNum ), NULL, 0 );
	LEAVE();
}

static void H_ClientDisconnect( int clientNum ) {
	ENTER();
	Call( Py_BuildValue( "si", "disconnect", clientNum ), NULL, 0 );
	LEAVE();
}

static int H_ClientCommand( int clientNum, char *text, int size ) {
	int allow;
	ENTER();
	allow = Call( Py_BuildValue( "siN", "client_command", clientNum, Text( text ) ), text, size );
	LEAVE();
	return allow;
}

static int H_ServerCommand( int clientNum, char *text, int size ) {
	int allow;
	ENTER();
	allow = Call( Py_BuildValue( "siN", "server_command", clientNum, Text( text ) ), text, size );
	LEAVE();
	return allow;
}

static int H_Configstring( int index, char *value, int size ) {
	int allow;
	ENTER();
	allow = Call( Py_BuildValue( "siN", "configstring", index, Text( value ) ), value, size );
	LEAVE();
	return allow;
}

static void H_ConsoleCommand( const char *text ) {
	ENTER();
	Call( Py_BuildValue( "sN", "console_command", Text( text ) ), NULL, 0 );
	LEAVE();
}

static int H_ConsolePrint( const char *text ) {
	int allow;
	ENTER();
	allow = Call( Py_BuildValue( "sN", "console_print", Text( text ) ), NULL, 0 );
	LEAVE();
	return allow;
}

static const pluginHooks_t hooks = {
	PLUGIN_API_VERSION, NULL, H_SpawnServer, H_NewGame, H_GameShutdown, H_Frame, H_ClientConnect, H_ClientBegin,
	H_ClientDisconnect, H_ClientCommand, H_ServerCommand, H_Configstring, H_ConsoleCommand, H_ConsolePrint
};


static int AddPath( const char *path ) {
	PyObject *list = PySys_GetObject( "path" ), *s = PyUnicode_DecodeFSDefault( path );
	int failed = !list || !s || PyList_Insert( list, 0, s );

	Py_XDECREF( s );
	return !failed;
}

__attribute__( ( visibility( "default" ) ) ) const pluginHooks_t *PluginMain( const pluginEngine_t *engine ) {
	PyConfig config;
	PyStatus status;
	PyObject *module;
	pluginCvar_t cv;
	char path[4096];
	Dl_info self;

	if ( engine->version != PLUGIN_API_VERSION ) {
		return NULL;
	}
	eng = engine;
	// Python's own extension modules look its symbols up globally, and the engine loads libraries locally
	if ( dladdr( (void *)Py_IsInitialized, &self ) ) {
		dlopen( self.dli_fname, RTLD_NOW | RTLD_GLOBAL | RTLD_NOLOAD );
	}
	if ( PyImport_AppendInittab( "_notq3l", InitModule ) ) {
		return NULL;
	}
	PyConfig_InitPythonConfig( &config );
	config.install_signal_handlers = 0;
	config.parse_argv = 0;
	config.safe_path = 1;
	status = Py_InitializeFromConfig( &config );
	PyConfig_Clear( &config );
	if ( PyStatus_Exception( status ) ) {
		engine->Print( "minqlx: Python did not start.\n" );
		return NULL;
	}
	mainThread = PyThread_get_thread_ident();

	if ( engine->Cvar( "qlx_packagePath", &cv ) && cv.string[0] ) {
		AddPath( cv.string );
	}
	snprintf( path, sizeof( path ), "%s/minqlx", engine->installPath );
	AddPath( path );

	module = PyImport_ImportModule( "_minqlxtended" );
	hook = module ? PyObject_GetAttrString( module, "_hook" ) : NULL;
	Py_XDECREF( module );
	if ( !hook ) {
		PyErr_Print();
		engine->Print( "minqlx: minqlx/_minqlxtended.py did not load.\n" );
		PyEval_SaveThread();
		return NULL;
	}
	PyEval_SaveThread();
	return &hooks;
}
