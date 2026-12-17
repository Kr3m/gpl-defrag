/*
===========================================================================
NOTQ3L: Quake Live in-map advertisements (BSP v47 lump 17).
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later. From LG Trainer (q3lgbot b0ebdbba).

Each record names a world submodel ("*N", the map's `advertisement` brush)
whose faces use the `textures/ad_content/...` shaders. Quake Live's game module
frees `advertisement` entities, so the ad brushes are never solid and never
sent as entities; Quake Live's renderer draws them with the world instead.
The renderers do the same: R_QL_ParseAdvertisements lists the submodels,
or, for maps without the lump (Quake Live maps converted to v46),
R_QL_AdModelsFromEntities takes them from the `advertisement` entities;
tr_world.c adds their surfaces in R_AddWorldSurfaces, and a missing ad shader
or image is replaced by a dark blank panel (R_QL_AdShaderMissing).
No ad content is ever fetched: cellId is ignored (claude-notes/ql-compat.md).

Included once by each renderer's tr_bsp.c, after tr_local.h.
===========================================================================
*/
#ifndef TR_QL_ADS_H
#define TR_QL_ADS_H

/*
=================
R_QL_SubmodelIndex

"*N" with 1 <= N < numBModels -> N, anything else -> 0.
=================
*/
static int R_QL_SubmodelIndex( const char *model, int numBModels ) {
	int n, digits;

	if ( *model++ != '*' ) {
		return 0;
	}
	for ( n = 0, digits = 0; *model >= '0' && *model <= '9'; model++ ) {
		if ( ++digits > 5 ) {
			return 0;
		}
		n = n * 10 + ( *model - '0' );
	}
	if ( !digits || *model || n >= numBModels ) {
		return 0;
	}
	return n;
}


/*
=================
R_QL_AddAdModel

Appends a submodel index once; qfalse when out is full.
=================
*/
static qboolean R_QL_AddAdModel( int model, int *out, int *num, int max ) {
	int k;

	for ( k = 0; k < *num; k++ ) {
		if ( out[k] == model ) {
			return qtrue;
		}
	}
	if ( *num >= max ) {
		return qfalse;
	}
	out[(*num)++] = model;
	return qtrue;
}


/*
=================
R_QL_ParseAdvertisements

Reads the advertisement lump of a v47 BSP held in fileData (fileSize bytes;
the 17-lump header may already be byte-swapped, lump 17 is not).
numBModels is the size of the map's submodel lump. Writes up to `max`
(at most MAX_MAP_ADVERTISEMENTS) distinct submodel indexes
(1 .. numBModels-1) to out and returns how many.
Bad records are skipped with one warning; a v46 map returns 0.
=================
*/
static int R_QL_ParseAdvertisements( const byte *fileData, int fileSize, int numBModels, int *out, int max ) {
	const dadvertisement_t *ad;
	uint32_t ofs, len;
	int i, j, count, num, bad;
	char model[MAX_QPATH];

	if ( fileSize < (int)( 8 + ( LUMP_ADVERTISEMENTS_QL + 1 ) * sizeof( lump_t ) ) ) {
		return 0;
	}
	if ( LittleLong( ((const int32_t *)fileData)[1] ) != BSP_VERSION_QL ) {
		return 0;
	}

	ofs = (uint32_t)LittleLong( ((const int32_t *)fileData)[2 + LUMP_ADVERTISEMENTS_QL * 2] );
	len = (uint32_t)LittleLong( ((const int32_t *)fileData)[2 + LUMP_ADVERTISEMENTS_QL * 2 + 1] );
	if ( len == 0 ) {
		return 0;
	}
	if ( (uint64_t)ofs + len > (uint64_t)fileSize || len % sizeof( dadvertisement_t ) || ( ofs & 3 ) ) {
		ri.Printf( PRINT_WARNING, "WARNING: %s: bad advertisement lump, ads not drawn\n", s_worldData.name );
		return 0;
	}

	count = len / sizeof( dadvertisement_t );
	if ( count > MAX_MAP_ADVERTISEMENTS ) {
		ri.Printf( PRINT_WARNING, "WARNING: %s: %i advertisements, only %i drawn\n", s_worldData.name, count, MAX_MAP_ADVERTISEMENTS );
		count = MAX_MAP_ADVERTISEMENTS;
	}
	if ( max > MAX_MAP_ADVERTISEMENTS ) {
		max = MAX_MAP_ADVERTISEMENTS;
	}

	ad = (const dadvertisement_t *)( fileData + ofs );
	num = 0;
	bad = 0;
	for ( i = 0; i < count; i++, ad++ ) {
		// model[] is not guaranteed to be terminated in the file
		Com_Memcpy( model, ad->model, sizeof( model ) );
		model[sizeof( model ) - 1] = '\0';

		j = R_QL_SubmodelIndex( model, numBModels );
		if ( !j ) {
			bad++;
		} else if ( !R_QL_AddAdModel( j, out, &num, max ) ) {
			break;
		}
	}

	if ( bad ) {
		ri.Printf( PRINT_WARNING, "WARNING: %s: %i advertisement(s) with a bad model, skipped\n", s_worldData.name, bad );
	}

	return num;
}


