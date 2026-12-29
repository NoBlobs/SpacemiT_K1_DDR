// SPDX-License-Identifier: GPL-3.0-or-later
// cpuload MODE FIRST N FILE: loads the cores FIRST..FIRST+N-1 until FILE exists, then prints the median rate of windows of 0.25 s
#define _GNU_SOURCE
#include "cpuload.h"
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return (x > y) - (x < y); }
int main(int c, char **a)
{
	static double w[4000]; int m = C_IDLE, n = 0; if (c < 5) return 2;
	for (int i = 0; i < C_MODES; i++) if (!strcmp(a[1], cpu_name[i])) m = i;
	if (cpu_start(atoi(a[2]), atoi(a[3]))) return 1;
	cpu_set(C_COMPUTE); cpu_set(m); printf("LOADED\n"); fflush(stdout);
	while (access(a[4], F_OK) && n < 4000) { uint64_t d = cpu_done(); double t = cpu_now(); usleep(250000); w[n++] = cpu_rate(m, cpu_done() - d, cpu_now() - t); }
	cpu_set(C_IDLE); usleep(300000); qsort(w, (size_t)n, sizeof(*w), cmp);
	printf("CPULOAD %s %d threads median %.2f min %.2f max %.2f errors %lu\n", cpu_name[m], cpu_n, w[n / 2], w[0], w[n - 1], (unsigned long)cpu_errors());
	return 0;
}
