#version 450
#extension GL_GOOGLE_include_directive : require

#include "smaa_common.glsl"
#define SMAA_INCLUDE_VS 1
#define SMAA_INCLUDE_PS 0
#include "smaa.glsl"

layout(location = 0) out vec2 tc;
layout(location = 1) out vec2 pix;
layout(location = 2) out vec4 off[3];

const vec2 v[4] = vec2[4]( vec2( -1.0, 1.0 ), vec2( -1.0, -1.0 ), vec2( 1.0, 1.0 ), vec2( 1.0, -1.0 ) );
const vec2 t[4] = vec2[4]( vec2( 0.0, 1.0 ), vec2( 0.0, 0.0 ), vec2( 1.0, 1.0 ), vec2( 1.0, 0.0 ) );

out gl_PerVertex {
	vec4 gl_Position;
};

void main() {
	vec4 o[3] = vec4[3]( vec4( 0.0 ), vec4( 0.0 ), vec4( 0.0 ) );
	vec2 p = vec2( 0.0 );

	gl_Position = vec4( v[ gl_VertexIndex ], 0.0, 1.0 );
	tc = t[ gl_VertexIndex ];
#if SMAA_PASS == 1
	SMAAEdgeDetectionVS( tc, o );
#elif SMAA_PASS == 2
	SMAABlendingWeightCalculationVS( tc, p, o );
#else
	SMAANeighborhoodBlendingVS( tc, o[0] );
#endif
	pix = p;
	off = o;
}
