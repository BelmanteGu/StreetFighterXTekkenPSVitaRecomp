#version 450
// RECOMP_GPU_FLAT_FS=1 (a measurement): every draw's fragment program replaced by a constant, so what is left of the GPU's time is its vertices and its blending
layout(location = 0) out vec4 o;
void main() { o = vec4(0.25, 0.3, 0.35, 0.5); }
