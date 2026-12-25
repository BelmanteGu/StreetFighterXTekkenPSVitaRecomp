/* framegen.c -- twice the pictures on a fast screen: between two frames of the game, one made halfway between them (the user's
 * USFIV-PC port's frame interpolation, tools/android/dxvk_mobile_interp*.patch there: brightness at a quarter size, a
 * block motion search from the middle, the frame in between, this frame itself where the match is poor). window.c's present
 * loop asks for it as a new game frame comes up, shows it for a refresh, then the frame itself.
 *
 *   setting "frame_gen" 0 | 1 (default 0; RECOMP_FRAME_GEN wins: 2 generates whatever the screen's rate, for tests)
 *
 * Only where the screen refreshes at 110 Hz or more, and while the game keeps close to its 60 fps (a frame every 10-28 ms):
 * a slower game gets its own frames, evenly. Costs one refresh of delay and three small passes a frame. Vulkan only.
 * RECOMP_FRAME_GEN_LOG=1: frames of the game / shown / made, every two seconds. RECOMP_FRAME_GEN_DUMP=n: every n-th made
 * frame and its two neighbours as fg_prev/mid/cur.ppm. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include "vk_shaders.h"
SDL_GPUGraphicsPipeline *gfx_pipeline_create(SDL_GPUDevice *device, const SDL_GPUGraphicsPipelineCreateInfo *info);
int settings_int(const char *key, int def);

static SDL_GPUGraphicsPipeline *p_luma, *p_motion, *p_mid; static SDL_GPUSampler *smp; static int broken;
static SDL_GPUTexture *luma[2], *motion, *mid, *prev; static uint32_t tw, th; static int li;   /* li: this frame's luma */
static uint64_t last_us; static int have_prev;
static unsigned n_game, n_shown, n_made, n_total;

