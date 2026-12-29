// SPDX-License-Identifier: GPL-2.0-or-later
// bw: bandwidth with 1 and 8 threads, latency for several sizes
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <sys/mman.h>
#include <time.h>
typedef uint64_t u64; static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
#define SZ (1ull<<30)
static char *a,*b; static int T,K; static volatile u64 sink; static pthread_barrier_t B;
static void *w(void*x){long t=(long)x;size_t l=SZ/T,o=l*t;pthread_barrier_wait(&B);
 if(K==0)memset(a+o,t+1,l);else if(K==1){u64 s=0,*p=(u64*)(a+o);for(size_t i=0;i<l/8;i++)s+=p[i];sink+=s;}else memcpy(b+o,a+o,l);
 pthread_barrier_wait(&B);return 0;}
int main(void){a=mmap(0,2*SZ,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE,-1,0);b=a+SZ;const char*n[]={"write","read","copy"};
 for(T=1;T<=8;T*=8)for(K=0;K<3;K++){double best=1e9;for(int r=0;r<4;r++){pthread_t p[8];pthread_barrier_init(&B,0,T+1);for(long i=0;i<T;i++)pthread_create(p+i,0,w,(void*)i);
  pthread_barrier_wait(&B);double t=now();pthread_barrier_wait(&B);t=now()-t;for(int i=0;i<T;i++)pthread_join(p[i],0);if(t<best)best=t;}
  printf("BW %d threads %s %.2f GB/s\n",T,n[K],SZ/best/1e9);}
 for(u64 mb=4;mb<=1024;mb*=16){u64 N=mb<<14;u64 mul=0x9e3779b1;for(u64 i=0;i<N;i++)*(u64*)(a+i*64)=(u64)(a+(((i*(mul*4+1))+12345)&(N-1))*64);u64*q=(u64*)a;double t=now();for(int i=0;i<3000000;i++)q=(u64*)*q;t=now()-t;printf("LATENCY %lu MiB %.1f ns%s\n",(long)mb,t*1e9/3e6,q?"":"!");}
 return 0;}
