/* cpuload.c: cpuload clk MHZ | cpuload run SECS THREADS. CPU clock of the K1 from Linux (cpufreq must stay at 1228 MHz), and integer, double and vector work with known results */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <time.h>
#include <sched.h>
#include <sys/mman.h>
static volatile uint32_t *map(int f, uint32_t a){ void *m=mmap(0,8192,3,MAP_SHARED,f,a&~4095u); if(m==MAP_FAILED){perror("mmap");exit(2);} return (void*)((char*)m+(a&4095)); }
static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
static void pin(int c){ cpu_set_t s; CPU_ZERO(&s); CPU_SET(c,&s); sched_setaffinity(0,sizeof s,&s); }
static int mhz(void){ double t=now(); uint64_t n=300000000; __asm__ volatile("1: addi %0,%0,-1\n bnez %0,1b\n":"+r"(n)); t=now()-t; return (int)(300/t+.5); }
static int sel(volatile uint32_t *r, uint32_t s){ uint32_t v=(*r&~((1u<<13)|(1u<<12)|7))|s; *r=v; __sync_synchronize(); *r=v|1u<<12; for(int i=0;i<100000;i++) if(!(*r&1u<<12)) return 0; return 1; }
static int clk(int m){
	int f=open("/dev/mem",O_RDWR|O_SYNC); if(f<0){perror("mem");return 2;}
	volatile uint32_t *p=map(f,0xd4090124), *c0=map(f,0xd4282b8c), *c1=map(f,0xd4282b90), *pos=map(f,0xd4050010);
	printf("before: c0 %08x c1 %08x pll3 %08x %08x %08x\n",*c0,*c1,p[0],p[1],p[2]);
	if((*c0&7)==7||(*c1&7)==7){ if(sel(c0,4)|sel(c1,4)){puts("no change to 1228");return 1;} }
	if(m<=1600) { puts("at 1228"); return 0; }
	int ref=m<=1890?24:48, n=(m+ref/2)/ref; int64_t r=m-n*ref, fr=(r*(1<<23)/ref+(r<0?-1:1))/2; if(!r) fr=0;
	uint32_t s3=(uint32_t)n<<24|((uint32_t)fr&0xffffff);
	p[2]&=~(1u<<31); usleep(200); p[0]=m<=1890?0x0050cd61:m<=2066?0x0050dd62:0x0050dd63; p[2]=s3; p[2]=s3|1u<<31; __sync_synchronize();
	for(int i=0;!(*pos&1u<<29);i++) if(i>200000){puts("PLL3 not locked");return 1;}
	usleep(500); p[1]|=3; /* also PLL3/2: the way down goes through it */ usleep(50);
	if(sel(c0,1u<<13|7)|sel(c1,1u<<13|7)){puts("clock not changed");return 1;}
	printf("after: c0 %08x c1 %08x pll3 %08x\n",*c0,*c1,p[2]); return 0; }
#define N 96
struct res{ uint64_t i,d,v; };
static uint64_t bits(double x){ uint64_t u; memcpy(&u,&x,8); return u; }
static __attribute__((noinline)) struct res work(int seed){
	static __thread double a[N][N], b[N][N], c[N][N]; static __thread uint32_t w[4096]; struct res r={0};
	uint64_t x=0x9e3779b97f4a7c15ULL+seed,y=0; for(uint32_t i=0;i<300000;i++){ x^=x>>29; x*=0xbf58476d1ce4e5b9ULL; y+=x/(y>>32|1|(uint64_t)i<<8); y^=x<<7; } r.i=x^y;
	for(int i=0;i<N;i++)for(int j=0;j<N;j++){a[i][j]=1.0/(i+j+1+seed);b[i][j]=(i*7+j*3+seed)%11-5.0;c[i][j]=0;}
	for(int k=0;k<4;k++){ for(int i=0;i<N;i++)for(int l=0;l<N;l++){double t=a[i][l];for(int j=0;j<N;j++)c[i][j]+=t*b[l][j];} for(int i=0;i<N;i++)for(int j=0;j<N;j++)a[i][j]=c[i][j]/(3.0+a[i][j]*a[i][j]); }
	for(int i=0;i<N;i++)for(int j=0;j<N;j++)r.d=r.d*31+bits(a[i][j]);
	for(int i=0;i<4096;i++)w[i]=i*2654435761u+seed; for(int k=0;k<400;k++)for(int i=0;i<4096;i++)w[i]=(w[i]^(w[i]>>13))*0x5bd1e995u+k; for(int i=0;i<4096;i++)r.v=r.v*31+w[i];
	return r; }
