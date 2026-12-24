#include <stdio.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
static int run(char *const a[]){int st;pid_t p=fork();
	if(!p){execv(a[0],a);_exit(127);} waitpid(p,&st,0);return st;}
static void cat(const char*f,int n){char b[512];FILE*h=fopen(f,"r");
	printf("--- %s\n",f);while(h&&n--&&fgets(b,sizeof b,h))fputs(b,stdout);if(h)fclose(h);}
int main(void){
	static char *t[][9]={
	{"/membench","-j","1","-m","256","-s","5",0},
	{"/membench","-j","4","-m","256","-s","10",0},
	{"/membench","-j","1","-m","2048","-s","10",0},
	{"/membench","-j","4","-m","512","-s","15",0}};
	setvbuf(stdout,0,_IONBF,0);
	mkdir("/proc",0755);mkdir("/sys",0755);mkdir("/dev",0755);
	mount("proc","/proc","proc",0,0);mount("sysfs","/sys","sysfs",0,0);
	mount("devtmpfs","/dev","devtmpfs",0,0);
	printf("K1SOAK: start\n");cat("/proc/version",1);cat("/proc/meminfo",3);
	for(int i=0;i<4;i++){printf("K1SOAK: test %d: -j %s -m %s\n",i,t[i][2],t[i][4]);
		printf("K1SOAK: test %d status 0x%x\n",i,run(t[i]));}
	printf("K1SOAK: DONE\n");for(;;)pause();}
