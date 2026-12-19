/*
gpl-defrag fuzz target: the CGAZ and snap HUDs (code/cgame/cg_cgaz.c) with hostile cvar values, player states and usercmds.
The whole native cgame is linked; the engine's side of each syscall is stood in for here. The input is a fixed-size
header (player state, usercmd, promode, screen width, fov), then the 21 mdd_ cvar strings (CGAZ's, then the snap HUD's), one per line. Every
rectangle CGAZ draws must be finite and on the screen, and its colour finite and in 0..1; anything else is a finding.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "../../code/cgame/cg_local.h"
#include "../../code/cgame/cg_cgaz.h"

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size );
void dllEntry( dllSyscall_t syscallptr );

#define FUZZ_CVARS 21

static vmCvar_t *fuzz_vm[FUZZ_CVARS];
static int fuzz_vm_count;
static char fuzz_value[FUZZ_CVARS][MAX_CVAR_VALUE_STRING];
static usercmd_t fuzz_cmd;
static int fuzz_contents;
static float fuzz_fraction, fuzz_normal_z;
static int fuzz_surface;
static float fuzz_width, fuzz_height;

static float arg_float( intptr_t v ) {
	union { int32_t i; float f; } u;

	u.i = (int32_t)v;
	return u.f;
}

static void check_rect( float x, float y, float w, float h ) {
	if ( !isfinite( x ) || !isfinite( y ) || !isfinite( w ) || !isfinite( h ) ) {
		fprintf( stderr, "CGAZ drew a rectangle that is not finite: %g %g %g %g\n", x, y, w, h );
		abort();
	}
	if ( w < 0 || h < 0 || x < -1 || x + w > fuzz_width + 1 ) {
		fprintf( stderr, "CGAZ drew past the screen: %g %g %g %g (width %g)\n", x, y, w, h, fuzz_width );
		abort();
	}
}

static intptr_t QDECL Fuzz_Syscall( intptr_t cmd, ... ) {
	va_list ap;
	intptr_t r = 0;
	int i;

	va_start( ap, cmd );
	switch ( cmd ) {
	case CG_ERROR:
		fprintf( stderr, "CG_Error: %s", va_arg( ap, const char * ) );
		abort();
	case CG_CVAR_REGISTER: {
		vmCvar_t *vm = va_arg( ap, vmCvar_t * );
		if ( vm && fuzz_vm_count < FUZZ_CVARS ) {
			fuzz_vm[fuzz_vm_count++] = vm;
		}
		break;
	}
	case CG_CVAR_UPDATE: {
		vmCvar_t *vm = va_arg( ap, vmCvar_t * );
		for ( i = 0; i < fuzz_vm_count; i++ ) {
			if ( fuzz_vm[i] == vm ) {
				Q_strncpyz( vm->string, fuzz_value[i], sizeof( vm->string ) );
				vm->value = (float)atof( vm->string );
				vm->integer = atoi( vm->string );
			}
		}
		break;
	}
	case CG_GETCURRENTCMDNUMBER:
		r = 1;
		break;
	case CG_GETUSERCMD: {
		(void)va_arg( ap, int );
		*va_arg( ap, usercmd_t * ) = fuzz_cmd;
		r = 1;
		break;
	}
	case CG_CM_POINTCONTENTS:
		r = fuzz_contents;
		break;
	case CG_CM_BOXTRACE: {
		trace_t *t = va_arg( ap, trace_t * );
		memset( t, 0, sizeof( *t ) );
		t->fraction = fuzz_fraction;
		t->plane.normal[2] = fuzz_normal_z;
		t->surfaceFlags = fuzz_surface;
		t->entityNum = ENTITYNUM_WORLD;
		break;
	}
	case CG_R_SETCOLOR: {
		const float *c = va_arg( ap, const float * );
		if ( c ) {
			for ( i = 0; i < 4; i++ ) {
				if ( !( c[i] >= 0 && c[i] <= 1 ) ) {
					fprintf( stderr, "CGAZ set a colour out of range: %g\n", c[i] );
					abort();
				}
			}
		}
		break;
	}
	case CG_R_DRAWSTRETCHPIC: {
		float x = arg_float( va_arg( ap, intptr_t ) );
		float y = arg_float( va_arg( ap, intptr_t ) );
		float w = arg_float( va_arg( ap, intptr_t ) );
		float h = arg_float( va_arg( ap, intptr_t ) );
		check_rect( x, y, w, h );
		break;
	}
	case CG_MEMSET: {
		void *d = va_arg( ap, void * );
		int c = va_arg( ap, int );
		r = (intptr_t)memset( d, c, va_arg( ap, size_t ) );
		break;
	}
	case CG_MEMCPY: {
		void *d = va_arg( ap, void * );
		const void *s = va_arg( ap, const void * );
		r = (intptr_t)memcpy( d, s, va_arg( ap, size_t ) );
		break;
	}
	default:
		break;
	}
	va_end( ap );
	return r;
}

static size_t take( const uint8_t **data, size_t *size, void *out, size_t n ) {
	size_t k = n < *size ? n : *size;

	memset( out, 0, n );
	memcpy( out, *data, k );
	*data += k;
	*size -= k;
	return k;
}

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static qboolean ready;
	playerState_t *ps = &cg.predictedPlayerState;
	float f[8];
	int32_t n[6];
	signed char move[3];
	int i;

	if ( size > 1 << 16 ) {
		return 0;
	}
	if ( !ready ) {
		dllEntry( Fuzz_Syscall );
		CG_CGazRegisterCvars();
		ready = qtrue;
	}

	memset( ps, 0, sizeof( *ps ) );
	take( &data, &size, f, sizeof( f ) );
	take( &data, &size, n, sizeof( n ) );
	take( &data, &size, move, sizeof( move ) );
	ps->velocity[0] = f[0];
	ps->velocity[1] = f[1];
	ps->velocity[2] = f[2];
	ps->viewangles[YAW] = f[3];
	ps->viewangles[PITCH] = f[4];
	fuzz_fraction = f[5];
	fuzz_normal_z = f[6];
	cg.refdef.fov_x = f[7];
	ps->pm_flags = n[0];
	ps->pm_type = n[1] & 7;
	ps->speed = n[2];
	ps->gravity = n[3];
	ps->powerups[PW_FLIGHT] = n[4] & 1;
	ps->powerups[PW_INVULNERABILITY] = n[4] & 2;
	ps->viewheight = (signed char)( n[4] >> 8 );
	fuzz_contents = ( n[4] & 4 ) ? CONTENTS_WATER : 0;
	fuzz_surface = ( n[4] & 8 ) ? SURF_SLICK : 0;
	cgs.df_promode = ( n[4] >> 4 ) & 3;
	fuzz_width = (float)( 1 + ( (uint32_t)n[5] % 7680 ) );
	fuzz_height = fuzz_width * 9 / 16;
	cgs.glconfig.vidWidth = (int)fuzz_width;
	cgs.glconfig.vidHeight = (int)fuzz_height;
	memset( &fuzz_cmd, 0, sizeof( fuzz_cmd ) );
	fuzz_cmd.forwardmove = move[0];
	fuzz_cmd.rightmove = move[1];
	fuzz_cmd.upmove = move[2];
	cg.demoPlayback = qfalse;

	for ( i = 0; i < FUZZ_CVARS; i++ ) {
		size_t len = 0;
		while ( len < size && data[len] != '\n' ) {
			len++;
		}
		if ( len > MAX_CVAR_VALUE_STRING - 1 ) {
			len = MAX_CVAR_VALUE_STRING - 1;
		}
		memcpy( fuzz_value[i], data, len );
		fuzz_value[i][len] = '\0';
		while ( size && *data != '\n' ) {
			data++;
			size--;
		}
		if ( size ) {
			data++;
			size--;
		}
	}
	CG_DrawCGaz();
	return 0;
}
