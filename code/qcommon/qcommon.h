/*
===========================================================================
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of gpl-defrag. gpl-defrag is free software; you can redistribute it and/or modify it under the terms
of the GNU General Public License as published by the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
===========================================================================
*/
// What NOTQ3L's SuperHUD takes from its shared qcommon.h: the module's zone memory (cg_zone.c), on gpl-defrag's
// q_shared.h.
#ifndef QCOMMON_H
#define QCOMMON_H

#include "../game/q_shared.h"

typedef struct zone_stats_s {
	int zoneSegments;
	int zoneBlocks;
	int zoneBytes;
	int botlibBytes;
	int rendererBytes;
	int freeBytes;
	int freeBlocks;
	int freeSmallest;
	int freeLargest;
} zone_stats_t;

typedef enum {
	TAG_FREE,
	TAG_GENERAL,
	TAG_PACK,
	TAG_SEARCH_PATH,
	TAG_SEARCH_PACK,
	TAG_SEARCH_DIR,
	TAG_BOTLIB,
	TAG_RENDERER,
	TAG_CLIENTS,
	TAG_SMALL,
	TAG_STATIC,
	TAG_COUNT
} memtag_t;

#ifndef PAD
#define PAD(base, alignment)	(((base)+(alignment)-1) & ~((alignment)-1))
#endif

#define MAINZONE_STATIC_SIZE (4 *1024 * 1024)

void Com_InitZoneMemory( void );
void *Z_Malloc( int size );
void Z_Free( const void *ptr );
int Z_AvailableMemory( void );
void Z_Stats( zone_stats_t *stats );
char *Z_StrDup( const char *str );

#endif
