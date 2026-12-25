// framegen.c's passes (taken from the user's USFIV-PC port, tools/android/dxvk_mobile_interp.patch): pixel coordinates in, one
// target out; fragment samplers set 2, uniform buffer set 3
layout(set = 3, binding = 0, std140) uniform FgU { vec4 size; } u;   // the frame's width, height
layout(location = 0) out vec4 o;
vec4 px(sampler2D s, vec2 p) { return textureLod(s, p / vec2(textureSize(s, 0)), 0.0); }
