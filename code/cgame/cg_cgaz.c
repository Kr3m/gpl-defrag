/*
 * CGAZ: the strafe zones HUD (mdd_cgaz*) and the snap zones HUD (mdd_snap*), ported from cgame_proxymod's
 * src/cg_cgaz.c, src/cg_snap.c, src/bg_pmove.c and src/cg_draw.c (Kr3m's fork of Jelvan1's proxymod, commit cfa74ea; code/cgame/IMPORT.md).
 *
 * Copyright (C) 2019-2024 the cgame_proxymod authors (Jelvan1 and contributors).
 * Changes for gpl-defrag Copyright (C) 2026 Kevin Remisoski (Kr3m).
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details. A build that contains this file is GPL-3.0-or-later.
 *
 * The zones come from DeFRaG's movement model as proxymod has it (its constants and 8 ms step, the 125 fps
 * reference), re-run here on a copy of the predicted player state and the current usercmd. Nothing here changes
 * the game's own pmove state.
 */

#include "cg_local.h"
#include "../game/bg_local.h"
#include "cg_cgaz.h"

// DeFRaG's movement constants, as proxymod has them (include/bg_local.h)
#define CGAZ_FRAMETIME				0.008f
#define CGAZ_STOPSPEED				100.f
#define CGAZ_DUCKSCALE				0.25f
#define CGAZ_SWIMSCALE				0.50f
#define CGAZ_ACCELERATE				10.f
#define CGAZ_AIRACCELERATE			1.f
#define CGAZ_SLICKACCELERATE		1.f
#define CGAZ_CPM_ACCELERATE			15.f
#define CGAZ_CPM_SLICKACCELERATE	15.f
#define CGAZ_CPM_AIRSTOPACCELERATE	2.5f
#define CGAZ_CPM_AIRSTRAFEACCEL		70.f
#define CGAZ_CPM_AIRWISHSPEED		30.f
#define CGAZ_FRICTION				6.f
#define CGAZ_WATERFRICTION			1.f
#define CGAZ_FLIGHTFRICTION			3.f
#define CGAZ_SPECTATORFRICTION		5.f
#define CGAZ_JUMP_VELOCITY			270

#define CGAZ_PROMODE				1	// df_promode 1: CPM

// proxymod's CVAR_ARCHIVE_ND: archived, but not written to the config while at its default (the engine's
// CVAR_NODEFAULT, which the game code's q_shared.h does not name)
#define CGAZ_ARCHIVE_ND		( CVAR_ARCHIVE | 0x4000 )

// mdd_cgaz_trueness bits
#define CGAZ_JUMPCROUCH	1
#define CGAZ_CPM		2
#define CGAZ_GROUND		4

// values read from cvars are kept to this range, so no infinite or huge number reaches the drawing
#define CGAZ_MAX_VALUE	100000.f

static vmCvar_t cgaz;
static vmCvar_t cgaz_trueness;
static vmCvar_t cgaz_min_speed;
static vmCvar_t cgaz_yh;
static vmCvar_t cgaz_rgbaNoAccel;
static vmCvar_t cgaz_rgbaPartialAccel;
static vmCvar_t cgaz_rgbaFullAccel;
static vmCvar_t cgaz_rgbaTurnZone;
static vmCvar_t mdd_fov;
static vmCvar_t mdd_projection;
static vmCvar_t snap;
static vmCvar_t snap_trueness;
static vmCvar_t snap_min_speed;
static vmCvar_t snap_scale;
static vmCvar_t snap_yh;
static vmCvar_t snap_rgba[6];	// def, alt, hl_def, hl_alt, 45_def, 45_alt

typedef struct {
	vmCvar_t	*vmCvar;
	const char	*name;
	const char	*defaultString;
	int			flags;
} cgazCvar_t;

// proxymod's names, defaults and flags, so DeFRaG configs (bundle_hud.cfg) work unchanged
static const cgazCvar_t cgazCvars[] = {
	{ &cgaz, "mdd_cgaz", "0b1", CGAZ_ARCHIVE_ND },
	{ &cgaz_trueness, "mdd_cgaz_trueness", "0b110", CGAZ_ARCHIVE_ND },
	{ &cgaz_min_speed, "mdd_cgaz_min_speed", "1", CGAZ_ARCHIVE_ND },
	{ &cgaz_yh, "mdd_cgaz_yh", "180 8", CGAZ_ARCHIVE_ND },
	{ &cgaz_rgbaNoAccel, "mdd_cgaz_rgbaNoAccel", ".25 .25 .25 .5", CGAZ_ARCHIVE_ND },
	{ &cgaz_rgbaPartialAccel, "mdd_cgaz_rgbaPartialAccel", "0 1 0 .5", CGAZ_ARCHIVE_ND },
	{ &cgaz_rgbaFullAccel, "mdd_cgaz_rgbaFullAccel", "0 .25 .25 .5", CGAZ_ARCHIVE_ND },
	{ &cgaz_rgbaTurnZone, "mdd_cgaz_rgbaTurnZone", "1 1 0 .5", CGAZ_ARCHIVE_ND },
	// proxymod's HUD-wide view settings, used by its angle drawing
	{ &mdd_fov, "mdd_fov", "0", CGAZ_ARCHIVE_ND },
	{ &mdd_projection, "mdd_projection", "0", CGAZ_ARCHIVE_ND },
	// the snap zones HUD
	{ &snap, "mdd_snap", "0b00011", CGAZ_ARCHIVE_ND },
	{ &snap_trueness, "mdd_snap_trueness", "0b000", CGAZ_ARCHIVE_ND },
	{ &snap_min_speed, "mdd_snap_min_speed", "0", CGAZ_ARCHIVE_ND },
	{ &snap_scale, "mdd_snap_scale", "1", CGAZ_ARCHIVE_ND },
	{ &snap_yh, "mdd_snap_yh", "176 4", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[0], "mdd_snap_def_rgba", ".9 .5 .7 .7", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[1], "mdd_snap_alt_rgba", ".05 .05 .05 .15", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[2], "mdd_snap_hl_def_rgba", ".5 .7 .9 .7", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[3], "mdd_snap_hl_alt_rgba", ".5 .7 .9 .15", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[4], "mdd_snap_45_def_rgba", ".5 .7 .9 .7", CGAZ_ARCHIVE_ND },
	{ &snap_rgba[5], "mdd_snap_45_alt_rgba", ".05 .05 .05 .15", CGAZ_ARCHIVE_ND },
};