int framegen_mode(void) {   /* re-read twice a second: the menu changes it in play */
	static int v; static uint64_t t; const uint64_t now = SDL_GetTicks();
	if (!t || now - t > 500) { const char *e = getenv("RECOMP_FRAME_GEN"); v = e && *e ? atoi(e) : settings_int("frame_gen", 0) != 0; t = now; }
	return v;
}
static SDL_GPUGraphicsPipeline *pipe(SDL_GPUDevice *g, SDL_GPUShader *vs, const uint32_t *code, size_t n, int samplers, SDL_GPUTextureFormat f) {
	SDL_GPUShaderCreateInfo ci = { .code = (const Uint8 *)code, .code_size = n, .entrypoint = "main", .format = SDL_GPU_SHADERFORMAT_SPIRV, .stage = SDL_GPU_SHADERSTAGE_FRAGMENT, .num_samplers = (Uint32)samplers, .num_uniform_buffers = 1 };
	SDL_GPUShader *fs = SDL_CreateGPUShader(g, &ci); if (!fs) return 0;
	SDL_GPUColorTargetDescription ct = { .format = f };
	SDL_GPUGraphicsPipelineCreateInfo pi = { .vertex_shader = vs, .fragment_shader = fs, .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST };
	pi.target_info.color_target_descriptions = &ct; pi.target_info.num_color_targets = 1;
	SDL_GPUGraphicsPipeline *p = gfx_pipeline_create(g, &pi); SDL_ReleaseGPUShader(g, fs);
	return p;
}
static SDL_GPUTexture *tex(SDL_GPUDevice *g, uint32_t w, uint32_t h, SDL_GPUTextureFormat f) {
	SDL_GPUTextureCreateInfo ci = { .type = SDL_GPU_TEXTURETYPE_2D, .format = f, .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, .width = w, .height = h, .layer_count_or_depth = 1, .num_levels = 1 };
	return SDL_CreateGPUTexture(g, &ci);
}
static void drop(SDL_GPUDevice *g) {
	SDL_GPUTexture **all[] = { &luma[0], &luma[1], &motion, &mid, &prev };
	for (int i = 0; i < 5; i++) if (*all[i]) { SDL_ReleaseGPUTexture(g, *all[i]); *all[i] = 0; }
	tw = th = 0; have_prev = 0;
}
static int setup(SDL_GPUDevice *g, uint32_t w, uint32_t h) {
	if (broken) return 0;
	const SDL_GPUTextureFormat F = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, L = SDL_GPU_TEXTUREFORMAT_R8_UNORM, M = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
	if (!p_mid) {
		if (!(SDL_GetGPUShaderFormats(g) & SDL_GPU_SHADERFORMAT_SPIRV)) { broken = 1; return 0; }
		SDL_GPUShaderCreateInfo vi = { .code = (const Uint8 *)vk_post_vert, .code_size = sizeof vk_post_vert, .entrypoint = "main", .format = SDL_GPU_SHADERFORMAT_SPIRV, .stage = SDL_GPU_SHADERSTAGE_VERTEX };
		SDL_GPUShader *vs = SDL_CreateGPUShader(g, &vi);
		SDL_GPUSamplerCreateInfo si = { .min_filter = SDL_GPU_FILTER_LINEAR, .mag_filter = SDL_GPU_FILTER_LINEAR, .address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, .address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE, .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE };
		smp = SDL_CreateGPUSampler(g, &si);
		if (vs) { p_luma = pipe(g, vs, vk_fg_luma_frag, sizeof vk_fg_luma_frag, 1, L); p_motion = pipe(g, vs, vk_fg_motion_frag, sizeof vk_fg_motion_frag, 2, M); p_mid = pipe(g, vs, vk_fg_mid_frag, sizeof vk_fg_mid_frag, 3, F); SDL_ReleaseGPUShader(g, vs); }
		if (!smp || !p_luma || !p_motion || !p_mid) { fprintf(stderr, "    frame generation: not available (%s)\n", SDL_GetError()); broken = 1; return 0; }
	}
	if (tw == w && th == h) return 1;
	drop(g);
	const uint32_t lw = (w + 3) / 4, lh = (h + 3) / 4;
	luma[0] = tex(g, lw, lh, L); luma[1] = tex(g, lw, lh, L); motion = tex(g, (w + 15) / 16, (h + 15) / 16, M); mid = tex(g, w, h, F); prev = tex(g, w, h, F);
	if (!luma[0] || !luma[1] || !motion || !mid || !prev) { fprintf(stderr, "    frame generation: no memory for its pictures (%s)\n", SDL_GetError()); drop(g); broken = 1; return 0; }
	tw = w; th = h;
	return 1;
}
static void pass(SDL_GPUCommandBuffer *c, SDL_GPUGraphicsPipeline *p, SDL_GPUTexture *dst, SDL_GPUTexture *const *in, int n) {
	SDL_GPUColorTargetInfo ct = { .texture = dst, .load_op = SDL_GPU_LOADOP_DONT_CARE, .store_op = SDL_GPU_STOREOP_STORE };
	SDL_GPURenderPass *rp = SDL_BeginGPURenderPass(c, &ct, 1, NULL);
	SDL_BindGPUGraphicsPipeline(rp, p);
	SDL_GPUTextureSamplerBinding b[3]; for (int i = 0; i < n; i++) b[i] = (SDL_GPUTextureSamplerBinding){ .texture = in[i], .sampler = smp };
	SDL_BindGPUFragmentSamplers(rp, 0, b, (Uint32)n);
	const float u[4] = { (float)tw, (float)th, 0, 0 }; SDL_PushGPUFragmentUniformData(c, 0, u, sizeof u);
	SDL_DrawGPUPrimitives(rp, 3, 1, 0, 0);
	SDL_EndGPURenderPass(rp);
}
/* the three pictures to disk (a test) */
static void dump(SDL_GPUDevice *g, SDL_GPUTexture *cur) {
	SDL_GPUTexture *t[3] = { prev, mid, cur }; static const char *const nm[3] = { "fg_prev.ppm", "fg_mid.ppm", "fg_cur.ppm" };
	SDL_GPUTransferBufferCreateInfo bi = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, .size = tw * th * 4 };
	for (int i = 0; i < 3; i++) {
		SDL_GPUTransferBuffer *b = SDL_CreateGPUTransferBuffer(g, &bi); SDL_GPUCommandBuffer *c = SDL_AcquireGPUCommandBuffer(g); if (!b || !c) return;
		SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(c);
		SDL_GPUTextureRegion r = { .texture = t[i], .w = tw, .h = th, .d = 1 }; SDL_GPUTextureTransferInfo d = { .transfer_buffer = b };
		SDL_DownloadFromGPUTexture(cp, &r, &d); SDL_EndGPUCopyPass(cp);
		SDL_GPUFence *f = SDL_SubmitGPUCommandBufferAndAcquireFence(c); SDL_WaitForGPUFences(g, true, &f, 1); SDL_ReleaseGPUFence(g, f);
		const uint8_t *px = SDL_MapGPUTransferBuffer(g, b, false); FILE *o = fopen(nm[i], "wb");
		if (px && o) { fprintf(o, "P6\n%u %u\n255\n", tw, th); for (uint32_t k = 0; k < tw * th; k++) fwrite(px + 4 * k, 1, 3, o); }
		if (o) fclose(o);
		SDL_UnmapGPUTransferBuffer(g, b); SDL_ReleaseGPUTransferBuffer(g, b);
	}
	fprintf(stderr, "    frame generation: fg_prev/mid/cur.ppm written\n");
}
static int dump_next; static SDL_GPUTexture *dump_cur;
void framegen_submitted(SDL_GPUDevice *g) { if (dump_next) { dump_next = 0; dump(g, dump_cur); } }

