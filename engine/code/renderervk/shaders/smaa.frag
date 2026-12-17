#version 450
#extension GL_GOOGLE_include_directive : require

#include "smaa_common.glsl"
#define SMAA_INCLUDE_VS 0
#define SMAA_INCLUDE_PS 1
#include "smaa.glsl"

layout(set = 0, binding = 0) uniform sampler2D t0;
layout(set = 1, binding = 0) uniform sampler2D t1;
layout(set = 2, binding = 0) uniform sampler2D t2;

layout(location = 0) in vec2 tc;
layout(location = 1) in vec2 pix;
layout(location = 2) in vec4 off[3];

layout(location = 0) out vec4 out_color;

void main() {
#if SMAA_PASS == 1
	out_color = vec4( SMAAColorEdgeDetectionPS( tc, off, t0 ), 0.0, 0.0 );
#elif SMAA_PASS == 2
	out_color = SMAABlendingWeightCalculationPS( tc, pix, off, t0, t1, t2, vec4( 0.0 ) );
#else
	out_color = SMAANeighborhoodBlendingPS( tc, off[0], t0, t1 );
#endif
}
