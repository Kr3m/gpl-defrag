/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of gpl-defrag. It is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.
===========================================================================
*/
//
// bg_demo.h -- the numbers of other games' demos, where they differ from
// Quake 3's. Read by cgame (cg_demo.c) and by the menus' demo scan, which have
// game headers of their own: nothing here needs either.
//
#ifndef BG_DEMO_H
#define BG_DEMO_H

// CS_GAME_VERSION (20) of the mods that number things their own way
#define DEMO_VERSION_CPMA		"cpma-"
#define DEMO_VERSION_QPUB		"notq3l-"	// NOTQ3L, the QPub engine

#define QL_DEMO_PROTOCOL_NUM	91		// "protocol" in a Quake Live server info

// Quake Live's configstrings (protocol 91); 0-11 are Quake 3's
#define QL_CS_GAME_VERSION		12
#define QL_CS_LEVEL_START_TIME	13
#define QL_CS_INTERMISSION		14
#define QL_CS_ITEMS				15
#define QL_CS_MODELS			17
#define QL_CS_SOUNDS			273
#define QL_CS_PLAYERS			529
#define QL_CS_LOCATIONS			593
#define QL_CS_FLAGSTATUS		658
#define QL_CS_ROUND_TIME		662
#define QL_CS_SHADERSTATE		665

// CPMA keeps the match in info strings of its own
#define CPMA_CS_GAMESTATE		672		// t gametype, tw warmup, ts start, td paused, tl, sl limits
#define CPMA_CS_SCORES			710		// sr red, sb blue

// a scoreboard command: where its fields are, argument 0 is the command. Offsets are from the player's client number
typedef struct {
	const char	*name;
	int			count, teamScores, base, stride;	// teamScores: red, then blue; 0 none
	int			team, score, ping, time, accuracy;	// 0 none
	int			impressive, excellent, gauntlet, defend, assist, captures;
} demoScores_t;

static const demoScores_t qlScores[] = {
	{ "scores_ffa",		1,	2,	4,	18,	0, 1, 2, 3, 4,	5, 6, 7, 8, 9, 11 },
	{ "scores_duel",	1,	0,	2,	91,	0, 1, 2, 3, 6,	9, 10, 11, 0, 0, 0 },
	{ "scores_tdm",		29,	30,	32,	15,	1, 2, 3, 4, 7,	9, 10, 11, 0, 0, 0 },
	{ "scores_ctf",		35,	36,	38,	17,	1, 2, 3, 4, 7,	9, 10, 11, 12, 13, 14 },
	{ "scores_ca",		1,	2,	4,	16,	1, 2, 3, 4, 7,	11, 12, 13, 0, 0, 0 },
	{ "scores_ft",		29,	30,	32,	17,	1, 2, 3, 4, 7,	9, 10, 11, 0, 12 /* thaws */, 0 },
	{ "scores_rr",		1,	2,	4,	18,	0, 1, 3, 4, 7,	10, 11, 12, 13, 14, 0 }
};

static const demoScores_t cpmaScores = { "xscores", 1, 0, 2, 7, 0, 1, 0, 3, 0, 0, 0, 0, 0, 0, 0 };

#endif
