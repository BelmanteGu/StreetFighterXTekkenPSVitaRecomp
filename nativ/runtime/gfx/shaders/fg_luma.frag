#version 450
#extension GL_GOOGLE_include_directive : require
layout(set = 2, binding = 0) uniform sampler2D s_cur;
#include "fg_common.glsl"
// the frame's brightness at a quarter of its size: each texel a 4x4 square's average, from 4 bilinear reads
void main() {
	vec2 p = floor(gl_FragCoord.xy) * 4.0 + 2.0;
	vec3 c = px(s_cur, p + vec2(-1.0, -1.0)).rgb + px(s_cur, p + vec2(1.0, -1.0)).rgb + px(s_cur, p + vec2(-1.0, 1.0)).rgb + px(s_cur, p + vec2(1.0, 1.0)).rgb;
	o = vec4(dot(c * 0.25, vec3(0.299, 0.587, 0.114)));
}