typedef struct {
	float		g_squared;	// 0 when not on slick
	float		v_squared;
	float		vf_squared;
	float		a_squared;
	float		v;
	float		vf;
	float		a;
	float		wishspeed;
} cgazState_t;

typedef struct {
	float		d_min;
	float		d_opt;
	float		d_max_cos;
	float		d_max;
	float		d_vel;
	vec2_t		wishvel;

	int			flags;		// mdd_cgaz, parsed
	int			trueness;	// mdd_cgaz_trueness, parsed
	int			snapFlags;	// mdd_snap, parsed
	int			snapTrueness;	// mdd_snap_trueness, parsed

	pmove_t		pm;
	playerState_t ps;
	pml_t		pml;
} cgaz_t;

static cgaz_t s;

static void CG_CGazReadCmd( int defaultForward, int defaultRight );
static void CG_SnapPmove( void );


/*
==================
CG_CGazParseInt

proxymod's cvar_getInteger: an integer in binary (0b…), hex, octal or decimal, with a sign
==================
*/
static int CG_CGazParseInt( const char *str ) {
	const char	*p = str;
	int			sign = 1, base = 10;
	unsigned	value = 0;
	int			digits = 0;

	while ( *p == ' ' || *p == '\t' ) {
		p++;
	}
	if ( *p == '-' ) {
		sign = -1;
		p++;
	} else if ( *p == '+' ) {
		p++;
	}
	if ( p[0] == '0' && ( p[1] == 'b' || p[1] == 'B' ) ) {
		base = 2;
		p += 2;
	} else if ( p[0] == '0' && ( p[1] == 'x' || p[1] == 'X' ) ) {
		base = 16;
		p += 2;
	} else if ( p[0] == '0' ) {
		base = 8;
	}
	for ( ; *p; p++ ) {
		int d;
		if ( *p >= '0' && *p <= '9' ) {
			d = *p - '0';
		} else if ( *p >= 'a' && *p <= 'f' ) {
			d = *p - 'a' + 10;
		} else if ( *p >= 'A' && *p <= 'F' ) {
			d = *p - 'A' + 10;
		} else {
			break;
		}
		if ( d >= base ) {
			break;
		}
		if ( ++digits > 31 ) {	// keep it inside an int
			break;
		}
		value = value * base + d;
		if ( value > 0x7fffffffu ) {
			value = 0x7fffffffu;
			break;
		}
	}
	return sign * (int)value;
}


/*
==================
CG_CGazParseVec

Reads up to size numbers from a cvar string; a missing or bad one is 0, and each is kept finite and in range
==================
*/
static void CG_CGazParseVec( const char *str, float *vec, int size ) {
	const char	*p = str;
	char		token[32];
	int			i, n;

	for ( i = 0; i < size; i++ ) {
		float v;

		while ( *p == ' ' || *p == '\t' ) {
			p++;
		}
		for ( n = 0; *p && *p != ' ' && *p != '\t'; p++ ) {
			if ( n < (int)sizeof( token ) - 1 ) {
				token[n++] = *p;
			}
		}
		token[n] = '\0';
		v = n ? (float)atof( token ) : 0.0f;
		if ( !( v == v ) ) {	// NaN
			v = 0.0f;
		}
		if ( v > CGAZ_MAX_VALUE ) {
			v = CGAZ_MAX_VALUE;
		} else if ( v < -CGAZ_MAX_VALUE ) {
			v = -CGAZ_MAX_VALUE;
		}
		vec[i] = v;
	}
}


static void CG_CGazParseColor( const char *str, vec4_t color ) {
	int i;

	CG_CGazParseVec( str, color, 4 );
	for ( i = 0; i < 4; i++ ) {
		if ( color[i] < 0.0f ) {
			color[i] = 0.0f;
		} else if ( color[i] > 1.0f ) {
			color[i] = 1.0f;
		}
	}
}


void CG_CGazRegisterCvars( void ) {
	int i;

	for ( i = 0; i < ARRAY_LEN( cgazCvars ); i++ ) {
		trap_Cvar_Register( cgazCvars[i].vmCvar, cgazCvars[i].name, cgazCvars[i].defaultString,
			cgazCvars[i].flags );
	}
}


static void CG_CGazUpdateCvars( void ) {
	int i;

	for ( i = 0; i < ARRAY_LEN( cgazCvars ); i++ ) {
		trap_Cvar_Update( cgazCvars[i].vmCvar );
	}
	s.flags = CG_CGazParseInt( cgaz.string );
	s.trueness = CG_CGazParseInt( cgaz_trueness.string );
	s.snapFlags = CG_CGazParseInt( snap.string );
	s.snapTrueness = CG_CGazParseInt( snap_trueness.string );
}


/*
=============================================================================

ANGLE DRAWING (proxymod's cg_draw.c)

Angles are in radians. x is in real pixels across the whole screen; y and h are in proxymod's units, the
640-wide virtual screen scaled the same on both axes (y * vidWidth / 640), so its configs land in the same place.

=============================================================================
*/

static float CG_CGazAngleNormalizePI( float angle ) {
	angle = fmodf( angle + (float)M_PI, 2 * (float)M_PI );
	return angle < 0 ? angle + (float)M_PI : angle - (float)M_PI;
}


static float CG_CGazFovX( void ) {
	float fov = mdd_fov.value > 0 ? mdd_fov.value : cg.refdef.fov_x;

	if ( !( fov > 1.0f ) ) {
		fov = 1.0f;
	} else if ( fov > 359.0f ) {
		fov = 359.0f;
	}
	return DEG2RAD( fov );
}


static float CG_CGazProjectionX( float angle, float half_fov_x ) {
	const float width = (float)cgs.glconfig.vidWidth;

	if ( angle >= half_fov_x ) {
		return 0;
	}
	if ( angle <= -half_fov_x ) {
		return width;
	}
	switch ( mdd_projection.integer ) {
	default:
	case 0:	// rectilinear; breaks with fov >= 180
		if ( half_fov_x >= (float)M_PI / 2 ) {
			return width / 2 * ( 1 - angle / half_fov_x );
		}
		return width / 2 * ( 1 - tanf( angle ) / tanf( half_fov_x ) );
	case 1:	// cylindrical
		return width / 2 * ( 1 - angle / half_fov_x );
	case 2:	// panini
		return width / 2 * ( 1 - tanf( angle / 2 ) / tanf( half_fov_x / 2 ) );
	}
}


