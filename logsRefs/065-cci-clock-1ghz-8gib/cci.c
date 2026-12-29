// SPDX-License-Identifier: GPL-2.0-or-later
// cci wSECS: start the SoC watchdog again with this time
// cci a0|a1: bus clock pmua_aclk (APMU 0x388, bit 0 source, bits 2:1 divider-1, bit 4 applies it) 245.76 or 307.2
// cci [source]: show or change the source of the CCI-550 clock (APMU 0x300, bits 1:0, bit 12 applies it). 0 491.52, 1 614.4, 2 819.2, 3 PLL2/3
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
typedef volatile uint32_t V;static int f;static V*mp(long a){V*p=mmap(0,4096,3,MAP_SHARED,f,a);if(p==MAP_FAILED){perror("CCI map");exit(1);}return p;}
static void wd(V*w,int o,uint32_t x){w[0xb0/4]=0xbaba;w[0xb4/4]=0xeb10;w[o/4]=x;}
int main(int c,char**v){f=open("/dev/mem",O_RDWR|O_SYNC);if(f<0){perror("CCI mem");return 1;}
 if(c>1&&v[1][0]=='w'){V*w=mp(0xd4080000);wd(w,0xb8,0);wd(w,0xc0,0);wd(w,0xbc,atoi(v[1]+1)*256);wd(w,0xb8,3);wd(w,0xc8,1);printf("WDT %s s\n",v[1]+1);return 0;}
 V*r=mp(0xd4282000)+0xb00/4,*mpmu=mp(0xd4050000),*acgr=mp(0xd4051000)+0x24/4,*pll=mp(0xd4090000)+0x118/4;const double p[]={491.52,614.4,819.2,1000};
 V*b=mp(0xd4282000)+0xb88/4;if(c>1&&v[1][0]=='a'){int x=v[1][1]=='1';uint32_t n=(*b&~0x17u)|x;*b=n;*b=n|1<<4;int i=0;while((*b>>4&1)&&i++<20000)usleep(1);}
 else if(c>1){int x=atoi(v[1]);if(x<0||x>3)return 1;const int gate[]={21,15,14};
  if(x<3&&!(*acgr>>gate[x]&1)){printf("CCI refused, source off: acgr %08x\n",*acgr);return 1;}
  if(x==3){printf("PLL2 before %08x %08x %08x lock %d\n",pll[0],pll[1],pll[2],mpmu[4]>>28&1);
   if(!(pll[2]>>31)){pll[0]=0x0050dd66;pll[2]=0x3fe00000;usleep(10);pll[2]=0xbfe00000;}
   int i=0;while(!(mpmu[4]>>28&1)&&i++<2000)usleep(1);if(!(pll[1]&4)){pll[1]|=4;usleep(10);}
   if(!(mpmu[4]>>28&1)||pll[0]!=0x0050dd66||pll[2]!=0xbfe00000||!(pll[1]&4)){printf("CCI refused, PLL2 %08x %08x %08x lock %d\n",pll[0],pll[1],pll[2],mpmu[4]>>28&1);return 1;}}
  uint32_t n=(*r&~0x1703u)|x;*r=n;*r=n|1<<12;int i=0;while((*r>>12&1)&&i++<20000)usleep(1);if(*r>>12&1){printf("CCI change did not end %08x\n",*r);return 1;}}
 uint32_t n=*r;printf("CCI reg %08x source MHz %.2f aclk reg %08x MHz %.2f\n",n,p[n&3],*b,(*b&1?307.2:245.76)/((*b>>1&3)+1));return 0;}
