/*
 * Street Fighter X Tekken (PCSE00005): its hooks (runtime/build.py RECOMP_PACK_HOOKS), placed by pack.toml's IHOOKS=.
 * Neither changes what the game does: they are the places where it waits by reading memory in a loop, which on the
 * console costs a core nothing else wanted, and on a phone the battery, the heat and the clock of the cores that work.
 */
#include "hooks.h"
#include <unistd.h>

/* fn_816a585e, the job queue: its main thread waits for the jobs the worker still runs, `ldr r1, [r0, #0x1c]; cmp r1, #2;
 * bne` on each one's state (8% of all the fight's processor time). While the state isn't 2 the core sleeps until another
 * core writes that word -- WFE with the word under the exclusive monitor -- or the system's timer event, some 100 us at
 * most; then the game reads it again. */
void recomp_ihook_sfx_job_wait(Cpu *c, int reg) {
	(void)reg;
	if (c->r[1] == 2) return;
#if defined(__aarch64__)
	uint32_t v; volatile uint32_t *p = (volatile uint32_t *)G(c->r[0] + 0x1c);
	__asm__ volatile("ldaxr %w0, [%1]" : "=r"(v) : "r"(p) : "memory");
	if (v != 2) __asm__ volatile("wfe" ::: "memory");
	else __asm__ volatile("clrex");
#endif
}
/* fn_81742b8a, "Movie Audio": asks the movie player for the next block of sound over and over, with no wait when there is
 * none (r0 = 0) -- a whole core, for as long as the player lives, which is past the end of the movie. */
void recomp_ihook_sfx_movie_audio(Cpu *c, int reg) {
	(void)reg;
	if (c->r[0] == 0) usleep(1000);
}
/* fn_819263e8, "avPlayer Demux": waits for something to do in steps of 100 us, for as long as the player lives (a whole
 * fight): 4,500 wake-ups a second and 13% of a core. Steps of 2 ms: a movie's packets are read well ahead of their time. */
void recomp_ihook_sfx_demux_wait(Cpu *c, int reg) {
	(void)reg;
	c->r[0] = 2000;
}
