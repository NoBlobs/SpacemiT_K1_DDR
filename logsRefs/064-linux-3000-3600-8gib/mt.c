// SPDX-License-Identifier: GPL-2.0-or-later
// mt MiB seconds threads: write/check patterns over the whole buffer, count wrong words; then pointer chase and bandwidth
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <sys/mman.h>
#include <time.h>
typedef uint64_t u64; static u64 *m, n; static int T; static double end_t; static u64 bad, passes; static pthread_barrier_t B; static volatile int stop; static u64 seed,H[64];
// each wrong word is read again after the pass, when the caches hold other data: right now = read error, still wrong = write error
#define NR 65536
static struct{u64 i,got;}R[NR];static u64 nr,done,rd,wr,other,byte_inv,up,down,O[8],BY[8];
static void recheck(void);
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static inline u64 pat(u64 i,u64 s,int k){u64 x;switch(k){case 0:x=i*0x9e3779b97f4a7c15ull+s;x^=x>>31;x*=0xbf58476d1ce4e5b9ull;x^=x>>29;return x;
 case 1:return (u64)&m[i];case 2:return ~(u64)&m[i];case 3:return (i&1)?~0ull:0;case 4:return (i&1)?0xaaaaaaaaaaaaaaaaull:0x5555555555555555ull;default:return 1ull<<((i+s)&63);}}
static void *w(void *a){long t=(long)a;u64 lo=n/T*t,hi=t==T-1?n:n/T*(t+1);for(;;){pthread_barrier_wait(&B);if(stop)return 0;u64 s=seed;int k=passes%6;
 for(u64 i=lo;i<hi;i++)m[i]=pat(i,s,k);__sync_synchronize();pthread_barrier_wait(&B);long o=(t+T/2)%T;u64 l=n/T*o,h=o==T-1?n:n/T*(o+1);
 for(u64 i=l;i<h;i++){u64 v=m[i],e=pat(i,s,k);if(__builtin_expect(v!=e,0)){u64 b=__sync_add_and_fetch(&bad,1);u64 x_=__sync_fetch_and_add(&nr,1);if(x_<NR){R[x_].i=i;R[x_].got=v;}for(int q=0;q<64;q++)if((v^e)>>q&1)__sync_add_and_fetch(&H[q],1);if(b<=8)printf("BAD pat %d off 0x%lx got %016lx want %016lx xor %016lx again %016lx\n",k,(long)(i*8),(long)v,(long)e,(long)(v^e),(long)*(volatile u64*)&m[i]);}}
 pthread_barrier_wait(&B);}}
static void recheck(void){u64 e_=nr<NR?nr:NR;int k=passes%6;for(;done<e_;done++){u64 i=R[done].i,g=R[done].got,e=pat(i,seed,k),a=*(volatile u64*)&m[i],x=g^e;
 if(a==e)rd++;else if(a==g)wr++;else other++;O[i&7]++;for(int b=0;b<8;b++){u64 y=x>>(8*b)&255;if(y)BY[b]++;if(y==255)byte_inv++;else for(int q=0;q<8;q++)if(y>>q&1){if(g>>(8*b+q)&1)up++;else down++;}}}
 printf("STAT passes %lu bad %lu readerr %lu writeerr %lu other %lu byteinv %lu bit0to1 %lu bit1to0 %lu word8 %lu %lu %lu %lu %lu %lu %lu %lu byte %lu %lu %lu %lu %lu %lu %lu %lu\n",(long)passes+1,(long)bad,(long)rd,(long)wr,(long)other,(long)byte_inv,(long)up,(long)down,(long)O[0],(long)O[1],(long)O[2],(long)O[3],(long)O[4],(long)O[5],(long)O[6],(long)O[7],(long)BY[0],(long)BY[1],(long)BY[2],(long)BY[3],(long)BY[4],(long)BY[5],(long)BY[6],(long)BY[7]);}
int main(int c,char**v){n=atol(v[1])*131072ull;double secs=atof(v[2]);T=atoi(v[3]);setvbuf(stdout,0,_IOLBF,0);
 m=mmap(0,n*8,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE,-1,0);if(m==MAP_FAILED){puts("NO MEMORY");return 2;}
 pthread_t p[64];pthread_barrier_init(&B,0,T+1);for(long i=0;i<T;i++)pthread_create(p+i,0,w,(void*)i);double t0=now(),l=t0;end_t=t0+secs;
 while(now()<end_t){seed=passes*0x12345678abcdefull+1;pthread_barrier_wait(&B);pthread_barrier_wait(&B);pthread_barrier_wait(&B);if(nr>done)recheck();passes++;if(now()-l>10){l=now();printf("t %.0f passes %lu bad %lu\n",l-t0,(long)passes,(long)bad);}}
 double el=now()-t0;stop=1;pthread_barrier_wait(&B);for(int i=0;i<T;i++)pthread_join(p[i],0);
 printf("RESULT MiB %s passes %lu secs %.0f bad %lu moved %.2f GB/s\n",v[1],(long)passes,el,(long)bad,passes*2.0*n*8/el/1e9);
 if(bad){printf("BITS");for(int q=0;q<64;q++)if(H[q])printf(" %d:%lu",q,(long)H[q]);puts("");}
 u64 N=(256ull<<20)/4160;N=1;while(N*2*4160<=(256ull<<20))N*=2;for(u64 i=0;i<N;i++)*(u64*)((char*)m+i*4160)=(u64)((char*)m+((i*4005+7919)&(N-1))*4160);
 u64*q=m;t0=now();for(int i=0;i<2000000;i++)q=(u64*)*q;el=now()-t0;printf("LAT %.1f ns %s\n",el*1e9/2e6,q?"":"!");return bad!=0;}
