/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.
Copyright (C) 2026 Kevin Remisoski (Kr3m)

This file is part of NOTQ3L, based on the Quake III Arena source code.

NOTQ3L is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License as published by the Free
Software Foundation; either version 2 of the License, or (at your option)
any later version.

NOTQ3L is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
details.

You should have received a copy of the GNU General Public License along
with NOTQ3L; if not, write to the Free Software Foundation, Inc.,
51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/

// RoQ video and DPCM audio decoding on memory buffers; the file reading,
// timing and drawing are cl_cin.c's.

#ifndef CL_ROQ_H
#define CL_ROQ_H

#include <stdint.h>

#define ROQ_FILE_ID			0x1084
#define ROQ_INFO			0x1001
#define ROQ_CODEBOOK		0x1002
#define ROQ_QUAD_VQ			0x1011
#define ROQ_QUAD_JPEG		0x1012
#define ROQ_QUAD_HANG		0x1013
#define ROQ_SOUND_MONO		0x1020
#define ROQ_SOUND_STEREO	0x1021
#define ROQ_PACKET			0x1030

#define ROQ_CHUNK_HEADER	8
#define ROQ_MAX_CHUNK		0x80000
#define ROQ_MAX_SIZE		1024
#define ROQ_AUDIO_RATE		22050

typedef struct {
	int			width, height;		// 0 until the info chunk
	int			frames;				// pictures decoded
	uint8_t		*pic[2];			// width x height RGBA each, zeroed, set by the caller after ROQ_GOT_INFO
	uint8_t		cb2[256][16];		// 2x2 cells, RGBA
	uint8_t		cb4[256][4];		// 4x4 cells as four 2x2 cells
} roq_t;

enum {
	ROQ_ERROR = -1,
	ROQ_NONE,
	ROQ_GOT_INFO,
	ROQ_GOT_FRAME,
	ROQ_GOT_AUDIO
};

void RoQ_ParseChunkHeader( const uint8_t *p, unsigned *id, uint32_t *size, unsigned *arg );

// pcm must hold len samples; *samples is per channel
int RoQ_Chunk( roq_t *r, unsigned id, unsigned arg, const uint8_t *data, uint32_t len,
	int16_t *pcm, int *samples, int *channels );

// the last picture decoded
const uint8_t *RoQ_Picture( const roq_t *r );

#endif
