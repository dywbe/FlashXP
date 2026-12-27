/* Simulation du système de fichiers de l'installateur, entièrement en RAM. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <assert.h>
#include <stdarg.h>
#include <setjmp.h>
#define MOCK
#include "win32.h"
#include "core.h"
static Info current;
static H window;
static char report[128]="FlashXP - test";
static int accepted,choice,installed,created,removed,notes,alerts,staged,folders,shell,fail;
static int where[3];
static jmp_buf point;
#define TITLE "FlashXP Test"
static void alert(S s){alerts++;}
static int ask(S s){return accepted;}
static void note(S s){notes++;}
static H device(S name,U flags){
 assert(flags==READ);if(strstr(name,"Installer.exe")){where[1]=0;return (H)1;}
 assert(strstr(name,"FlashXP.exe"));where[2]=0;return (H)2;
}
static int loadInfo(Info *f,char c){*f=current;return 1;}
#include "setup.h"
int lstrcmpiA(S a,S b){return strcasecmp(a,b);}
int lstrlenA(S a){return strlen(a);}
int wsprintfA(char *b,S s,...){va_list v;va_start(v,s);int k=vsprintf(b,s,v);va_end(v);return k;}
void ExitProcess(U code){assert(code==0);longjmp(point,1);}
U GetLastError(void){return 5;}
U GetDriveTypeA(S x){return 3;}
U GetModuleFileNameA(H h,char*b,U z){strcpy(b,"D:\\Installer.exe");return strlen(b);}
int SHGetFolderPathA(H h,int id,H tk,U a,char*b){strcpy(b,id==2?"C:\\Menu":"C:\\Bureau");return 0;}
U GetFileAttributesA(S s){return installed?16:~0u;}
int MessageBoxA(H h,S s,S t,U f){return choice;}
int CreateDirectoryA(S name,H x){folders++;return 1;}
int CopyFileA(S a,S b,int exclusive){assert(exclusive&&!installed&&IS(b,"C:\\Menu\\FlashXP 1.0\\FlashXP.exe"));created++;installed=1;return 1;}
int DeleteFileA(S file){assert(installed&&IS(file,"C:\\Menu\\FlashXP 1.0\\FlashXP.exe"));removed++;installed=0;return 1;}
int RemoveDirectoryA(S path){assert(IS(path,"C:\\Menu\\FlashXP 1.0"));return 1;}
int ReadFile(H f,void *b,U z,U *n,H x){
 assert(f==(H)1||f==(H)2);int i=(int)(P)f;*n=where[i]++==0?z:0;
 memset(b,fail&&i==2?7:4,*n);return 1;
}
int WriteFile(H f,const void *p,U n,U *nr,H x){assert(f==(H)3);staged++;*nr=n;return 1;}
H CreateFileA(S s,U a,U share,H attr,U type,U flags,H tmp){assert(starts(s,"C:\\BUREAU\\FLASHXP-")&&type==NEW&&a==WRITE&&!share);return (H)3;}
int CloseHandle(H h){return 1;}
U GetSystemDirectoryA(char*dir,U z){strcpy(dir,"C:\\WINDOWS\\system32");return strlen(dir);}
H ShellExecuteA(H h,S x,S file,S params,S dir,int show){
 assert(IS(file,"C:\\WINDOWS\\system32\\mmc.exe")&&IS(params,"\"C:\\WINDOWS\\system32\\devmgmt.msc\""));shell++;return (H)34;
}
static void setupRun(void){if(!setjmp(point))install();}
int main(void){
 choice=7;setupRun();assert(!installed&&!created&&!folders);
 choice=6;setupRun();assert(installed&&created==1&&notes==1&&!alerts);
 choice=6;setupRun();assert(installed&&created==1&&removed==0);
 choice=7;accepted=0;setupRun();assert(installed&&!removed);
 fail=1;accepted=1;setupRun();assert(installed&&!removed&&alerts==1);
 fail=0;setupRun();assert(!installed&&removed==1);
 current.kind=IDE;current.ok=current.unique=current.connection=current.part=current.ideCount=1;
 current.sector=512;current.drive=3;current.cluster=4096;current.capacity=current.size=100*MiB;
 current.valid=current.lba48=current.dma=1;strcpy(current.guid,"\\\\?\\Volume{ABC}\\");strcpy(current.fs,"NTFS");strcpy(current.root,"C:\\");
 current.trim=NO;stage();assert(!staged&&!shell);
 current.trim=YES;accepted=0;stage();assert(!staged&&!shell);
 accepted=1;for(int k=1;k<=3;k++){current.kind=k;stage();assert(shell==k&&staged==5*k);}
 saveReport();assert(staged==16&&alerts==1);
 puts("12 setup, extraction and report simulations passed");
}