static volatile double stopat; static struct res ref[8]; static struct cnt{ uint64_t n,bi,bd,bv; char pad[96]; } cnt[8];
static void *th(void *p){ long c=(long)p; pin(c); while(now()<stopat){ int s=cnt[c].n&7; struct res r=work(s); cnt[c].n++; cnt[c].bi+=r.i!=ref[s].i; cnt[c].bd+=r.d!=ref[s].d; cnt[c].bv+=r.v!=ref[s].v; } return 0; }
/* the same sensors as the DDR shell: soc, package, gpu, cluster 0, cluster 1 */
static volatile uint32_t *ts;
static void tinit(void){ int f=open("/dev/mem",O_RDWR|O_SYNC); if(f<0) return; volatile uint32_t *g=map(f,0xd401506c); ts=map(f,0xd4018000);
	*g=(*g|3)&~4u; ts[5]=~0u; ts[3]=(ts[3]&~0xffffffu)|0x3000ff; ts[0]=(ts[0]&~0x3c0f00u)|1u<<23|1u<<7|1u<<3|1; ts[2]|=0x1f; usleep(50000); }
static int temp(int i){ return (int)(ts[8+i/2]>>(i%2*16)&0xffff)-278; }
int main(int n,char **v){ if(n>2&&!strcmp(v[1],"clk")) return clk(atoi(v[2]));
	if(n>2&&(!strcmp(v[1],"half")||!strcmp(v[1],"pll2"))){ /* half MHZ: PLL3 at MHZ and the CPU at half of it (cpufreq at 1228); pll2 MHZ: PLL2 for the GPU, left off for Linux to turn on */
		int f=open("/dev/mem",O_RDWR|O_SYNC), h=v[1][0]=='h', m=atoi(v[2]), Q=(m+24)/48; if(f<0||m<3000||m>4000) return 2;
		volatile uint32_t *p=map(f,h?0xd4090124:0xd4090118), *c0=map(f,0xd4282b8c), *c1=map(f,0xd4282b90), *pos=map(f,0xd4050010); int64_t r=m-Q*48; uint32_t s3=(uint32_t)Q<<24|((uint32_t)(r*(1<<22)/48)&0xffffff);
		if(h&&((*c0&7)==7||(*c1&7)==7)&&(sel(c0,4)|sel(c1,4))) return 1;
		if(!h) printf("PLL2 was %08x %08x %08x\n",p[0],p[1],p[2]);
		p[2]&=~(1u<<31); usleep(200); p[0]=m<=3000?0x0050dd66:0x0050dd67; p[2]=s3&~(1u<<31); if(!h){ printf("PLL2 set %08x %08x\n",p[0],p[2]); return 0; }
		p[2]=s3|1u<<31; for(int k=0;!(*pos&1u<<29);k++) if(k>200000){puts("PLL3 not locked");return 1;}
		usleep(500); p[1]|=2; usleep(50); if(sel(c0,7)|sel(c1,7)){puts("clock not changed");return 1;} printf("PLL3 %d locked, CPU at half\n",m); return 0; }
	if(n>1&&!strcmp(v[1],"stat")){ int f=open("/dev/mem",O_RDWR|O_SYNC); volatile uint32_t *p=map(f,0xd4090118), *pos=map(f,0xd4050010), *g=map(f,0xd42828cc); printf("PLL2 %08x %08x %08x lock %d gpu %08x\n",p[0],p[1],p[2],*pos>>28&1,*g); return 0; }
	if(n>1&&(!strcmp(v[1],"save")||!strcmp(v[1],"restore"))){ /* PLL3 as Linux set it; save at 1600 MHz, restore at 1228 MHz */
		int f=open("/dev/mem",O_RDWR|O_SYNC); if(f<0) return 2; volatile uint32_t *p=map(f,0xd4090124), *c0=map(f,0xd4282b8c), *c1=map(f,0xd4282b90), *pos=map(f,0xd4050010); uint32_t a,b,c;
		if(v[1][0]=='s'){ if(!(p[2]>>31)){puts("PLL3 is off");return 1;} FILE *o=fopen("/tmp/pll3","w"); fprintf(o,"%x %x %x",p[0],p[1],p[2]); fclose(o); printf("PLL3 saved %08x %08x %08x\n",p[0],p[1],p[2]); return 0; }
		FILE *i=fopen("/tmp/pll3","r"); if(!i||fscanf(i,"%x %x %x",&a,&b,&c)!=3||(*c0&7)==7||(*c1&7)==7){puts("PLL3 not restored");return 1;}
		p[2]&=~(1u<<31); usleep(200); p[0]=a; p[2]=c&~(1u<<31); p[2]=c; for(int k=0;!(*pos&1u<<29);k++) if(k>200000){puts("PLL3 not locked");return 1;}
		usleep(500); p[1]=b; puts("PLL3 restored"); return 0; }
	if(n>1&&!strcmp(v[1],"d3on")){ /* open the gate of pll1_d3 (819.2 MHz), which Linux closes when the GPU leaves it, for the CCI */
		int f=open("/dev/mem",O_RDWR|O_SYNC); volatile uint32_t *a=map(f,0xd4051024); volatile uint32_t *p=map(f,0xd4090104); printf("PLL1 gates %08x acgr %08x",*p,*a); *p|=1u<<2; usleep(100); *a|=1u<<14; usleep(100); printf(" -> %08x %08x\n",*p,*a); return 0; }
	if(n>1&&!strcmp(v[1],"ref")){ for(int s=0;s<8;s++){struct res r=work(s);printf("%016lx %016lx %016lx\n",r.i,r.d,r.v);} return 0; }
	if(n>2&&!strcmp(v[1],"mon")){ int m[5]={0}; double t0=now(),e=t0+atoi(v[2]),nx=t0; tinit(); if(!ts) return 2; /* watch; at 90 C back to 1228 MHz and stop the build */
		while(now()<e){ for(int i=0;i<5;i++){int x=temp(i); if(x>m[i])m[i]=x;}
			if(m[1]>=90||m[2]>=90||m[3]>=90||m[4]>=90){ puts("HOT, stopped at 90 C"); fflush(stdout); clk(1228); return system("pkill gccloop.sh; pkill make; pkill ocl; pkill tgv; pkill mt"); }
			if(now()>=nx){printf("T %4.0f s: soc %d package %d gpu %d cluster0 %d cluster1 %d PEAK %d %d %d %d %d\n",now()-t0,temp(0),temp(1),temp(2),temp(3),temp(4),m[0],m[1],m[2],m[3],m[4]);fflush(stdout);nx+=30;} usleep(1000000); }
		return 0; }
	if(n<5||strcmp(v[1],"run")) return 2; FILE *f=fopen(v[4],"r"); if(!f) return 2; for(int s=0;s<8;s++) if(fscanf(f,"%lx %lx %lx",&ref[s].i,&ref[s].d,&ref[s].v)!=3) return 2;
	int t=atoi(v[3]); for(int c=0;c<t;c+=4){ pin(c); printf("core %d ",c); int a=mhz(); printf("loop %d M/s\n",a); }
	stopat=now()+atoi(v[2]); pthread_t h[8]; for(long i=0;i<t;i++) pthread_create(&h[i],0,th,(void*)i); tinit(); if(ts){ int m[5]={0}, hot=0; double t0=now(), nx=t0; while(now()<stopat){ for(int i=0;i<5;i++){int x=temp(i); if(x>m[i])m[i]=x;}
			if(m[3]>=90||m[4]>=90||m[1]>=90){hot=1;stopat=0;break;}
			if(now()>=nx){printf("T %3.0f s: soc %d package %d gpu %d cluster0 %d cluster1 %d\n",now()-t0,temp(0),temp(1),temp(2),temp(3),temp(4));fflush(stdout);nx+=10;} usleep(1000000); }
		printf("PEAK under load: soc %d package %d gpu %d cluster0 %d cluster1 %d%s\n",m[0],m[1],m[2],m[3],m[4],hot?" STOPPED AT 90 C":""); }
	for(int i=0;i<t;i++) pthread_join(h[i],0);
	uint64_t w=0,bi=0,bd=0,bv=0; for(int i=0;i<t;i++){w+=cnt[i].n;bi+=cnt[i].bi;bd+=cnt[i].bd;bv+=cnt[i].bv; if(cnt[i].bi|cnt[i].bd|cnt[i].bv) printf("core %d wrong: int %lu double %lu vector %lu\n",i,cnt[i].bi,cnt[i].bd,cnt[i].bv);}
	printf("CPULOAD rounds %lu wrong int %lu double %lu vector %lu\n",w,bi,bd,bv); return 0; }
