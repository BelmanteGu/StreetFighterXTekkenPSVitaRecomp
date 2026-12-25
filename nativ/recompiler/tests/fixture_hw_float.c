/* fixture_hw_float.c: rt.h's AArch64 forms of the NEON float helpers (FPCR.FZ/.DN, FRECPE, FRSQRTE, FMAX, FMIN, FCVTZ[SU])
 * against its software forms, bit for bit: this file compiled twice (with and without -DRECOMP_GUEST_CODE) and linked, run
 * on an AArch64 machine or phone. Prints the differences; the exit code says whether there are any. */
#include <stdio.h>
#include <stdlib.h>
#include "rt.h"
#ifdef RECOMP_GUEST_CODE
#define N(f) hw_##f
#else
#define N(f) sw_##f
#endif
#define OPS 17
uint32_t N(op)(int k, uint32_t a, uint32_t b, uint32_t d) {
	const volatile float va = B2F(a), vb = B2F(b), vd = B2F(d); const float x = va, y = vb, z = vd;
	switch (k) {
	case 0: return F2B(FZF(FZF(x) + FZF(y)));
	case 1: return F2B(FZF(FZF(x) - FZF(y)));
	case 2: return F2B(FZF(FZF(x) * FZF(y)));
	case 3: return F2B(FZF(FZF(z) + FZF(FZF(x) * FZF(y))));
	case 4: return F2B(FZF(FZF(z) - FZF(FZF(x) * FZF(y))));
	case 5: return FMAX_F32(a, b);
	case 6: return FMIN_F32(a, b);
	case 7: return RECPE_F32(a);
	case 8: return RSQRTE_F32(a);
	case 9: return F2B(RECPS_F32(x, y));
	case 10: return F2B(RSQRTS_F32(x, y));
	case 11: return (uint32_t)F2S((double)FZF(x));
	case 12: return F2U((double)FZF(x));
	case 13: return FZF(x) > FZF(y);
	case 14: return FZF(x) == FZF(y);
	case 15: return fabsf(FZF(x)) >= fabsf(FZF(y));
	default: { double q; uint64_t w = (uint64_t)a << 32 | b; memcpy(&q, &w, 8); return (uint32_t)F2S(q) ^ F2U(q) * 31u; }
	}
}
#ifdef RECOMP_GUEST_CODE
extern uint32_t sw_op(int k, uint32_t a, uint32_t b, uint32_t d);
static uint64_t st = 88172645463325252ull;
static uint32_t rnd(void) { st ^= st << 13; st ^= st >> 7; st ^= st << 17; return (uint32_t)(st >> 16); }
static uint32_t val(void) {
	static const uint32_t edge[] = { 0, 0x80000000u, 1, 0x807fffffu, 0x007fffffu, 0x00800000u, 0x80800000u, 0x7f7fffffu, 0x7f800000u, 0xff800000u, 0x7fc00000u, 0xffc12345u, 0x7f800001u, 0x3f800000u, 0xbf800000u, 0x4f000000u, 0xcf000000u, 0x4f7fffffu, 0x7e800000u, 0x7e7fffffu, 0x01000000u };
	const uint32_t r = rnd(); return r % 4 == 0 ? edge[rnd() % (sizeof edge / sizeof *edge)] : r % 4 == 1 ? (r & 0x807fffffu) | (uint32_t)(100 + rnd() % 56) << 23 : rnd();
}
int main(void) {
	int bad[OPS] = {0}, tot = 0; uint64_t f; __asm__ volatile("mrs %0, fpcr" : "=r"(f)); const uint64_t run = f | 1u << 24 | 1u << 25;   /* (main.c recomp_runfast) */
	for (int i = 0; i < 20000000; i++) {
		const int k = i % OPS; const uint32_t a = val(), b = val(), d = val();
		__asm__ volatile("msr fpcr, %0" :: "r"(run)); const uint32_t h = hw_op(k, a, b, d);
		__asm__ volatile("msr fpcr, %0" :: "r"(f)); const uint32_t s = sw_op(k, a, b, d);
		if (h != s && ++tot && bad[k]++ < 3) printf("op %d (%08x, %08x, %08x): hardware %08x, software %08x\n", k, a, b, d, h, s);
	}
	for (int k = 0; k < OPS; k++) if (bad[k]) printf("op %d: %d differences\n", k, bad[k]);
	printf("hw_float: 20000000 checks, %d differences\n", tot); return tot != 0;
}
#endif
