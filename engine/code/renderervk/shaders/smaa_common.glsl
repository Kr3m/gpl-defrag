// SMAA_PASS 1 edges, 2 blending weights, 3 neighbourhood blending.
// The preset's numbers are specialization constants; SMAA_NO_DIAG builds the low and medium presets.
layout(constant_id = 0) const float rtW = 1920.0;
layout(constant_id = 1) const float rtH = 1080.0;
layout(constant_id = 2) const float smaaThreshold = 0.1;
layout(constant_id = 3) const int smaaSteps = 16;
layout(constant_id = 4) const int smaaStepsDiag = 8;
layout(constant_id = 5) const int smaaCorner = 25;

#define SMAA_GLSL_4
#define SMAA_RT_METRICS vec4( 1.0 / rtW, 1.0 / rtH, rtW, rtH )
#define SMAA_THRESHOLD smaaThreshold
#define SMAA_MAX_SEARCH_STEPS smaaSteps
#define SMAA_MAX_SEARCH_STEPS_DIAG smaaStepsDiag
#define SMAA_CORNER_ROUNDING smaaCorner
#ifdef SMAA_NO_DIAG
#define SMAA_DISABLE_DIAG_DETECTION
#define SMAA_DISABLE_CORNER_DETECTION
#endif
