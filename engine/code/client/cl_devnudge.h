/*
NOTQ3L: a time nudge set by a development server (sv_devNudge 1) with the "devnudge" server command.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.

It is never a cvar, so no config, console or bind can set it, and it ends with the connection, with
"devnudge off" and when the server's systeminfo stops allowing it.
*/

#ifndef CL_DEVNUDGE_H
#define CL_DEVNUDGE_H

#define DEVNUDGE_MIN	-100
#define DEVNUDGE_MAX	30

#define PLAYER_NUDGE_MIN	0
#define PLAYER_NUDGE_MAX	30

typedef struct {
	qboolean	active;
	int			value;
} devNudge_t;

typedef enum {
	DEVNUDGE_IGNORED,		// the server does not allow it
	DEVNUDGE_BADVALUE,
	DEVNUDGE_SET,
	DEVNUDGE_CLEARED,
	DEVNUDGE_UNCHANGED
} devNudgeResult_t;

static qboolean CL_DevNudgeParse( const char *s, int *out ) {
	int i, v = 0, neg = 0;

	if ( *s == '-' ) {
		neg = 1;
		s++;
	}
	if ( !*s ) {
		return qfalse;
	}
	for ( i = 0; s[i]; i++ ) {
		if ( s[i] < '0' || s[i] > '9' || i >= 4 ) {
			return qfalse;
		}
		v = v * 10 + ( s[i] - '0' );
	}
	*out = neg ? -v : v;
	return qtrue;
}

// "devnudge <value>" or "devnudge off"; 0 also ends it
static devNudgeResult_t CL_DevNudgeCommand( devNudge_t *dn, qboolean allowed, const char *arg ) {
	int v;

	if ( !allowed ) {
		return DEVNUDGE_IGNORED;
	}
	if ( !Q_stricmp( arg, "off" ) || !Q_stricmp( arg, "0" ) ) {
		if ( !dn->active ) {
			return DEVNUDGE_UNCHANGED;
		}
		dn->active = qfalse;
		dn->value = 0;
		return DEVNUDGE_CLEARED;
	}
	if ( !CL_DevNudgeParse( arg, &v ) || v < DEVNUDGE_MIN || v > DEVNUDGE_MAX ) {
		return DEVNUDGE_BADVALUE;
	}
	dn->active = qtrue;
	dn->value = v;
	return DEVNUDGE_SET;
}

// systeminfo changed: returns qtrue when that ended an override
static qboolean CL_DevNudgeAllowed( devNudge_t *dn, qboolean allowed ) {
	if ( allowed || !dn->active ) {
		return qfalse;
	}
	dn->active = qfalse;
	dn->value = 0;
	return qtrue;
}

static int CL_DevNudgeValue( const devNudge_t *dn, int playerNudge ) {
	if ( dn->active ) {
		return dn->value;
	}
	if ( playerNudge < PLAYER_NUDGE_MIN ) {
		return PLAYER_NUDGE_MIN;
	}
	if ( playerNudge > PLAYER_NUDGE_MAX ) {
		return PLAYER_NUDGE_MAX;
	}
	return playerNudge;
}

#endif
