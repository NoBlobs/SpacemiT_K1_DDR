// SPDX-License-Identifier: GPL-3.0-or-later
// bench-shared: the GPU and the CPU load the memory alone and together. It is built inside a copy of testGpuFwVulkan
// and takes the GPU jobs of its t_bench_mem.c. Seven threads on the cores 1 to 7; core 0 submits the jobs of the GPU.
#define _GNU_SOURCE
#define test_bench_bandwidth unused_bandwidth
#define test_bench_read unused_read
#define test_bench_memlat unused_memlat
#include "t_bench_mem.c"
#undef test_bench_bandwidth
#undef test_bench_read
#undef test_bench_memlat
#include "cpuload.h"
enum gpu_job { G_NONE, G_READ, G_WRITE, G_LATENCY };
static const char *const gpu_name[] = { "idle", "read", "write", "latency" };
struct shared { struct mem rd, wr, ch; uint32_t *data, *sums, *next, at, seed; };
static const struct variant shape = { "read", ALL, 256, 32, 128, DATA, ALL_TURNS };
static const uint32_t shape_pc[PC_WORDS] = { DATA / 256 / 128, 16 * 32, 16, 16 * 128, DATA / 16 - 1 };

/* One submission of about 100 ms; *ms is its time, *n the bytes or reads. The check of a write is left to the caller. */
static enum result job(struct shared *s, enum gpu_job g, struct expect *last, struct report *r, double *ms, double *n)
{
	constexpr uint32_t REPS = 8;
	constexpr uint32_t STEPS = 100000;
	struct vk *v = s->rd.v;
	VkCommandBuffer cb;

	switch (g) {
	case G_READ:
		*n = (double)DATA * REPS;
		return variant_run(&s->rd, &shape, shape_pc, s->sums, REPS, r, ms);
	case G_WRITE:
		*last = (struct expect){ .seed = s->seed += 1009, .reps = 4, .reseed = true };
		CHECK(cmd_begin(v, &cb));
		for (uint32_t i = 0; i < 4; i++)
			fill(&s->wr, cb, last->seed + i * RESEED, i);
		VK_CHECK(v, vkEndCommandBuffer(cb));
		CHECK(timed_submit(v, v->queue, cb, ms));
		vkFreeCommandBuffers(v->dev, v->pool, 1, &cb);
		*n = (double)DATA * 4;
		return R_PASS;
	default:
		*n = STEPS;
		return chase(&s->ch, s->next, DATA / 64, &s->at, STEPS, r, ms);
	}
}

static enum result phase(struct shared *s, enum gpu_job g, enum cpu_mode c, double secs, struct report *r)
{
	double n = 0, busy = 0, t0, t1, x, ms;
	struct expect last = { 0 };
	uint64_t d;

	cpu_set((int)c);
	if (g)
		CHECK(job(s, g, &last, r, &ms, &x));
	else
		usleep(200000);
	t0 = cpu_now();
	d = cpu_done();
	do {
		if (g) {
			CHECK(job(s, g, &last, r, &ms, &x));
			n += x;
			busy += ms * 1e-3;
		} else {
			usleep(50000);
		}
		t1 = cpu_now();
	} while (t1 - t0 < secs);
	d = cpu_done() - d;
	cpu_set(C_IDLE);
	if (g == G_WRITE)
		CHECK(check_words(r, "write", &s->wr.a, (DATA + 3 * KIB) / 4, want_data, &last));
	printf("SHARED gpu %-7s cpu %-7s | GPU %8.3f %-7s busy %3.0f %% | CPU %8.3f %s | errors %lu\n", gpu_name[g], cpu_name[c],
	       g == G_NONE ? 0 : g == G_LATENCY ? busy * 1e9 / n : n / 1e9 / busy, g == G_LATENCY ? "ns" : "GB/s", busy / (t1 - t0) * 100,
	       c == C_IDLE ? 0 : cpu_rate((int)c, d, t1 - t0), c == C_LATENCY ? "ns" : c == C_COMPUTE ? "Gstep/s" : "GB/s",
	       (unsigned long)cpu_errors());
	fflush(stdout);
	return cpu_errors() ? R_MISMATCH : R_PASS;
}

static enum result run_shared(struct vk *v, const struct opts *o, struct report *r, uint32_t *data, uint32_t *sums)
{
	static const uint8_t todo[][2] = {
		{ G_READ, C_IDLE }, { G_READ, C_COMPUTE }, { G_READ, C_READ }, { G_READ, C_WRITE }, { G_READ, C_LATENCY },
		{ G_WRITE, C_IDLE }, { G_WRITE, C_COMPUTE }, { G_WRITE, C_READ }, { G_WRITE, C_WRITE }, { G_WRITE, C_LATENCY },
		{ G_LATENCY, C_IDLE }, { G_LATENCY, C_COMPUTE }, { G_LATENCY, C_READ }, { G_LATENCY, C_WRITE },
		{ G_NONE, C_READ }, { G_NONE, C_WRITE }, { G_NONE, C_LATENCY },
	};
	struct shared s = { .data = data, .sums = sums, .next = malloc(DATA / LINE_WORDS), .seed = 7919 };
	double t[1];
	cpu_set_t me;

	if (!s.next || cpu_start(1, 7))
		return R_SETUP;
	CPU_ZERO(&me);
	CPU_SET(0, &me);
	sched_setaffinity(0, sizeof(me), &me);
	cpu_set(C_COMPUTE);             /* waits until every thread has its data */
	cpu_set(C_IDLE);
	CHECK(mem_init(&s.rd, v, nullptr, 0));
	CHECK(mem_init(&s.wr, v, nullptr, 0));
	CHECK(mem_init(&s.ch, v, spv_mem_chase_comp, sizeof(spv_mem_chase_comp)));
	CHECK(read_data(&s.rd, s.seed, data, r));
	CHECK(variant_measure(&s.rd, &shape, data, sums, 0, t, r));
	ring(s.next, DATA / 64, 77);
	for (uint32_t i = 0; i < DATA / 64; i++)
		*(uint32_t *)(s.ch.a.map + (size_t)i * 64) = s.next[i] * LINE_WORDS;
	for (uint32_t round = 0; round < 2; round++)
		for (uint32_t i = 0; i < sizeof(todo) / sizeof(todo[0]); i++)
			CHECK(phase(&s, todo[i][0], todo[i][1], OPT(o->frames, 2), r));
	free(s.next);
	return R_PASS;
}

enum result test_bench_shared(struct vk *v, const struct opts *o, struct report *r);
enum result test_bench_shared(struct vk *v, const struct opts *o, struct report *r)
{
	return with_arrays(run_shared, v, o, r);
}