static void CG_CGazFillRect( float x, float y, float w, float h, const vec4_t color ) {
	if ( w <= 0 || h <= 0 || color[3] <= 0 ) {
		return;
	}
	trap_R_SetColor( color );
	trap_R_DrawStretchPic( x, y, w, h, 0, 0, 0, 0, cgs.media.whiteShader );
	trap_R_SetColor( NULL );
}


static void CG_CGazFillAngleYaw( float start, float end, float yaw, float y, float h, const vec4_t color ) {
	const float	width = (float)cgs.glconfig.vidWidth;
	const float	scale = width / SCREEN_WIDTH;
	const float	half_fov_x = CG_CGazFovX() / 2;
	qboolean	split;
	float		x1, x2;

	if ( !isfinite( start ) || !isfinite( end ) || !isfinite( yaw ) ) {
		return;
	}
	y *= scale;
	h *= scale;

	if ( fabsf( end - start ) > 2 * (float)M_PI ) {
		CG_CGazFillRect( 0, y, width, h, color );
		return;
	}

	split = end > start;
	start = CG_CGazAngleNormalizePI( start - yaw );
	end = CG_CGazAngleNormalizePI( end - yaw );
	if ( end > start ) {
		const float tmp = start;
		split = !split;
		start = end;
		end = tmp;
	}
	x1 = CG_CGazProjectionX( start, half_fov_x );
	x2 = CG_CGazProjectionX( end, half_fov_x );

	if ( !split ) {
		CG_CGazFillRect( x1, y, x2 - x1, h, color );
	} else {
		CG_CGazFillRect( 0, y, x1, h, color );
		CG_CGazFillRect( x2, y, width - x2, h, color );
	}
}


/*
=============================================================================

PMOVE RE-RUN (proxymod's bg_pmove.c and cg_cgaz.c)

=============================================================================
*/

static float CG_CGazLength2( const float *v ) {
	return sqrtf( v[0] * v[0] + v[1] * v[1] );
}


static float CG_CGazLengthSquared2( const float *v ) {
	return v[0] * v[0] + v[1] * v[1];
}


static float CG_CGazCmdScale( const usercmd_t *cmd, qboolean upmove ) {
	int		max = abs( cmd->forwardmove );
	float	total;

	if ( abs( cmd->rightmove ) > max ) {
		max = abs( cmd->rightmove );
	}
	if ( upmove && abs( cmd->upmove ) > max ) {
		max = abs( cmd->upmove );
	}
	if ( !max ) {
		return 0;
	}
	total = (float)( cmd->forwardmove * cmd->forwardmove + cmd->rightmove * cmd->rightmove );
	if ( upmove ) {
		total += (float)( cmd->upmove * cmd->upmove );
	}
	return (float)s.ps.speed * max / ( 127.f * sqrtf( total ) );
}


static qboolean CG_CGazCheckJump( void ) {
	if ( s.ps.pm_flags & PMF_RESPAWNED ) {
		return qfalse;
	}
	if ( s.pm.cmd.upmove < 10 ) {
		return qfalse;
	}
	if ( s.ps.pm_flags & PMF_JUMP_HELD ) {
		s.pm.cmd.upmove = 0;
		return qfalse;
	}
	s.pml.groundPlane = qfalse;
	s.pml.walking = qfalse;
	s.ps.pm_flags |= PMF_JUMP_HELD;
	s.ps.groundEntityNum = ENTITYNUM_NONE;
	s.ps.velocity[2] = CGAZ_JUMP_VELOCITY;
	return qtrue;
}


static qboolean CG_CGazCorrectAllSolid( trace_t *trace ) {
	vec3_t	point;
	int		i, j, k;

	for ( i = -1; i <= 1; i++ ) {
		for ( j = -1; j <= 1; j++ ) {
			for ( k = -1; k <= 1; k++ ) {
				VectorCopy( s.ps.origin, point );
				point[0] += (float)i;
				point[1] += (float)j;
				point[2] += (float)k;
				trap_CM_BoxTrace( trace, point, point, s.pm.mins, s.pm.maxs, 0, s.pm.tracemask );
				if ( !trace->allsolid ) {
					VectorCopy( s.ps.origin, point );
					point[2] -= 0.25f;
					trap_CM_BoxTrace( trace, s.ps.origin, point, s.pm.mins, s.pm.maxs, 0, s.pm.tracemask );
					s.pml.groundTrace = *trace;
					return qtrue;
				}
			}
		}
	}
	s.ps.groundEntityNum = ENTITYNUM_NONE;
	s.pml.groundPlane = qfalse;
	s.pml.walking = qfalse;
	return qfalse;
}


static void CG_CGazGroundTrace( void ) {
	vec3_t	point;
	trace_t	trace;

	VectorCopy( s.ps.origin, point );
	point[2] -= 0.25f;
	trap_CM_BoxTrace( &trace, s.ps.origin, point, s.pm.mins, s.pm.maxs, 0, s.pm.tracemask );
	s.pml.groundTrace = trace;

	if ( trace.allsolid && !CG_CGazCorrectAllSolid( &trace ) ) {
		return;
	}
	if ( trace.fraction == 1.f ) {
		s.ps.groundEntityNum = ENTITYNUM_NONE;
		s.pml.groundPlane = qfalse;
		s.pml.walking = qfalse;
		return;
	}
	// thrown off the ground
	if ( s.ps.velocity[2] > 0 && DotProduct( s.ps.velocity, trace.plane.normal ) > 10 ) {
		s.ps.groundEntityNum = ENTITYNUM_NONE;
		s.pml.groundPlane = qfalse;
		s.pml.walking = qfalse;
		return;
	}
	// too steep to stand on
	if ( trace.plane.normal[2] < MIN_WALK_NORMAL ) {
		s.ps.groundEntityNum = ENTITYNUM_NONE;
		s.pml.groundPlane = qtrue;
		s.pml.walking = qfalse;
		return;
	}
	s.pml.groundPlane = qtrue;
	s.pml.walking = qtrue;
	if ( s.ps.pm_flags & PMF_TIME_WATERJUMP ) {
		s.ps.pm_flags &= ~( PMF_TIME_WATERJUMP | PMF_TIME_LAND );
		s.ps.pm_time = 0;
	}
	if ( s.ps.groundEntityNum == ENTITYNUM_NONE && s.pml.previous_velocity[2] < -200 ) {
		s.ps.pm_flags |= PMF_TIME_LAND;
		s.ps.pm_time = 250;
	}
	s.ps.groundEntityNum = trace.entityNum;
}


