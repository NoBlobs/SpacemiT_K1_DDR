// SPDX-License-Identifier: GPL-3.0-or-later
// cpuset MODE CORES FILE: one thread on each core of CORES (as 2,3,6) reads or writes memory until FILE exists; prints the mean rate, total and per cluster
#define _GNU_SOURCE
#include "cpuload.h"
int main(int c, char **a)
{
	int m = C_READ; double t; uint64_t k[2] = { 0, 0 }; if (c < 4) return 2;
	if (!strcmp(a[1], "write")) m = C_WRITE;
	for (char *p = strtok(a[2], ","); p && cpu_n < 8; p = strtok(NULL, ",")) {
		struct cpu_thread *x = &cpu_t[cpu_n++]; char *q = mmap(NULL, 2 * C_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); if (q == MAP_FAILED) return 1;
		x->cpu = atoi(p); x->rd = (uint64_t *)q; x->wr = (uint64_t *)(q + C_SIZE); x->seen = -1; if (pthread_create(&x->t, NULL, cpu_main, x)) return 1;
	}
	cpu_set(C_COMPUTE); cpu_set(m); for (int i = 0; i < cpu_n; i++) cpu_t[i].done = 0;
	t = cpu_now(); printf("LOADED\n"); fflush(stdout); while (access(a[3], F_OK)) usleep(20000);
	t = cpu_now() - t; for (int i = 0; i < cpu_n; i++) k[cpu_t[i].cpu / 4] += cpu_t[i].done; cpu_set(C_IDLE);
	printf("%d cores %.2f GB/s cluster0 %.2f cluster1 %.2f errors %lu\n", cpu_n, (double)(k[0] + k[1]) / 1e9 / t, (double)k[0] / 1e9 / t, (double)k[1] / 1e9 / t, (unsigned long)cpu_errors());
	return 0;
}
