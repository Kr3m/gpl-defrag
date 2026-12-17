/*
===========================================================================
NOTQ3L: the shot hitbox.
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L, built on Quake3e.

NOTQ3L is free software; you can redistribute it and/or modify it under the terms of the GNU General
Public License as published by the Free Software Foundation; either version 2 of the License, or (at
your option) any later version.
===========================================================================
*/
#include "cm_local.h"

// Quake Live's weapon hitbox. r is the smaller of the box's half width and half height; the body
// is a vertical cylinder of 1.1 r with flat ends from the box bottom to its top, the head a sphere
// of 0.7 r centred on the middle of the box top. A shot whose bounds miss the box grown by one unit
// misses, whatever the shape (Quake Live keeps id's capsule cull). Shots and point missiles use
// this; movement meets players as id's capsule (SVF_CAPSULE), as in Quake Live.
// code/gamecode/shared/hitbox.h is the reference tests/hitbox checks this file against.

#define HIT_BODY_SCALE	1.1f
#define HIT_HEAD_SCALE	0.7f
#define HIT_CULL_EPSILON	1.0f

static float CM_HitSphere( const float *p, const float *d, float maxT, const float *c, float r ) {
	float ox = p[0] - c[0], oy = p[1] - c[1], oz = p[2] - c[2];
	float a = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
	float b = ox * d[0] + oy * d[1] + oz * d[2];
	float cc = ox * ox + oy * oy + oz * oz - r * r;
	float disc, t;

	if ( cc <= 0.0f ) {
		return 0.0f;
	}
	disc = b * b - a * cc;
	if ( disc < 0.0f || a <= 0.0f ) {
		return -1.0f;
	}
	t = ( -b - sqrtf( disc ) ) / a;
	return ( t >= 0.0f && t <= maxT ) ? t : -1.0f;
}

// side: 0 start inside, 1 the round side, 2 a cap
static float CM_HitCylinder( const float *p, const float *d, float maxT, const float *axis,
		float z0, float z1, float r, int *side ) {
	float ox = p[0] - axis[0], oy = p[1] - axis[1];
	float a = d[0] * d[0] + d[1] * d[1];
	float b = ox * d[0] + oy * d[1];
	float c = ox * ox + oy * oy - r * r;
	float tIn = 0.0f, tOut = maxT;

	*side = 0;
	if ( a > 1e-12f ) {
		float disc = b * b - a * c, sq, t0, t1;
		if ( disc < 0.0f ) {
			return -1.0f;
		}
		sq = sqrtf( disc );
		t0 = ( -b - sq ) / a;
		t1 = ( -b + sq ) / a;
		if ( t0 > tIn ) {
			tIn = t0;
			*side = 1;
		}
		if ( t1 < tOut ) tOut = t1;
	} else if ( c > 0.0f ) {
		return -1.0f;
	}
	if ( d[2] > 1e-12f || d[2] < -1e-12f ) {
		float t0 = ( z0 - p[2] ) / d[2], t1 = ( z1 - p[2] ) / d[2];
		if ( t0 > t1 ) {
			float tt = t0;
			t0 = t1;
			t1 = tt;
		}
		if ( t0 > tIn ) {
			tIn = t0;
			*side = 2;
		}
		if ( t1 < tOut ) tOut = t1;
	} else if ( p[2] < z0 || p[2] > z1 ) {
		return -1.0f;
	}
	return tIn <= tOut ? tIn : -1.0f;
}

/*
==================
CM_HitShapeTrace

A ray from start to end against the hitbox of the box mins..maxs at origin. When it is hit nearer
than results->fraction, the results are rewritten (fraction, endpos, plane, contents, surfaceFlags;
not entityNum) and HITSHAPE_BODY or HITSHAPE_HEAD returned. A start inside the shape is a hit at 0.
==================
*/
int CM_HitShapeTrace( trace_t *results, const vec3_t start, const vec3_t end,
		const vec3_t origin, const vec3_t mins, const vec3_t maxs ) {
	vec3_t	dir, axis, head, hit;
	float	halfW, halfH, base, z0, z1, tb, th, t;
	int		side, part, i;

	for ( i = 0; i < 3; i++ ) {
		float lo = start[i] < end[i] ? start[i] : end[i];
		float hi = start[i] < end[i] ? end[i] : start[i];
		if ( lo - origin[i] > maxs[i] + HIT_CULL_EPSILON || hi - origin[i] < mins[i] - HIT_CULL_EPSILON ) {
			return HITSHAPE_NONE;
		}
	}

	halfW = ( maxs[0] - mins[0] ) * 0.5f;
	halfH = ( maxs[2] - mins[2] ) * 0.5f;
	base = halfW < halfH ? halfW : halfH;
	if ( base <= 0.0f ) {
		return HITSHAPE_NONE;
	}
	axis[0] = origin[0] + ( mins[0] + maxs[0] ) * 0.5f;
	axis[1] = origin[1] + ( mins[1] + maxs[1] ) * 0.5f;
	axis[2] = 0.0f;
	z0 = origin[2] + mins[2];
	z1 = origin[2] + maxs[2];
	VectorSet( head, axis[0], axis[1], z1 );
	VectorSubtract( end, start, dir );

	tb = CM_HitCylinder( start, dir, 1.0f, axis, z0, z1, base * HIT_BODY_SCALE, &side );
	th = CM_HitSphere( start, dir, 1.0f, head, base * HIT_HEAD_SCALE );
	if ( tb < 0.0f && th < 0.0f ) {
		return HITSHAPE_NONE;
	}
	if ( tb < 0.0f || ( th >= 0.0f && th < tb ) ) {
		t = th;
		part = HITSHAPE_HEAD;
	} else {
		t = tb;
		part = HITSHAPE_BODY;
	}
	if ( t >= results->fraction ) {
		return HITSHAPE_NONE;
	}

	VectorMA( start, t, dir, hit );
	if ( t <= 0.0f ) {
		VectorNegate( dir, results->plane.normal );
	} else if ( part == HITSHAPE_HEAD ) {
		VectorSubtract( hit, head, results->plane.normal );
	} else if ( side == 2 ) {
		VectorSet( results->plane.normal, 0.0f, 0.0f, dir[2] > 0.0f ? -1.0f : 1.0f );
	} else {
		VectorSet( results->plane.normal, hit[0] - axis[0], hit[1] - axis[1], 0.0f );
	}
	if ( VectorNormalize( results->plane.normal ) == 0.0f ) {
		VectorSet( results->plane.normal, 0.0f, 0.0f, 1.0f );
	}
	results->fraction = t;
	VectorCopy( hit, results->endpos );
	results->plane.dist = DotProduct( hit, results->plane.normal );
	results->plane.type = PlaneTypeForNormal( results->plane.normal );
	SetPlaneSignbits( &results->plane );
	results->contents = CONTENTS_BODY;
	results->surfaceFlags = part == HITSHAPE_HEAD ? SURF_HITSHAPE_HEAD : 0;
	return part;
}