static void CG_CGazSetWaterLevel( void ) {
	vec3_t	point;
	int		cont, sample1, sample2;

	s.pm.waterlevel = 0;
	s.pm.watertype = 0;

	point[0] = s.ps.origin[0];
	point[1] = s.ps.origin[1];
	point[2] = s.ps.origin[2] + MINS_Z + 1;
	cont = trap_CM_PointContents( point, 0 );

	if ( cont & MASK_WATER ) {
		sample2 = s.ps.viewheight - MINS_Z;
		sample1 = sample2 / 2;
		s.pm.watertype = cont;
		s.pm.waterlevel = 1;
		point[2] = s.ps.origin[2] + MINS_Z + sample1;
		cont = trap_CM_PointContents( point, 0 );
		if ( cont & MASK_WATER ) {
			s.pm.waterlevel = 2;
			point[2] = s.ps.origin[2] + MINS_Z + sample2;
			cont = trap_CM_PointContents( point, 0 );
			if ( cont & MASK_WATER ) {
				s.pm.waterlevel = 3;
			}
		}
	}
}


static void CG_CGazCheckDuck( void ) {
	trace_t trace;

	if ( s.ps.powerups[PW_INVULNERABILITY] ) {
		if ( s.ps.pm_flags & PMF_INVULEXPAND ) {
			VectorSet( s.pm.mins, -42, -42, -42 );
			VectorSet( s.pm.maxs, 42, 42, 42 );
		} else {
			VectorSet( s.pm.mins, -15, -15, MINS_Z );
			VectorSet( s.pm.maxs, 15, 15, 16 );
		}
		s.ps.pm_flags |= PMF_DUCKED;
		s.ps.viewheight = CROUCH_VIEWHEIGHT;
		return;
	}
	s.ps.pm_flags &= ~PMF_INVULEXPAND;

	VectorSet( s.pm.mins, -15, -15, MINS_Z );
	s.pm.maxs[0] = 15;
	s.pm.maxs[1] = 15;

	if ( s.ps.pm_type == PM_DEAD ) {
		s.pm.maxs[2] = -8;
		s.ps.viewheight = DEAD_VIEWHEIGHT;
		return;
	}
	if ( s.pm.cmd.upmove < 0 ) {
		s.ps.pm_flags |= PMF_DUCKED;
	} else if ( s.ps.pm_flags & PMF_DUCKED ) {
		// try to stand up
		s.pm.maxs[2] = 32;
		trap_CM_BoxTrace( &trace, s.ps.origin, s.ps.origin, s.pm.mins, s.pm.maxs, 0, s.pm.tracemask );
		if ( !trace.allsolid ) {
			s.ps.pm_flags &= ~PMF_DUCKED;
		}
	}
	if ( s.ps.pm_flags & PMF_DUCKED ) {
		s.pm.maxs[2] = 16;
		s.ps.viewheight = CROUCH_VIEWHEIGHT;
	} else {
		s.pm.maxs[2] = 32;
		s.ps.viewheight = DEFAULT_VIEWHEIGHT;
	}
}


static void CG_CGazFriction( void ) {
	const float	speed = s.pml.walking ? CG_CGazLength2( s.ps.velocity ) : VectorLength( s.ps.velocity );
	float		drop = 0, newspeed;
	int			i;

	if ( speed < 1 ) {
		s.ps.velocity[0] = 0;
		s.ps.velocity[1] = 0;
		return;
	}
	if ( s.pm.waterlevel <= 1 && s.pml.walking && !( s.pml.groundTrace.surfaceFlags & SURF_SLICK )
		&& !( s.ps.pm_flags & PMF_TIME_KNOCKBACK ) ) {
		const float control = speed < CGAZ_STOPSPEED ? CGAZ_STOPSPEED : speed;
		drop += control * CGAZ_FRICTION * CGAZ_FRAMETIME;
	}
	if ( s.pm.waterlevel ) {
		drop += speed * CGAZ_WATERFRICTION * s.pm.waterlevel * CGAZ_FRAMETIME;
	}
	if ( s.ps.powerups[PW_FLIGHT] ) {
		drop += speed * CGAZ_FLIGHTFRICTION * CGAZ_FRAMETIME;
	}
	if ( s.ps.pm_type == PM_SPECTATOR ) {
		drop += speed * CGAZ_SPECTATORFRICTION * CGAZ_FRAMETIME;
	}
	newspeed = speed - drop;
	if ( newspeed < 0 ) {
		newspeed = 0;
	}
	newspeed /= speed;
	for ( i = 0; i < 3; i++ ) {
		s.ps.velocity[i] *= newspeed;
	}
}


static float CG_CGazDMin( const cgazState_t *st ) {
	const float num_squared = st->wishspeed * st->wishspeed - st->v_squared + st->vf_squared + st->g_squared;
	const float num = num_squared > 0 ? sqrtf( num_squared ) : 0;

	return num >= st->vf ? 0 : acosf( num / st->vf );
}


static float CG_CGazDOpt( const cgazState_t *st ) {
	const float num = st->wishspeed - st->a;

	return num >= st->vf ? 0 : acosf( num / st->vf );
}


static float CG_CGazDMaxCos( const cgazState_t *st, float d_opt ) {
	const float	diff = st->v_squared - st->g_squared;
	const float	num = ( diff > 0 ? sqrtf( diff ) : 0 ) - st->vf;
	float		d_max_cos;

	if ( num >= st->a ) {
		d_max_cos = 0;
	} else if ( -num >= st->a ) {
		d_max_cos = (float)M_PI;
	} else {
		d_max_cos = acosf( num / st->a );
	}
	if ( d_max_cos < d_opt ) {
		d_max_cos = d_opt;
	}
	return d_max_cos;
}


static float CG_CGazDMax( const cgazState_t *st, float d_max_cos ) {
	const float	num = st->v_squared - st->vf_squared - st->a_squared - st->g_squared;
	const float	den = 2 * st->a * st->vf;
	float		d_max;

	if ( num >= den ) {
		return 0;
	} else if ( -num >= den ) {
		return (float)M_PI;
	}
	d_max = acosf( num / den );
	if ( d_max < d_max_cos ) {
		d_max = d_max_cos;
	}
	return d_max;
}


