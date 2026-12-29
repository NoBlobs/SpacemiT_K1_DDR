// reglat: time of one uncached 32-bit read of two registers without side effects: APMU ACLK_CLK_CTRL and the GPU's CORE_ID (GPU must be on), and the gates of the bus clock sources
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <time.h>
#include <sys/mman.h>
int main(){int f=open("/dev/mem",O_RDONLY|O_SYNC);const struct{const char*n;long p;int o;}t[]={{"APMU",0xd4282000,0xb88},{"GPU",0xcac00000,0x20}};
 volatile uint32_t*g=mmap(0,4096,1,MAP_SHARED,f,0xd4051000);if(g!=MAP_FAILED)printf("REG gates 307p2 %d 245p76 %d\n",g[9]>>13&1,g[9]>>18&1);
 for(int i=0;i<2;i++){volatile uint32_t*m=mmap(0,4096,1,MAP_SHARED,f,t[i].p);if(m==MAP_FAILED){printf("REG %s not mapped\n",t[i].n);continue;}
  double b=1e9;uint32_t v=0;for(int r=0;r<9;r++){struct timespec x,y;clock_gettime(1,&x);for(int k=0;k<20000;k++)v=m[t[i].o/4];clock_gettime(1,&y);double d=((y.tv_sec-x.tv_sec)*1e9+y.tv_nsec-x.tv_nsec)/20000;if(d<b)b=d;}
  printf("REG %s %08x %.1f ns\n",t[i].n,v,b);}}