/*
=================
R_QL_AdModelsFromEntities

For maps without an advertisement lump: the `advertisement` entities of the
map's own entity string ({ "classname" "advertisement" "model" "*N" ... }).
Same output as R_QL_ParseAdvertisements. Malformed text ends the scan.
=================
*/
static int R_QL_AdModelsFromEntities( const char *entities, int numBModels, int *out, int max ) {
	const char *p, *token;
	char key[MAX_TOKEN_CHARS], classname[MAX_QPATH], model[MAX_QPATH];
	int j, num;

	if ( max > MAX_MAP_ADVERTISEMENTS ) {
		max = MAX_MAP_ADVERTISEMENTS;
	}

	num = 0;
	p = entities;
	while ( p ) {
		token = COM_ParseExt( &p, qtrue );
		if ( token[0] != '{' || token[1] ) {
			break;
		}
		classname[0] = model[0] = '\0';
		while ( 1 ) {
			token = COM_ParseExt( &p, qtrue );
			if ( !token[0] || !strcmp( token, "}" ) ) {
				break;
			}
			Q_strncpyz( key, token, sizeof( key ) );
			token = COM_ParseExt( &p, qtrue );
			if ( !token[0] || !strcmp( token, "}" ) ) {
				break;
			}
			if ( !Q_stricmp( key, "classname" ) ) {
				Q_strncpyz( classname, token, sizeof( classname ) );
			} else if ( !Q_stricmp( key, "model" ) ) {
				Q_strncpyz( model, token, sizeof( model ) );
			}
		}
		if ( strcmp( token, "}" ) ) {
			break;	// unterminated entity
		}
		if ( Q_stricmp( classname, "advertisement" ) ) {
			continue;
		}
		j = R_QL_SubmodelIndex( model, numBModels );
		if ( j && !R_QL_AddAdModel( j, out, &num, max ) ) {
			ri.Printf( PRINT_WARNING, "WARNING: %s: more than %i advertisements, the rest not drawn\n", s_worldData.name, max );
			break;
		}
	}

	return num;
}


/*
=================
R_QL_AdShaderMissing

qtrue when an ad face's shader would draw the default image: no shader
script and no image, or a script with a stage image that was not found.
=================
*/
static qboolean R_QL_AdShaderMissing( const shader_t *sh ) {
	int i, b;

	if ( !sh || sh->defaultShader ) {
		return qtrue;
	}
	for ( i = 0; i < MAX_SHADER_STAGES && sh->stages[i] && sh->stages[i]->active; i++ ) {
		for ( b = 0; b < NUM_TEXTURE_BUNDLES; b++ ) {
			if ( sh->stages[i]->bundle[b].image[0] == tr.defaultImage ) {
				return qtrue;
			}
		}
	}
	return qfalse;
}

#endif // TR_QL_ADS_H