static void CG_CGazUpdateD( float wishspeed, float accel, float slickGravity ) {
	cgazState_t st;

	st.g_squared = slickGravity * slickGravity;
	st.v_squared = CG_CGazLengthSquared2( s.pml.previous_velocity );
	st.vf_squared = CG_CGazLengthSquared2( s.ps.velocity );
	st.wishspeed = wishspeed;
	st.a = accel * st.wishspeed * CGAZ_FRAMETIME;
	st.a_squared = st.a * st.a;
	if ( !( s.trueness & CGAZ_GROUND ) || st.v_squared - st.vf_squared >= 2 * st.a * st.wishspeed - st.a_squared ) {
		st.v_squared = st.vf_squared;
	}
	st.v = sqrtf( st.v_squared );
	st.vf = sqrtf( st.vf_squared );

	s.d_min = CG_CGazDMin( &st );
	s.d_opt = CG_CGazDOpt( &st );
	s.d_max_cos = CG_CGazDMaxCos( &st, s.d_opt );
	s.d_max = CG_CGazDMax( &st, s.d_max_cos );
	s.d_vel = atan2f( s.ps.velocity[1], s.ps.velocity[0] );
}


static float CG_CGazWishspeed( void ) {
	const float scale = CG_CGazCmdScale( &s.pm.cmd, ( s.trueness & CGAZ_JUMPCROUCH ) ? qtrue : qfalse );
	int i;

	// project moves down to the flat plane
	s.pml.forward[2] = 0;
	s.pml.right[2] = 0;
	VectorNormalize( s.pml.forward );
	VectorNormalize( s.pml.right );
	for ( i = 0; i < 2; i++ ) {
		s.wishvel[i] = s.pm.cmd.forwardmove * s.pml.forward[i] + s.pm.cmd.rightmove * s.pml.right[i];
	}
	return scale * CG_CGazLength2( s.wishvel );
}


static void CG_CGazAirMove( void ) {
	float wishspeed;

	CG_CGazFriction();
	wishspeed = CG_CGazWishspeed();

	if ( ( s.trueness & CGAZ_CPM ) && cgs.df_promode == CGAZ_PROMODE ) {
		if ( s.pm.cmd.forwardmove == 0 && s.pm.cmd.rightmove != 0 ) {
			CG_CGazUpdateD( wishspeed > CGAZ_CPM_AIRWISHSPEED ? CGAZ_CPM_AIRWISHSPEED : wishspeed,
				CGAZ_CPM_AIRSTRAFEACCEL, 0 );
		} else {
			// air control with forwardmove only changes the direction
			CG_CGazUpdateD( wishspeed, CGAZ_AIRACCELERATE, 0 );
			if ( s.d_max > (float)M_PI / 2 ) {
				float		v_squared = CG_CGazLengthSquared2( s.pml.previous_velocity );
				const float	vf_squared = CG_CGazLengthSquared2( s.ps.velocity );
				const float	a = CGAZ_CPM_AIRSTOPACCELERATE * wishspeed * CGAZ_FRAMETIME;
				float		vf, num, den;

				if ( v_squared - vf_squared >= 2 * a * wishspeed - a * a ) {
					v_squared = vf_squared;
				}
				vf = sqrtf( vf_squared );
				num = v_squared - vf_squared - a * a;
				den = 2 * a * vf;
				if ( num >= den ) {
					s.d_max = 0;
				} else if ( -num >= den ) {
					s.d_max = (float)M_PI;
				} else {
					s.d_max = acosf( num / den );
				}
				if ( s.d_max < s.d_max_cos ) {
					s.d_max = s.d_max_cos;
				}
			}
		}
	} else {
		CG_CGazUpdateD( wishspeed, CGAZ_AIRACCELERATE, 0 );
	}
}


static qboolean CG_CGazWalkMove( void ) {
	const qboolean	cpm = cgs.df_promode == CGAZ_PROMODE;
	float			wishspeed;

	if ( s.pm.waterlevel > 2 && DotProduct( s.pml.forward, s.pml.groundTrace.plane.normal ) > 0 ) {
		return qfalse;	// swimming
	}
	if ( CG_CGazCheckJump() ) {
		if ( s.pm.waterlevel > 1 ) {
			return qfalse;
		}
		CG_CGazAirMove();
		return qtrue;
	}

	CG_CGazFriction();
	// only flat ground is right: the moves are not projected onto the ground plane (as in proxymod)
	wishspeed = CG_CGazWishspeed();

	if ( ( s.ps.pm_flags & PMF_DUCKED ) && wishspeed > s.ps.speed * CGAZ_DUCKSCALE ) {
		wishspeed = s.ps.speed * CGAZ_DUCKSCALE;
	}
	if ( s.pm.waterlevel ) {
		const float waterScale = 1.f - ( 1.f - CGAZ_SWIMSCALE ) * s.pm.waterlevel / 3.f;
		if ( wishspeed > s.ps.speed * waterScale ) {
			wishspeed = s.ps.speed * waterScale;
		}
	}
	if ( ( s.pml.groundTrace.surfaceFlags & SURF_SLICK ) || ( s.ps.pm_flags & PMF_TIME_KNOCKBACK ) ) {
		CG_CGazUpdateD( wishspeed, cpm ? CGAZ_CPM_SLICKACCELERATE : CGAZ_SLICKACCELERATE,
			s.ps.gravity * CGAZ_FRAMETIME );
	} else {
		CG_CGazUpdateD( wishspeed, cpm ? CGAZ_CPM_ACCELERATE : CGAZ_ACCELERATE, 0 );
	}
	return qtrue;
}


/*
==================
CG_CGazPmove

proxymod's PmoveSingle: the zones for the current frame; qfalse when there is nothing to draw
==================
*/
static qboolean CG_CGazPmove( void ) {
	// with no input, forward
	CG_CGazReadCmd( 127, 0 );

	if ( s.ps.powerups[PW_FLIGHT] || ( s.ps.pm_flags & ( PMF_GRAPPLE_PULL | PMF_TIME_WATERJUMP ) )
		|| s.pm.waterlevel > 1 ) {
		return qfalse;
	}
	if ( s.pml.walking ) {
		return CG_CGazWalkMove();
	}
	CG_CGazAirMove();
	return qtrue;
}


