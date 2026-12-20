/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
// sv_bot.c

#include "server.h"

// gpl-defrag has no bots (Kr3m, 2026-12-20): the botlib is gone. DeFRaG's cvarlist still has the bot cvars, so they
// stay registered with DeFRaG's defaults and flags, doing nothing, and DeFRaG configs that set them still load.
void SV_BotInitCvars( void ) {
	Cvar_Get( "bot_enable", "0", CVAR_LATCH );
	Cvar_Get( "bot_developer", "0", CVAR_CHEAT );
	Cvar_Get( "bot_debug", "0", CVAR_CHEAT );
	Cvar_Get( "bot_maxdebugpolys", "2", 0 );
	Cvar_Get( "bot_groundonly", "1", 0 );
	Cvar_Get( "bot_reachability", "0", 0 );
	Cvar_Get( "bot_visualizejumppads", "0", CVAR_CHEAT );
	Cvar_Get( "bot_forceclustering", "0", 0 );
	Cvar_Get( "bot_forcereachability", "0", 0 );
	Cvar_Get( "bot_forcewrite", "0", 0 );
	Cvar_Get( "bot_aasoptimize", "0", 0 );
	Cvar_Get( "bot_saveroutingcache", "0", 0 );
	Cvar_Get( "bot_thinktime", "100", 0 );
	Cvar_Get( "bot_reloadcharacters", "0", 0 );
	Cvar_Get( "bot_testichat", "0", 0 );
	Cvar_Get( "bot_testrchat", "0", 0 );
	Cvar_Get( "bot_testsolid", "0", CVAR_CHEAT );
	Cvar_Get( "bot_testclusters", "0", CVAR_CHEAT );
	Cvar_Get( "bot_fastchat", "0", 0 );
	Cvar_Get( "bot_nochat", "0", 0 );
	Cvar_Get( "bot_pause", "0", CVAR_CHEAT );
	Cvar_Get( "bot_report", "0", CVAR_CHEAT );
	Cvar_Get( "bot_grapple", "0", 0 );
	Cvar_Get( "bot_rocketjump", "1", 0 );
	Cvar_Get( "bot_challenge", "0", 0 );
	Cvar_Get( "bot_minplayers", "0", 0 );
	Cvar_Get( "bot_interbreedchar", "", CVAR_CHEAT );
	Cvar_Get( "bot_interbreedbots", "10", CVAR_CHEAT );
	Cvar_Get( "bot_interbreedcycle", "20", CVAR_CHEAT );
	Cvar_Get( "bot_interbreedwrite", "", CVAR_CHEAT );
}