/* a new frame of the game (cur, w x h, handed over at ready_us) is about to be shown for the first time -> the picture to show
 * before it, or 0: show it as it is. Records into c. */
SDL_GPUTexture *framegen_frame(SDL_GPUDevice *g, SDL_GPUCommandBuffer *c, SDL_GPUTexture *cur, uint32_t w, uint32_t h, uint64_t ready_us, float hz) {
	const int m = framegen_mode();
	if (!m || (m < 2 && hz < 110)) { if (tw) drop(g); return 0; }
	n_game++;
	if (!setup(g, w, h)) return 0;
	const uint64_t gap = ready_us - last_us; last_us = ready_us;
	li ^= 1; pass(c, p_luma, luma[li], &cur, 1);
	SDL_GPUTexture *out = 0;
	if (have_prev && gap > 10000 && gap < (m > 1 ? 45000u : 28000u)) {
		SDL_GPUTexture *a[2] = { luma[li ^ 1], luma[li] }, *b[3] = { prev, cur, motion };
		pass(c, p_motion, motion, a, 2); pass(c, p_mid, mid, b, 3);
		out = mid; n_made++; n_total++;
		static int at = -1; if (at < 0) { const char *e = getenv("RECOMP_FRAME_GEN_DUMP"); at = e ? atoi(e) : 0; }
		if (at && n_total % (unsigned)at == 0) { dump_next = 1; dump_cur = cur; }
	}
	return out;
}
/* the frame itself was recorded for showing (the loop's last use of it before the next): kept as the next one's previous */
void framegen_keep(SDL_GPUCommandBuffer *c, SDL_GPUTexture *cur) {
	if (!tw) return;
	SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(c);
	SDL_GPUTextureLocation s = { .texture = cur }, d = { .texture = prev };
	SDL_CopyGPUTextureToTexture(cp, &s, &d, tw, th, 1, true); SDL_EndGPUCopyPass(cp); have_prev = 1;
}
void framegen_shown(void) {
	static int on = -1; if (on < 0) on = getenv("RECOMP_FRAME_GEN_LOG") != 0;
	n_shown++; if (!on) return;
	static uint64_t t; const uint64_t now = SDL_GetTicks(); if (!t) t = now;
	if (now - t >= 2000) { fprintf(stderr, "    frame generation: game %.1f, shown %.1f, made %.1f a second\n", n_game * 1000.0 / (double)(now - t), n_shown * 1000.0 / (double)(now - t), n_made * 1000.0 / (double)(now - t)); n_game = n_shown = n_made = 0; t = now; }
}