static void CG_CGazDrawZones( void ) {
	const float	yaw = atan2f( s.wishvel[1], s.wishvel[0] ) - s.d_vel;
	vec2_t		yh;
	vec4_t		noAccel, partialAccel, fullAccel, turnZone;

	CG_CGazParseVec( cgaz_yh.string, yh, 2 );
	CG_CGazParseColor( cgaz_rgbaNoAccel.string, noAccel );
	CG_CGazParseColor( cgaz_rgbaPartialAccel.string, partialAccel );
	CG_CGazParseColor( cgaz_rgbaFullAccel.string, fullAccel );
	CG_CGazParseColor( cgaz_rgbaTurnZone.string, turnZone );

	CG_CGazFillAngleYaw( -s.d_min, +s.d_min, yaw, yh[0], yh[1], noAccel );

	CG_CGazFillAngleYaw( +s.d_min, +s.d_opt, yaw, yh[0], yh[1], partialAccel );
	CG_CGazFillAngleYaw( -s.d_opt, -s.d_min, yaw, yh[0], yh[1], partialAccel );

	CG_CGazFillAngleYaw( +s.d_opt, +s.d_max_cos, yaw, yh[0], yh[1], fullAccel );
	CG_CGazFillAngleYaw( -s.d_max_cos, -s.d_opt, yaw, yh[0], yh[1], fullAccel );

	CG_CGazFillAngleYaw( +s.d_max_cos, +s.d_max, yaw, yh[0], yh[1], turnZone );
	CG_CGazFillAngleYaw( -s.d_max, -s.d_max_cos, yaw, yh[0], yh[1], turnZone );
}


/*
=============================================================================

SNAP ZONES (proxymod's cg_snap.c)

The view angles where the velocity a frame adds snaps (is rounded) to a bigger whole number, in short angles
(65536 to the turn), one quadrant worked out and drawn four times.

=============================================================================
*/

// mdd_snap bits
#define SNAP_NORMAL		1
#define SNAP_HL_ACTIVE	2
#define SNAP_45			4
#define SNAP_BLUERED	8
#define SNAP_HEIGHT		16

// mdd_snap_trueness bits
#define SNAP_JUMPCROUCH	1
#define SNAP_CPM		2
#define SNAP_GROUND		4

#define SNAP_MAX_ACCEL	50	// 2.56 * 15 (CPM) * 1.3 (haste)
#define SNAP_MAX_ZONES	( 2 * SNAP_MAX_ACCEL + 1 )

#define SNAP_RAD2SHORT( a )	( ( a ) * ( 32768.f / (float)M_PI ) )
#define SNAP_SHORT2RAD( a )	( ( a ) * ( (float)M_PI / 32768.f ) )

typedef struct {
	float			a;
	int				maxAccel;		// round( a ), at most SNAP_MAX_ACCEL
	unsigned short	zones[SNAP_MAX_ZONES];
	float			absAccel[SNAP_MAX_ZONES];
	float			minAbsAccel;
	float			maxAbsAccel;
	vec2_t			yh;
	vec4_t			rgba[6];
} snap_t;

static snap_t sn;


static unsigned short CG_SnapZoneAngle( int i ) {
	float c = ( i + 0.5f ) / sn.a;

	if ( c > 1.0f ) {
		c = 1.0f;
	}
	return (unsigned short)SNAP_RAD2SHORT( acosf( c ) );
}


static void CG_SnapAccelAt( int k, int xAccel, int yAccel ) {
	const float abs = sqrtf( (float)( xAccel * xAccel + yAccel * yAccel ) );

	if ( abs < sn.minAbsAccel ) {
		sn.minAbsAccel = abs;
	}
	if ( abs > sn.maxAbsAccel ) {
		sn.maxAbsAccel = abs;
	}
	sn.absAccel[k] = abs;
	sn.absAccel[2 * sn.maxAccel - k] = abs;
}


/*
==================
CG_SnapUpdateState

proxymod's update_snap_state: the zone borders below 45 degrees from asin (increasing) and acos (decreasing),
merged, then mirrored to the upper half of the quadrant
==================
*/
static void CG_SnapUpdateState( void ) {
	const int	xnyAccel = (int)( sn.a / sqrtf( 2.f ) + .5f );	// the x and y accel at 45 degrees
	int			i, j, k, bi, ei, bj, ej, xAccel, yAccel;

	sn.maxAccel = (int)( sn.a + .5f );
	if ( sn.maxAccel > SNAP_MAX_ACCEL ) {
		sn.maxAccel = SNAP_MAX_ACCEL;
	}
	if ( sn.maxAccel < 1 ) {
		sn.maxAccel = 0;
		return;
	}

	for ( i = 0; i <= xnyAccel - 1; i++ ) {
		sn.zones[sn.maxAccel + i] = 16383 - CG_SnapZoneAngle( i );
	}
	for ( i = xnyAccel; i <= sn.maxAccel - 1; i++ ) {
		sn.zones[sn.maxAccel + ( sn.maxAccel - 1 ) - ( i - xnyAccel )] = CG_SnapZoneAngle( i );
	}

	bi = sn.maxAccel;
	ei = sn.maxAccel + xnyAccel;
	bj = sn.maxAccel + xnyAccel;
	ej = sn.maxAccel + sn.maxAccel;
	i = bi;
	j = bj;
	k = 0;
	xAccel = sn.maxAccel - ( j - bj );
	yAccel = i - bi;
	sn.minAbsAccel = (float)( 2 * sn.maxAccel );
	sn.maxAbsAccel = 0;
	while ( i < ei && j < ej ) {
		CG_SnapAccelAt( k, xAccel, yAccel );
		if ( sn.zones[i] < sn.zones[j] ) {
			sn.zones[k++] = sn.zones[i++];
			yAccel = i - bi;
		} else {
			sn.zones[k++] = sn.zones[j++];
			xAccel = sn.maxAccel - ( j - bj );
		}
	}
	while ( i < ei ) {
		CG_SnapAccelAt( k, xAccel, yAccel );
		sn.zones[k++] = sn.zones[i++];
		yAccel = i - bi;
	}
	while ( j < ej ) {
		CG_SnapAccelAt( k, xAccel, yAccel );
		sn.zones[k++] = sn.zones[j++];
		xAccel = sn.maxAccel - ( j - bj );
	}
	// the zone at 45 degrees
	CG_SnapAccelAt( k, xnyAccel, xnyAccel );

	for ( i = 0; i < sn.maxAccel; i++ ) {
		sn.zones[sn.maxAccel + i] = 16383 - sn.zones[sn.maxAccel - 1 - i];
	}
	sn.zones[2 * sn.maxAccel] = sn.zones[0] + 16384;
}


