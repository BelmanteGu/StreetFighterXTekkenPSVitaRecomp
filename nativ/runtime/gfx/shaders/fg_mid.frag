#version 450
#extension GL_GOOGLE_include_directive : require
layout(set = 2, binding = 0) uniform sampler2D s_prev;
layout(set = 2, binding = 1) uniform sampler2D s_cur;
layout(set = 2, binding = 2) uniform sampler2D s_motion;
#include "fg_common.glsl"
// the frame halfway: the previous one at p - v/2 and this one at p + v/2, averaged; this frame itself where the two disagree
// (something appeared or changed) or the block matched poorly (a fast limb, a flash): no double image
void main() {
	vec2 p = gl_FragCoord.xy;
	vec4 m = px(s_motion, p / 16.0);
	vec4 a = px(s_prev, p - m.xy * 0.5), b = px(s_cur, p + m.xy * 0.5), now = px(s_cur, p);
	float w = max(smoothstep(0.06, 0.20, length(a.rgb - b.rgb)), smoothstep(0.02, 0.05, m.z));
	o = vec4(mix(mix(a, b, 0.5), now, w).rgb, 1.0);
}
