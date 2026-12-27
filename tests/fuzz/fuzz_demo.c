/*
gpl-defrag fuzz target: a whole demo through the native cgame (code/cgame/cg_demo.c and everything behind it): its
gamestate, server commands and snapshots, for each game whose demos play. The engine's side of each syscall is stood
in for here, with the widths msg.c reads each field in.
The input: configstrings, one "<index> <string>" per line, an empty line, then records: 'c' and a server command to
the end of the line, or 's', a player state, a count and that many entity states.
FUZZ_PRINT=1 prints why a demo was dropped. CG_Error is how cgame refuses a demo and ends the run; the errors a checked snapshot must never cause are findings.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "../../code/cgame/cg_local.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size );
void dllEntry( dllSyscall_t syscallptr );
intptr_t vmMain( int command, int arg0, int arg1, int arg2 );

#define FUZZ_INLINE_MODELS	8
#define FUZZ_SNAPSHOTS		32
#define FUZZ_COMMANDS		64
#define FUZZ_ENTITIES		8

static const char * const never[] = {
	"Unknown event", "Bad item index", "Bad entity type", "Bad animation", "Bad player movement", "Bad clientNum",
	"out of range", "WP_NUM_WEAPONS", "find weapon", "bad index", "HoldableItem", "unknown trType", "unknown command"
};

typedef struct {
	int			offset, bits;	// 0 a float
} field_t;

#define P( x, b )	{ offsetof( playerState_t, x ), b }
#define E( x, b )	{ offsetof( entityState_t, x ), b }

// what the demo's reader can give: the narrow fields of msg.c, in the widest of the two layouts
static const field_t psFields[] = {
	P( clientNum, 8 ), P( weapon, 5 ), P( legsAnim, 8 ), P( torsoAnim, 8 ), P( movementDir, 4 ), P( events[0], 8 ),
	P( events[1], 8 ), P( eventParms[0], 8 ), P( eventParms[1], 8 ), P( externalEvent, 10 ), P( externalEventParm, 8 ),
	P( eventSequence, 16 ), P( pm_type, 8 ), P( pm_flags, 24 ), P( groundEntityNum, 10 ), P( loopSound, 16 ),
	P( generic1, 8 ), P( weaponstate, 4 ), P( legsTimer, 8 ), P( torsoTimer, 12 ), P( bobCycle, 8 ), P( eFlags, 24 ),
	P( damageEvent, 8 ), P( damageYaw, 8 ), P( damagePitch, 8 ), P( damageCount, 8 ), P( gravity, 16 ), P( speed, 16 ),
	P( jumppad_ent, 10 ), P( commandTime, 30 ), P( pm_time, 15 ), P( viewheight, 7 ), P( weaponTime, 15 ),
	P( delta_angles[0], 16 ), P( delta_angles[1], 16 ), P( delta_angles[2], 16 )
};

static const field_t esFields[] = {
	E( number, 10 ), E( eType, 8 ), E( eFlags, 19 ), E( pos.trType, 8 ), E( apos.trType, 8 ), E( otherEntityNum, 10 ),
	E( otherEntityNum2, 10 ), E( groundEntityNum, 10 ), E( loopSound, 8 ), E( modelindex, 8 ), E( modelindex2, 8 ),
	E( clientNum, 8 ), E( frame, 16 ), E( solid, 24 ), E( event, 10 ), E( eventParm, 8 ), E( powerups, 16 ),
	E( weapon, 8 ), E( legsAnim, 8 ), E( torsoAnim, 8 ), E( generic1, 8 ), E( time, 30 ), E( time2, 30 ),
	E( pos.trTime, 30 ), E( apos.trTime, 30 )
};

static jmp_buf		fuzz_drop;
static gameState_t	fuzz_gs;
static snapshot_t	fuzz_snaps[FUZZ_SNAPSHOTS];
static int			fuzz_num_snaps;
static char			fuzz_commands[FUZZ_COMMANDS][MAX_STRING_CHARS];
static int			fuzz_num_commands;
static char			fuzz_line[MAX_STRING_CHARS];
static char			*fuzz_argv[512];
static int			fuzz_argc;
static const char	*fuzz_file;
static int			fuzz_file_pos;

// the player's animation.cfg, as every model needs one
static const char	fuzz_animation[] =
	"sex m\n"
	"0 30 0 20\n29 1 0 20\n30 30 0 20\n59 1 0 20\n60 30 0 20\n89 1 0 20\n90 40 0 20\n130 6 0 15\n136 6 0 15\n142 5 0 20\n"
	"147 4 0 20\n151 1 0 15\n152 1 0 15\n153 8 8 20\n161 12 12 20\n173 9 9 18\n182 10 10 20\n192 10 10 15\n202 8 0 15\n"
	"210 1 0 15\n211 8 0 15\n219 1 0 15\n220 10 10 15\n230 10 10 15\n240 7 7 15\n";

static void tokenize( const char *text ) {
	char	*s = fuzz_line;

	Q_strncpyz( fuzz_line, text, sizeof( fuzz_line ) );
	fuzz_argc = 0;
	while ( fuzz_argc < ARRAY_LEN( fuzz_argv ) ) {
		while ( *s && (byte)*s <= ' ' ) {
			s++;
		}
		if ( !*s ) {
			break;
		}
		if ( *s == '"' ) {
			fuzz_argv[fuzz_argc++] = ++s;
			while ( *s && *s != '"' ) {
				s++;
			}
		} else {
			fuzz_argv[fuzz_argc++] = s;
			while ( (byte)*s > ' ' ) {
				s++;
			}
		}
		if ( !*s ) {
			break;
		}
		*s++ = '\0';
	}
}

// the engine's CL_ConfigstringModified
static void set_string( int index, const char *s ) {
	static gameState_t	out;
	int			i, len;
	const char	*t;

	memset( &out, 0, sizeof( out ) );
	out.dataCount = 1;
	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ ) {
		t = i == index ? s : fuzz_gs.stringData + fuzz_gs.stringOffsets[i];
		len = strlen( t );
		if ( !len || out.dataCount + len + 1 > MAX_GAMESTATE_CHARS ) {
			continue;
		}
		out.stringOffsets[i] = out.dataCount;
		memcpy( out.stringData + out.dataCount, t, len + 1 );
		out.dataCount += len + 1;
	}
	fuzz_gs = out;
}

static intptr_t QDECL Fuzz_Syscall( intptr_t cmd, ... ) {
	va_list		ap;
	intptr_t	a[8];
	int			i;

	va_start( ap, cmd );
	for ( i = 0 ; i < 8 ; i++ ) {
		a[i] = va_arg( ap, intptr_t );
	}
	va_end( ap );

	switch ( cmd ) {
	case 701:	// trap_GetValue
		if ( !strcmp( (const char *)a[2], "demoPlaying_GPLDEFRAG" ) ) {
			Q_strncpyz( (char *)a[0], "1", (int)a[1] );
			return qtrue;
		}
		return qfalse;
	case CG_ERROR:
		for ( i = 0 ; i < ARRAY_LEN( never ) ; i++ ) {
			if ( strstr( (const char *)a[0], never[i] ) ) {
				fprintf( stderr, "CG_Error: %s", (const char *)a[0] );
				abort();
			}
		}
		if ( getenv( "FUZZ_PRINT" ) ) {
			fprintf( stderr, "dropped: %s\n", (const char *)a[0] );
		}
		longjmp( fuzz_drop, 1 );
	case CG_CVAR_REGISTER: {
		vmCvar_t *vm = (vmCvar_t *)a[0];
		if ( vm ) {
			Q_strncpyz( vm->string, (const char *)a[2], sizeof( vm->string ) );
			vm->value = atof( vm->string );
			vm->integer = atoi( vm->string );
			vm->modificationCount = 1;
		}
		return 0;
	}
	case CG_CVAR_VARIABLESTRINGBUFFER:
		Q_strncpyz( (char *)a[1], strcmp( (const char *)a[0], "//trap_GetValue" ) ? "" : "701", (int)a[2] );
		return 0;
	case CG_ARGC:
		return fuzz_argc;
	case CG_ARGV:
		Q_strncpyz( (char *)a[1], (int)a[0] >= 0 && (int)a[0] < fuzz_argc ? fuzz_argv[(int)a[0]] : "", (int)a[2] );
		return 0;
	case CG_ARGS:
		*(char *)a[0] = '\0';
		return 0;
	case CG_FS_FOPENFILE: {
		const char *name = (const char *)a[0];
		fuzz_file = strstr( name, "animation.cfg" ) ? fuzz_animation : 
			strstr( name, ".bsp" ) || strstr( name, ".skin" ) ? "x" : NULL;
		fuzz_file_pos = 0;
		*(fileHandle_t *)a[1] = fuzz_file ? 1 : 0;
		return fuzz_file ? (int)strlen( fuzz_file ) : -1;
	}
	case CG_FS_READ:
		if ( !fuzz_file || (int)a[1] < 0 || (int)a[1] > (int)strlen( fuzz_file ) - fuzz_file_pos ) {
			abort();
		}
		memcpy( (void *)a[0], fuzz_file + fuzz_file_pos, (int)a[1] );
		fuzz_file_pos += (int)a[1];
		return 0;
	case CG_CM_NUMINLINEMODELS:
		return FUZZ_INLINE_MODELS;
	case CG_CM_INLINEMODEL:
		if ( (int)a[0] < 0 || (int)a[0] >= FUZZ_INLINE_MODELS ) {
			fprintf( stderr, "CM_InlineModel: %d\n", (int)a[0] );
			abort();
		}
		return 1;
	case CG_CM_BOXTRACE:
	case CG_CM_TRANSFORMEDBOXTRACE:
	case CG_CM_CAPSULETRACE:
	case CG_CM_TRANSFORMEDCAPSULETRACE: {
		trace_t *t = (trace_t *)a[0];
		memset( t, 0, sizeof( *t ) );
		t->fraction = 0.5f;
		t->plane.normal[2] = 1;
		t->entityNum = ENTITYNUM_WORLD;
		return 0;
	}
	case CG_R_REGISTERMODEL:
	case CG_R_REGISTERSKIN:
	case CG_R_REGISTERSHADER:
	case CG_R_REGISTERSHADERNOMIP:
	case CG_S_REGISTERSOUND:
		return 1;
	case CG_R_LERPTAG:
		memset( (void *)a[0], 0, sizeof( orientation_t ) );
		return 1;
	case CG_R_MODELBOUNDS:
		VectorSet( (float *)a[1], -8, -8, -8 );
		VectorSet( (float *)a[2], 8, 8, 8 );
		return 0;
	case CG_GETGLCONFIG:
		memset( (void *)a[0], 0, sizeof( glconfig_t ) );
		( (glconfig_t *)a[0] )->vidWidth = 1280;
		( (glconfig_t *)a[0] )->vidHeight = 720;
		return 0;
	case CG_GETGAMESTATE:
		*(gameState_t *)a[0] = fuzz_gs;
		return 0;
	case CG_GETCURRENTSNAPSHOTNUMBER:
		*(int *)a[0] = fuzz_num_snaps;
		*(int *)a[1] = fuzz_num_snaps ? fuzz_snaps[fuzz_num_snaps - 1].serverTime : 0;
		return 0;
	case CG_GETSNAPSHOT:
		if ( (int)a[0] < 1 || (int)a[0] > fuzz_num_snaps ) {
			return qfalse;
		}
		*(snapshot_t *)a[1] = fuzz_snaps[(int)a[0] - 1];
		return qtrue;
	case CG_GETSERVERCOMMAND:
		if ( (int)a[0] < 1 || (int)a[0] > fuzz_num_commands ) {
			return qfalse;
		}
		tokenize( fuzz_commands[(int)a[0] - 1] );
		if ( fuzz_argc > 2 && !strcmp( fuzz_argv[0], "cs" ) && (unsigned)atoi( fuzz_argv[1] ) < MAX_CONFIGSTRINGS ) {
			set_string( atoi( fuzz_argv[1] ), fuzz_argv[2] );
		}
		return qtrue;
	case CG_GETUSERCMD:
		memset( (void *)a[1], 0, sizeof( usercmd_t ) );
		return qtrue;
	case CG_MEMSET:
		return (intptr_t)memset( (void *)a[0], (int)a[1], (size_t)a[2] );
	case CG_MEMCPY:
		return (intptr_t)memcpy( (void *)a[0], (const void *)a[1], (size_t)a[2] );
	case CG_STRNCPY:
		return (intptr_t)strncpy( (char *)a[0], (const char *)a[1], (size_t)a[2] );
	default:
		return 0;
	}
}

static void take( const uint8_t **data, size_t *size, void *out, size_t n ) {
	const size_t	k = n < *size ? n : *size;

	memset( out, 0, n );
	memcpy( out, *data, k );
	*data += k;
	*size -= k;
}

static size_t take_line( const uint8_t **data, size_t *size, char *out, size_t outsize ) {
	size_t	len = 0, k;

	while ( len < *size && (*data)[len] != '\n' ) {
		len++;
	}
	k = len < outsize - 1 ? len : outsize - 1;
	memcpy( out, *data, k );
	out[k] = '\0';
	k = len < *size ? len + 1 : len;
	*data += k;
	*size -= k;
	return len;
}

static void narrow( void *state, const field_t *f, int count ) {
	for ( ; count > 0 ; count--, f++ ) {
		*(int *)( (byte *)state + f->offset ) &= (int)( ( 1u << f->bits ) - 1 );
	}
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static char	line[BIG_INFO_STRING];
	snapshot_t	*snap;
	uint8_t		op, count;
	int			i, time;

	if ( size > 1 << 18 ) {
		return 0;
	}
	dllEntry( Fuzz_Syscall );
	memset( &fuzz_gs, 0, sizeof( fuzz_gs ) );
	fuzz_gs.dataCount = 1;
	fuzz_num_snaps = fuzz_num_commands = 0;

	while ( size && take_line( &data, &size, line, sizeof( line ) ) ) {
		char *s = strchr( line, ' ' );
		if ( s && (unsigned)atoi( line ) < MAX_CONFIGSTRINGS ) {
			set_string( atoi( line ), s + 1 );
		}
	}
	while ( size ) {
		take( &data, &size, &op, 1 );
		if ( op == 'c' && fuzz_num_commands < FUZZ_COMMANDS ) {
			take_line( &data, &size, fuzz_commands[fuzz_num_commands++], MAX_STRING_CHARS );
		} else if ( op == 's' && fuzz_num_snaps < FUZZ_SNAPSHOTS ) {
			snap = &fuzz_snaps[fuzz_num_snaps++];
			memset( snap, 0, sizeof( *snap ) );
			snap->serverTime = 1000 + fuzz_num_snaps * 50;
			snap->serverCommandSequence = fuzz_num_commands;
			take( &data, &size, &snap->ps, sizeof( snap->ps ) );
			narrow( &snap->ps, psFields, ARRAY_LEN( psFields ) );
			for ( i = 0 ; i < MAX_STATS ; i++ ) {
				snap->ps.stats[i] = (short)snap->ps.stats[i];
				snap->ps.persistant[i] = (short)snap->ps.persistant[i];
				snap->ps.ammo[i] = (short)snap->ps.ammo[i];
			}
			take( &data, &size, &count, 1 );
			snap->numEntities = count % ( FUZZ_ENTITIES + 1 );
			for ( i = 0 ; i < snap->numEntities ; i++ ) {
				take( &data, &size, &snap->entities[i], sizeof( entityState_t ) );
				narrow( &snap->entities[i], esFields, ARRAY_LEN( esFields ) );
			}
		}
	}

	if ( setjmp( fuzz_drop ) ) {
		return 0;
	}
	srand( 1 );
	vmMain( CG_INIT, 0, 0, 0 );
	for ( time = 1050 ; time < 1050 + fuzz_num_snaps * 50 ; time += 25 ) {
		vmMain( CG_DRAW_ACTIVE_FRAME, time, STEREO_CENTER, qtrue );
	}
	vmMain( CG_SHUTDOWN, 0, 0, 0 );
	return 0;
}