static void CG_SnapAccelerate( float wishspeed, float accel ) {
	float a = accel * ( snap_scale.value * wishspeed ) * CGAZ_FRAMETIME;

	if ( !( a > 0 ) ) {	// also NaN
		a = 0;
	} else if ( a > SNAP_MAX_ACCEL ) {
		a = SNAP_MAX_ACCEL;
	}
	if ( a != sn.a ) {
		sn.a = a;
		CG_SnapUpdateState();
	}
}


static void CG_SnapUpdateWishvel( void ) {
	int i;

	for ( i = 0; i < 2; i++ ) {
		s.wishvel[i] = s.pm.cmd.forwardmove * s.pml.forward[i] + s.pm.cmd.rightmove * s.pml.right[i];
	}
}


static void CG_SnapAirMove( void ) {
	const float	scale = CG_CGazCmdScale( &s.pm.cmd, ( s.snapTrueness & SNAP_JUMPCROUCH ) ? qtrue : qfalse );
	float		wishspeed;

	s.pml.forward[2] = 0;
	s.pml.right[2] = 0;
	VectorNormalize( s.pml.forward );
	VectorNormalize( s.pml.right );
	CG_SnapUpdateWishvel();
	wishspeed = scale * CG_CGazLength2( s.wishvel );

	if ( cgs.df_promode == CGAZ_PROMODE ) {
		if ( s.snapTrueness & SNAP_CPM ) {
			if ( !s.pm.cmd.forwardmove && s.pm.cmd.rightmove ) {
				CG_SnapAccelerate( wishspeed > CGAZ_CPM_AIRWISHSPEED ? CGAZ_CPM_AIRWISHSPEED : wishspeed,
					CGAZ_CPM_AIRSTRAFEACCEL );
			} else {
				CG_SnapAccelerate( wishspeed, CGAZ_AIRACCELERATE );
			}
		} else {
			// the full-beat zones are only symmetric with a level roll: always show the zones for two keys
			if ( ANGLE2SHORT( s.ps.viewangles[ROLL] ) % 32768 == 0 ) {
				if ( s.pm.cmd.forwardmove ) {
					s.pm.cmd.rightmove = s.pm.cmd.forwardmove;
				} else {
					s.pm.cmd.forwardmove = s.pm.cmd.rightmove;
				}
				CG_SnapUpdateWishvel();	// only places the HUD now
			}
			CG_SnapAccelerate( wishspeed, CGAZ_AIRACCELERATE );
		}
	} else {
		CG_SnapAccelerate( wishspeed, CGAZ_AIRACCELERATE );
	}
}


static qboolean CG_SnapWalkMove( void ) {
	const qboolean	cpm = cgs.df_promode == CGAZ_PROMODE;
	float			scale, wishspeed;

	if ( s.pm.waterlevel > 2 && DotProduct( s.pml.forward, s.pml.groundTrace.plane.normal ) > 0 ) {
		return qfalse;
	}
	if ( CG_CGazCheckJump() ) {
		if ( s.pm.waterlevel > 1 ) {
			return qfalse;
		}
		CG_SnapAirMove();
		return qtrue;
	}

	scale = CG_CGazCmdScale( &s.pm.cmd, ( s.snapTrueness & SNAP_JUMPCROUCH ) ? qtrue : qfalse );
	s.pml.forward[2] = 0;
	s.pml.right[2] = 0;
	VectorNormalize( s.pml.forward );
	VectorNormalize( s.pml.right );
	CG_SnapUpdateWishvel();
	wishspeed = scale * CG_CGazLength2( s.wishvel );

	if ( ( s.ps.pm_flags & PMF_DUCKED ) && wishspeed > s.ps.speed * CGAZ_DUCKSCALE ) {
		wishspeed = s.ps.speed * CGAZ_DUCKSCALE;
	}
	if ( s.pm.waterlevel ) {
		const float waterScale = 1.f - ( 1.f - CGAZ_SWIMSCALE ) * s.pm.waterlevel / 3.f;
		if ( wishspeed > s.ps.speed * waterScale ) {
			wishspeed = s.ps.speed * waterScale;
		}
	}
	if ( s.snapTrueness & SNAP_GROUND ) {
		if ( ( s.pml.groundTrace.surfaceFlags & SURF_SLICK ) || ( s.ps.pm_flags & PMF_TIME_KNOCKBACK ) ) {
			CG_SnapAccelerate( wishspeed, cpm ? CGAZ_CPM_SLICKACCELERATE : CGAZ_SLICKACCELERATE );
		} else {
			CG_SnapAccelerate( wishspeed, cpm ? CGAZ_CPM_ACCELERATE : CGAZ_ACCELERATE );
		}
	} else {
		CG_SnapAccelerate( wishspeed, CGAZ_AIRACCELERATE );
	}
	return qtrue;
}


static void CG_SnapZoneDraw( int start, int end, int yaw, float y, float h, const float *color, int alt,
	qboolean highlight ) {
	if ( highlight && ( ( yaw - start ) & 65535 ) <= ( ( end - start ) & 65535 ) ) {
		color = sn.rgba[2 + alt];
	}
	CG_CGazFillAngleYaw( SNAP_SHORT2RAD( start ), SNAP_SHORT2RAD( end ), SNAP_SHORT2RAD( yaw ), y, h, color );
}


