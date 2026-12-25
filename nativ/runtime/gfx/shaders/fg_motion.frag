#version 450
#extension GL_GOOGLE_include_directive : require
layout(set = 2, binding = 0) uniform sampler2D s_prev;   // brightness, quarter size
layout(set = 2, binding = 1) uniform sampler2D s_cur;
#include "fg_common.glsl"
// one 16x16 block's motion between the previous frame and this one, found from the middle (the previous at p - v/2 against this
// one at p + v/2): a three-step search from no motion (16, 8, 4 pixels), then 2. A small cost per texel of motion keeps
// still things still. Out, in frame pixels: (vx, vy, cost, cost of no motion)
float cost(vec2 centre, vec2 v) {
	float s = 0.0;
	for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) {
		vec2 p = centre + vec2(float(x), float(y)) - 1.5;
		s += abs(px(s_prev, p - v * 0.5).r - px(s_cur, p + v * 0.5).r);
	}
	return s / 16.0 + length(v) * 0.002;
}
void main() {
	vec2 centre = (floor(gl_FragCoord.xy) + 0.5) * 4.0, best = vec2(0.0);
	float still = cost(centre, best), low = still;
	for (float st = 4.0; st >= 0.5; st *= 0.5) {
		vec2 around = best;
		for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
			if (x == 0 && y == 0) continue;
			vec2 v = around + vec2(float(x), float(y)) * st;
			float c = cost(centre, v);
			if (c < low) { low = c; best = v; }
		}
	}
	o = vec4(best * 4.0, low, still);
}
