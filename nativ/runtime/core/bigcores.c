/* The two threads a frame waits for -- the game's own main thread and the one that records its drawing -- on a phone's fast
 * cores. Android's scheduler moved them to the slow ones for a frame or two at a time (half the speed on a Galaxy A32: two
 * fast cores, six slow), each time a late frame. Only those two are held there; everything else goes where it did.
 *
 * One small thread does it and repeats it every two seconds, because the setting does not stay as made: a thread starts with
 * its creator's (so the game's workers would crowd onto the same cores), and Android writes every thread's anew when the app
 * comes back to the screen. RECOMP_BIG_CORES=0: off. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#if defined(__ANDROID__)
#include <dirent.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/syscall.h>
#include <unistd.h>
#define HELD 4
#define HELD_NICE (-7)
static int held[HELD]; static int nheld;   /* thread ids */
static cpu_set_t big, all;
static long core_speed(int c) {
	static const char *const at[] = {"/sys/devices/system/cpu/cpu%d/cpu_capacity", "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq"};
	for (int i = 0; i < 2; i++) {
		char p[96]; snprintf(p, sizeof p, at[i], c); FILE *f = fopen(p, "r"); long v = 0;
		if (f) { if (fscanf(f, "%ld", &v) != 1) v = 0; fclose(f); }
		if (v > 0) return v;
	}
	return 0;
}
static int is_held(int t) { for (int i = 0; i < HELD; i++) if (__atomic_load_n(&held[i], __ATOMIC_ACQUIRE) == t) return 1; return 0; }
/* RECOMP_BIG_CORES_ALSO="name,name": further threads by name, for a game whose jobs are what a frame waits for. (Asking the
 * scheduler instead, sched_setattr's utilization clamp, is refused by a Galaxy A32's 4.14 kernel.) */
static int also(int t, const char *names) {
	char p[64], n[32]; snprintf(p, sizeof p, "/proc/self/task/%d/comm", t); FILE *f = fopen(p, "r"); if (!f) return 0;
	const int ok = fgets(n, sizeof n, f) != 0; fclose(f); if (!ok) return 0;
	n[strcspn(n, "\n")] = 0; const size_t l = strlen(n);
	for (const char *q = names; l && (q = strstr(q, n)); q += l) if ((q == names || q[-1] == ',') && (!q[l] || q[l] == ',')) return 1;
	return 0;
}
static void *keeper(void *arg) {
	const char *names = getenv("RECOMP_BIG_CORES_ALSO"); if (names && !*names) names = 0;
	for (;;) {
		for (int i = 0; i < HELD; i++) {
			const int t = __atomic_load_n(&held[i], __ATOMIC_ACQUIRE); cpu_set_t s;
			if (t && !sched_getaffinity(t, sizeof s, &s) && !CPU_EQUAL(&s, &big)) sched_setaffinity(t, sizeof big, &big);
		}
		DIR *d = opendir("/proc/self/task");
		for (struct dirent *e; d && (e = readdir(d)); ) {
			const int t = atoi(e->d_name); cpu_set_t s;
			if (t <= 0 || is_held(t)) continue;
			if (names && also(t, names)) { if (!sched_getaffinity(t, sizeof s, &s) && !CPU_EQUAL(&s, &big)) sched_setaffinity(t, sizeof big, &big); continue; }
			if (getpriority(PRIO_PROCESS, (id_t)t) == HELD_NICE) setpriority(PRIO_PROCESS, (id_t)t, 0);   /* (inherited as well; no system thread uses this value) */
			if (!sched_getaffinity(t, sizeof s, &s) && CPU_EQUAL(&s, &big)) sched_setaffinity(t, sizeof all, &all);
		}
		if (d) closedir(d);
		usleep(2000000);
	}
	return 0;
}
static void start(void) {
	const char *e = getenv("RECOMP_BIG_CORES"); if (e && *e == '0') return;
	long v[64], lo = 0; int n = (int)sysconf(_SC_NPROCESSORS_CONF); if (n > 64) n = 64;
	for (int i = 0; i < n; i++) { v[i] = core_speed(i); if (v[i] > 0 && (!lo || v[i] < lo)) lo = v[i]; }
	CPU_ZERO(&big); CPU_ZERO(&all);
	for (int i = 0; i < n; i++) { CPU_SET(i, &all); if (v[i] > lo) CPU_SET(i, &big); }
	if (CPU_COUNT(&big) < 2) return;   /* all alike, or one fast core for two threads: the scheduler's choice */
	pthread_t t; if (pthread_create(&t, 0, keeper, 0)) return;
	pthread_detach(t); fprintf(stderr, "big cores: %d of %d hold the game's main and drawing threads\n", CPU_COUNT(&big), n);
}
void big_cores_hold(void) {   /* the calling thread */
	const int i = __atomic_fetch_add(&nheld, 1, __ATOMIC_ACQ_REL); if (i >= HELD) return;
	const int t = (int)syscall(SYS_gettid);
	setpriority(PRIO_PROCESS, (id_t)t, HELD_NICE);   /* (refused on some phones: no harm) */
	__atomic_store_n(&held[i], t, __ATOMIC_RELEASE);
	static pthread_once_t once = PTHREAD_ONCE_INIT; pthread_once(&once, start);
}
#else
void big_cores_hold(void) {}
#endif