static void CG_SnapDraw( int yaw ) {
	const float	diffAbsAccel = sn.maxAbsAccel - sn.minAbsAccel;
	const int	n = 2 * sn.maxAccel;
	int			i, j, alt;

	CG_CGazParseVec( snap_yh.string, sn.yh, 2 );
	for ( i = 0; i < 6; i++ ) {
		CG_CGazParseColor( snap_rgba[i].string, sn.rgba[i] );
	}

	if ( s.snapFlags & SNAP_BLUERED ) {	// blue to red, least to most acceleration
		for ( i = 0; i < n; i++ ) {
			const float	gain = diffAbsAccel > 0 ? ( sn.absAccel[i + 1] - sn.minAbsAccel ) / diffAbsAccel : 0;
			vec4_t		color;

			color[0] = gain;
			color[1] = 0;
			color[2] = 1.f - gain;
			color[3] = sn.rgba[0][3];
			for ( j = 0; j < 65536; j += 16384 ) {
				CG_SnapZoneDraw( sn.zones[i] + 1 + j, sn.zones[i + 1] + j, yaw, sn.yh[0], sn.yh[1], color, 0,
					( s.snapFlags & SNAP_HL_ACTIVE ) ? qtrue : qfalse );
			}
		}
	}
	if ( s.snapFlags & SNAP_45 ) {	// shifted by 45 degrees
		for ( i = 0, alt = 0; i < n; i++, alt ^= 1 ) {
			for ( j = 0; j < 65536; j += 16384 ) {
				CG_SnapZoneDraw( sn.zones[i] + 1 + j, sn.zones[i + 1] + j, yaw + 8192, sn.yh[0], sn.yh[1],
					sn.rgba[4 + alt], alt, qfalse );
			}
		}
	}
	if ( s.snapFlags & SNAP_NORMAL ) {
		for ( i = 0, alt = 0; i < n; i++, alt ^= 1 ) {
			for ( j = 0; j < 65536; j += 16384 ) {
				CG_SnapZoneDraw( sn.zones[i] + 1 + j, sn.zones[i + 1] + j, yaw, sn.yh[0], sn.yh[1], sn.rgba[alt],
					alt, ( s.snapFlags & SNAP_HL_ACTIVE ) ? qtrue : qfalse );
			}
		}
	}
	if ( s.snapFlags & SNAP_HEIGHT ) {	// the height by acceleration, after breadsticks'
		for ( i = 0; i < n; i++ ) {
			float gain = diffAbsAccel > 0 ? ( sn.absAccel[i + 1] - sn.minAbsAccel ) / diffAbsAccel : 0;

			gain = gain * .8f + .2f;
			for ( j = 0; j < 65536; j += 16384 ) {
				CG_SnapZoneDraw( sn.zones[i] + 1 + j, sn.zones[i + 1] + j, yaw, sn.yh[0] + sn.yh[1] * ( 1.f - gain ),
					sn.yh[1] * gain, sn.rgba[0], 0, ( s.snapFlags & SNAP_HL_ACTIVE ) ? qtrue : qfalse );
			}
		}
	}
}


/*
==================
CG_SnapPmove

proxymod's PmoveSingle for the snap HUD: with no input, forward and right
==================
*/
static void CG_SnapPmove( void ) {
	CG_CGazReadCmd( 127, 127 );

	if ( s.ps.powerups[PW_FLIGHT] || ( s.ps.pm_flags & ( PMF_GRAPPLE_PULL | PMF_TIME_WATERJUMP ) )
		|| s.pm.waterlevel > 1 ) {
		return;
	}
	if ( s.pml.walking ) {
		if ( !CG_SnapWalkMove() ) {
			return;
		}
	} else {
		CG_SnapAirMove();
	}
	if ( sn.maxAccel < 1 ) {
		return;
	}
	CG_SnapDraw( (int)lroundf( SNAP_RAD2SHORT( atan2f( s.wishvel[1], s.wishvel[0] ) ) ) & 65535 );
}


/*
==================
CG_CGazPrepare

A copy of the predicted state to re-run pmove on; qfalse when nothing is to be drawn for it
==================
*/
static qboolean CG_CGazPrepare( float minSpeed ) {
	s.ps = cg.predictedPlayerState;
	if ( s.ps.pm_type != PM_NORMAL && s.ps.pm_type != PM_DEAD ) {
		return qfalse;
	}
	// the state comes from the server: nothing is drawn from a velocity or view that is not a number
	if ( !isfinite( s.ps.velocity[0] ) || !isfinite( s.ps.velocity[1] ) || !isfinite( s.ps.velocity[2] )
		|| !isfinite( s.ps.viewangles[0] ) || !isfinite( s.ps.viewangles[1] ) || !isfinite( s.ps.viewangles[2] ) ) {
		return qfalse;
	}
	memset( &s.pm, 0, sizeof( s.pm ) );
	s.pm.ps = &s.ps;
	s.pm.tracemask = s.ps.pm_type == PM_DEAD ? MASK_PLAYERSOLID & ~CONTENTS_BODY : MASK_PLAYERSOLID;

	if ( !( minSpeed == minSpeed ) || minSpeed < 0 ) {
		minSpeed = 0;
	} else if ( minSpeed > CGAZ_MAX_VALUE ) {
		minSpeed = CGAZ_MAX_VALUE;
	}
	return CG_CGazLengthSquared2( s.ps.velocity ) >= minSpeed * minSpeed ? qtrue : qfalse;
}


/*
==================
CG_CGazReadCmd

The player's own input; a followed player or a demo has none here (DeFRaG sends it in stats[13], gpl-defrag
does not), so it is defaultForward and defaultRight, as with no input
==================
*/
static void CG_CGazReadCmd( int defaultForward, int defaultRight ) {
	memset( &s.pm.cmd, 0, sizeof( s.pm.cmd ) );
	if ( !cg.demoPlayback && !( s.ps.pm_flags & PMF_FOLLOW ) ) {
		trap_GetUserCmd( trap_GetCurrentCmdNumber(), &s.pm.cmd );
	}

	memset( &s.pml, 0, sizeof( s.pml ) );
	VectorCopy( s.ps.velocity, s.pml.previous_velocity );
	AngleVectors( s.ps.viewangles, s.pml.forward, s.pml.right, s.pml.up );

	if ( s.pm.cmd.upmove < 10 ) {
		s.ps.pm_flags &= ~PMF_JUMP_HELD;
	}
	if ( s.ps.pm_type >= PM_DEAD ) {
		s.pm.cmd.forwardmove = 0;
		s.pm.cmd.rightmove = 0;
		s.pm.cmd.upmove = 0;
	}
	if ( !s.pm.cmd.forwardmove && !s.pm.cmd.rightmove ) {
		s.pm.cmd.forwardmove = defaultForward;
		s.pm.cmd.rightmove = defaultRight;
	}

	CG_CGazCheckDuck();
	CG_CGazSetWaterLevel();
	CG_CGazGroundTrace();
}


/*
==================
CG_DrawCGaz

Called from CG_Draw2D, under the rest of the HUD: the strafe zones, then the snap zones (proxymod's order)
==================
*/
void CG_DrawCGaz( void ) {
	CG_CGazUpdateCvars();

	if ( ( s.flags & 1 ) && CG_CGazPrepare( cgaz_min_speed.value ) && CG_CGazPmove() ) {
		CG_CGazDrawZones();
	}
	if ( s.snapFlags && CG_CGazPrepare( snap_min_speed.value ) ) {
		CG_SnapPmove();
	}
}
