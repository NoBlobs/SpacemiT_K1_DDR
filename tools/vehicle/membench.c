/* SPDX-License-Identifier: GPL-2.0-or-later */
/* DRAM write/read/copy + pointer-chase (docsClean Linux probe). */
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static double now_s(void)
{
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void *map_buf(size_t n)
{
	uint8_t *p = mmap(NULL, n, PROT_READ | PROT_WRITE,
			  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	const size_t step = 64ULL << 20;
	size_t off;

	if (p == MAP_FAILED) {
		perror("mmap");
		exit(1);
	}
	madvise(p, n, MADV_HUGEPAGE);
	for (off = 0; off < n; off += step) {
		size_t chunk = (n - off < step) ? (n - off) : step;

		if (n >= (512ULL << 20))
			printf("map pid %d %4zu/%4zu MiB\n",
			       getpid(), (off + chunk) >> 20, n >> 20);
		memset(p + off, 0xa5, chunk);
	}
	return p;
}

static double gbps(size_t bytes, double s)
{
	return s > 0 ? (bytes / s) / 1e9 : 0;
}

static void bw_one(size_t n)
{
	uint64_t *a = map_buf(n);
	uint64_t *b = map_buf(n);
	size_t i, words = n / 8;
	double t;

	t = now_s();
	for (i = 0; i < words; i++)
		a[i] = i;
	t = now_s() - t;
	printf("write %.3f GB/s\n", gbps(n, t));

	{
		volatile uint64_t sink = 0;

		t = now_s();
		for (i = 0; i < words; i++)
			sink += a[i];
		t = now_s() - t;
		(void)sink;
	}
	printf("read  %.3f GB/s\n", gbps(n, t));

	t = now_s();
	memcpy(b, a, n);
	t = now_s() - t;
	printf("copy  %.3f GB/s\n", gbps(n, t));
	munmap(a, n);
	munmap(b, n);
}

static uint64_t xorshift(uint64_t *s)
{
	uint64_t x = *s;

	x ^= x << 13;
	x ^= x >> 7;
	x ^= x << 17;
	*s = x;
	return x;
}

static double chase_ns(size_t n)
{
	size_t nodes = n / 64, i, j, k;
	uint64_t *p = map_buf(n);
	uint64_t s = 0x9e3779b97f4a7c15ULL;
	double t;
	volatile uint64_t *cur;
	const size_t loads = 1u << 20;

	for (i = 0; i < nodes; i++)
		p[i * 8] = (i + 1) % nodes;
	for (i = nodes - 1; i > 0; i--) {
		j = xorshift(&s) % (i + 1);
		k = p[i * 8];
		p[i * 8] = p[j * 8];
		p[j * 8] = k;
	}
	for (i = 0; i < nodes; i++)
		p[i * 8] = (uint64_t)(p + p[i * 8] * 8);
	cur = p;
	for (i = 0; i < 4096; i++)
		cur = (uint64_t *)*cur;
	t = now_s();
	for (i = 0; i < loads; i++)
		cur = (uint64_t *)*cur;
	t = now_s() - t;
	(void)cur;
	munmap(p, n);
	return t * 1e9 / loads;
}

static int soak(size_t n, int secs)
{
	uint64_t *p = map_buf(n);
	size_t words = n / 8, i;
	double end = now_s() + secs;
	uint64_t seed = 0x5eed0000ULL + (uint64_t)getpid();
	unsigned long loops = 0, errs = 0;

	while (now_s() < end) {
		for (i = 0; i < words; i++)
			p[i] = seed + i;
		for (i = 0; i < words; i++)
			if (p[i] != seed + i)
				errs++;
		seed++;
		loops++;
		if (loops == 1 || (loops % 20) == 0)
			printf("soak pid %d progress loops %lu errors %lu\n",
			       getpid(), loops, errs);
	}
	munmap(p, n);
	printf("soak pid %d loops %lu errors %lu\n", getpid(), loops, errs);
	return errs ? 1 : 0;
}

int main(int argc, char **argv)
{
	int jobs = 1, soak_s = 0, has_m = 0, i, st, rc = 0;
	size_t mib = 256, chase_mib = 32;

	setvbuf(stdout, NULL, _IONBF, 0);

	for (i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-j") && i + 1 < argc)
			jobs = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-s") && i + 1 < argc)
			soak_s = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-m") && i + 1 < argc) {
			mib = (size_t)atoi(argv[++i]);
			has_m = 1;
		} else {
			fprintf(stderr, "usage: %s [-j N] [-s sec] [-m MiB]\n",
				argv[0]);
			return 2;
		}
	}
	if (soak_s) {
		size_t n = (has_m ? mib : 512ull) << 20;

		for (i = 0; i < jobs; i++) {
			if (!fork())
				return soak(n, soak_s);
		}
		for (i = 0; i < jobs; i++) {
			wait(&st);
			if (!WIFEXITED(st) || WEXITSTATUS(st))
				rc = 1;
		}
		return rc;
	}
	if (jobs <= 1) {
		printf("1 proc %zu MiB\n", mib);
		bw_one(mib << 20);
		printf("lat  %.2f ns\n", chase_ns(chase_mib << 20));
		return 0;
	}
	printf("%d proc %zu MiB each\n", jobs, mib / 2);
	for (i = 0; i < jobs; i++) {
		if (!fork()) {
			bw_one((mib / 2) << 20);
			printf("lat  %.2f ns\n", chase_ns(chase_mib << 20));
			return 0;
		}
	}
	for (i = 0; i < jobs; i++)
		wait(NULL);
	return 0;
}
