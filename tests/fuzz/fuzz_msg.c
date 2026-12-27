/*
NOTQ3L fuzz target: a server or client packet through msg.c's readers (Huffman bits, strings, entity,
player state and user command deltas), in the order the input chooses; connectionless packets too.
Copyright (C) 2026 Kevin Remisoski (Kr3m). GPL-2.0-or-later.
*/
#include <stdlib.h>
#include <string.h>
#include "../../engine/code/qcommon/q_shared.h"
#include "../../engine/code/qcommon/qcommon.h"
#include "fuzz.h"

cvar_t *cl_shownet;

int LLVMFuzzerTestOneInput( const uint8_t *data, size_t size ) {
	static entityState_t es[2];
	static playerState_t ps[2];
	static usercmd_t uc[2];
	static byte *buf;
	msg_t msg;
	int i, op, len;

	if ( size < 2 || size > MAX_MSGLEN )
		return 0;
	// the engine's buffers are MAX_MSGLEN_BUF: the readers may look 8 bytes past maxsize, never farther
	len = (int)size - 1;
	buf = malloc( len + 8 );
	memcpy( buf, data + 1, len );
	memset( buf + len, 0, 8 );
	if ( data[0] & 2 ) {
		// connectionless packets: byte-aligned reads, as SV_ConnectionlessPacket and CL_ConnectionlessPacket
		MSG_InitOOB( &msg, buf, len );
		msg.cursize = len;
		MSG_BeginReadingOOB( &msg );
	} else {
		MSG_Init( &msg, buf, len );
		msg.cursize = len;
		if ( data[0] & 1 )
			MSG_Bitstream( &msg );
		MSG_BeginReading( &msg );
	}
	MSG_SetQuakeLiveDemo( ( data[0] & 4 ) != 0 );	// GPL-DEFRAG: a .dm_91 demo's layout
	if ( setjmp( fuzz_drop ) ) {
		free( buf );
		return 0;
	}
	for ( i = 0; i < 256 && msg.readcount <= msg.cursize; i++ ) {
		op = MSG_ReadByte( &msg );
		if ( op < 0 )
			break;
		switch ( op % 8 ) {
		case 0: MSG_ReadString( &msg ); break;
		case 1: MSG_ReadBigString( &msg ); break;
		case 2: MSG_ReadStringLine( &msg ); break;
		case 3: MSG_ReadDeltaEntity( &msg, &es[0], &es[1], MSG_ReadEntitynum( &msg ) ); break;
		case 4: MSG_ReadDeltaPlayerstate( &msg, &ps[0], &ps[1] ); break;
		case 5: MSG_ReadDeltaUsercmdKey( &msg, MSG_ReadLong( &msg ), &uc[0], &uc[1] ); break;
		case 6: MSG_ReadFloat( &msg ); MSG_ReadShort( &msg ); break;
		default: { byte d[64]; MSG_ReadData( &msg, d, MSG_ReadByte( &msg ) & 63 ); } break;
		}
	}
	free( buf );
	return 0;
}
