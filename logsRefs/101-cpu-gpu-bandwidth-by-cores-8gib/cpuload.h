// SPDX-License-Identifier: GPL-3.0-or-later
// The CPU's side: threads, one per core, that read, write, follow pointers or only compute. All data is checked.
#pragma GCC optimize("O3")
#include <pthread.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
enum cpu_mode { C_IDLE, C_READ, C_WRITE, C_LATENCY, C_COMPUTE, C_MODES };
static const char *const cpu_name[C_MODES] = { "idle", "read", "write", "latency", "compute" };
#ifndef C_MIB
#define C_MIB 64ul
#endif
#define C_SIZE (C_MIB << 20)     /* bytes of each thread, for each kind of access */
#define C_BLOCK (1ul << 20)
#define C_BLOCKS (C_SIZE / C_BLOCK)
#define C_LINE 64ul
struct cpu_thread { pthread_t t; int cpu; uint64_t *rd, *wr, *ring, want[C_BLOCKS], tag[C_BLOCKS]; _Atomic uint64_t done, errors; _Atomic int seen; } __attribute__((aligned(128)));
static struct cpu_thread cpu_t[8]; static int cpu_n; static _Atomic int cpu_mode; static _Atomic unsigned cpu_mask = 0xff; /* the cores that work; the others stay idle */

static double cpu_now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec * 1e-9; }
static uint64_t cpu_sum(const uint64_t *p) { uint64_t s = 0; for (size_t i = 0; i < C_BLOCK / 8; i++) s += p[i]; return s; }
static void cpu_check(struct cpu_thread *c)     /* what the last write phase left */
{
	for (size_t b = 0; b < C_BLOCKS; b++) for (size_t i = 0; i < C_BLOCK / 8; i++) if (c->wr[b * (C_BLOCK / 8) + i] != c->tag[b]) c->errors++;
}
static void *cpu_main(void *x)
{
	struct cpu_thread *c = x; cpu_set_t s; int mode = C_IDLE, last = C_IDLE; size_t b = 0; uint64_t tag = (uint64_t)c->cpu << 56, *p, v = 88172645463325252ull;
	CPU_ZERO(&s); CPU_SET(c->cpu, &s); if (sched_setaffinity(0, sizeof(s), &s)) c->errors++;
	for (size_t i = 0; i < C_SIZE / 8; i++) { v ^= v << 13; v ^= v >> 7; v ^= v << 17; c->rd[i] = v; }
	for (size_t i = 0; i < C_BLOCKS; i++) c->want[i] = cpu_sum(c->rd + i * (C_BLOCK / 8));
	memset(c->wr, 0, C_SIZE);
	if (c->ring) {                          /* one cycle through all the lines, in random order */
		size_t n = C_SIZE / C_LINE; uint32_t *next = malloc(n * 4); for (size_t i = 0; i < n; i++) next[i] = (uint32_t)i;
		for (size_t i = n - 1; i; i--) { v ^= v << 13; v ^= v >> 7; v ^= v << 17; size_t j = v % i; uint32_t y = next[i]; next[i] = next[j]; next[j] = y; }
		for (size_t i = 0; i < n; i++) c->ring[i * 8] = (uint64_t)(c->ring + next[i] * 8ul);
		free(next);
	}
	p = c->ring;
	for (;;) {
		int m = cpu_mode; if (m != last || c->seen == -1) { if (mode == C_WRITE) cpu_check(c); last = m; mode = cpu_mask >> c->cpu & 1 ? m : C_IDLE; c->seen = m; }
		switch (mode) {
		case C_READ: if (cpu_sum(c->rd + b * (C_BLOCK / 8)) != c->want[b]) c->errors++; c->done += C_BLOCK; b = (b + 1) % C_BLOCKS; break;
		case C_WRITE: { uint64_t *q = c->wr + b * (C_BLOCK / 8), w = ++tag; for (size_t i = 0; i < C_BLOCK / 8; i++) q[i] = w; c->tag[b] = w; c->done += C_BLOCK; b = (b + 1) % C_BLOCKS; break; }
		case C_LATENCY: if (p) { for (int i = 0; i < 2000; i++) p = (uint64_t *)*p; c->done += 2000; if (p < c->ring || p >= c->ring + C_SIZE / 8) { c->errors++; p = c->ring; } } else usleep(2000); break;
		case C_COMPUTE: for (int i = 0; i < 100000; i++) { v ^= v << 13; v ^= v >> 7; v ^= v << 17; } __asm__ volatile("" : : "r"(v)); c->done += 100000; break;
		default: usleep(1000);
		}
	}
	return NULL;
}
static int cpu_start(int first, int n)          /* n threads on the cores from `first`; the first one also has the pointers */
{
	cpu_n = n;
	for (int i = 0; i < n; i++) {
		struct cpu_thread *c = &cpu_t[i]; size_t k = i ? 2 : 3; char *m = mmap(NULL, k * C_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
		if (m == MAP_FAILED) return -1;
		c->cpu = first + i; c->rd = (uint64_t *)m; c->wr = (uint64_t *)(m + C_SIZE); c->ring = i ? NULL : (uint64_t *)(m + 2 * C_SIZE); c->seen = -1;
		if (pthread_create(&c->t, NULL, cpu_main, c)) return -1;
	}
	return 0;
}
static void cpu_set(int m) { cpu_mode = m; for (int i = 0; i < cpu_n; i++) while (cpu_t[i].seen != m) { if (m == C_IDLE && cpu_t[i].seen == -1) break; usleep(1000); } }
static uint64_t cpu_done(void) { uint64_t s = 0; for (int i = 0; i < cpu_n; i++) s += cpu_t[i].done; return s; }
static uint64_t cpu_errors(void) { uint64_t s = 0; for (int i = 0; i < cpu_n; i++) s += cpu_t[i].errors; return s; }
/* GB/s, ns per read, or 1e9 steps per second */
static double cpu_rate(int m, uint64_t n, double s) { return m == C_LATENCY ? (n ? s * 1e9 / (double)n : 0) : (double)n / 1e9 / s; }
