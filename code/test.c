/* Simulation mémoire. Aucune E/S de stockage réelle. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <assert.h>
#include <stdarg.h>
#define MOCK
#include "win32.h"
#include "core.h"
#include "io.h"
#include "report.h"
#include "trim.h"
static int route,fail,on,scans,loads,filesOpen,writes,wasOff,oncalls,cases;
static U fst;
static W id[256];
static char pciIDs[256];
static S service;
static U remaining;
static void init(int kind){
 route=kind; service=names[kind]; fail=on=scans=loads=filesOpen=writes=wasOff=oncalls=0; cancelled=0;
 remaining=4104;
 memset(id,0,sizeof(id));id[0]=0x848a;id[49]=768;id[83]=0x4400;id[101]=920;id[169]=1;
 S s="APACER CF 32GB";for(int i=0;s[i];i++)id[27+i/2]|=(W)s[i]<<((1-i%2)*8);
 zero(pciIDs,sizeof(pciIDs));strcpy(pciIDs,kind==IDE?"PCI\\CC_01018A":kind==AHCI?"PCI\\CC_010601":"PCI\\CC_010802");
}
int lstrcmpiA(S a,S b){return strcasecmp(a,b);}
int lstrlenA(S a){return strlen(a);}
char *lstrcpynA(char*d,S s,int n){snprintf(d,n,"%s",s);return d;}
int wsprintfA(char *b,S s,...){va_list v;va_start(v,s);int k=vsprintf(b,s,v);va_end(v);return k;}
U GetLastError(void){return 259;}
U GetDriveTypeA(S x){return fail==30?2:3;}
U GetWindowsDirectoryA(char*x,U n){strcpy(x,"C:\\WINDOWS");return 10;}
int GetVolumeInformationA(S x,char*a,U n,U*ser,U*b,U*c,char*fs,U fsn){*ser=123;strcpy(fs,fail==12?"EXT":fail==32?"FAT32":"NTFS");return 1;}
int GetVolumeNameForVolumeMountPointA(S root,char*g,U n){strcpy(g,"\\\\?\\Volume{abc}\\");return fail!=14;}
int GetDiskFreeSpaceA(S s,U*c,U*b,U*f,U*t){*b=fail==13?4096:512;*c=8;return 1;}
int GetDiskFreeSpaceExA(S s,Q*l,Q*t,Q*f){*l=(Q)(fail==17&&writes?500:remaining-writes)<<20;*t=(Q)32<<30;return 1;}
H SetupDiGetClassDevsA(const Guid*a,S x,H h,U flags){if(flags==6)return (H)8;assert(flags==18&&a->a==0x53f56307);return (H)9;}
int SetupDiEnumDeviceInfo(H set,U i,Dev*d){d->node=1;return i<(fail==40?2:1);}
int SetupDiEnumDeviceInterfaces(H a,Dev*b,const Guid*g,U i,Dev*d){return i==0;}
int SetupDiGetDeviceInterfaceDetailA(H a,Dev*b,Detail*d,U z,U*j,Dev*e){assert(d->cb==5);strcpy(d->path,"disk");e->node=3;return 1;}
int SetupDiDestroyDeviceInfoList(H h){return 1;}
U CM_Get_Parent(U*n,U a,U b){*n=a-1;return 0;}
U CM_Get_Device_IDA(U n,char *s,U z,U q){strcpy(s,n==2?"PCIIDE\\IDEChannel\\4":fail==15?"USBSTOR\\USB":"PCI\\VEN_8086&DEV_1234\\UNIQUE");return 0;}
U CM_Get_DevNode_Registry_PropertyA(U n,U a,U*t,void*b,U*len,U z){*t=a==3?7:1;strcpy(b,a==1?"Intel":a==3?pciIDs:service);return 0;}
H CreateFileA(S name,U access,U share,H attr,U type,U flags,H tmpl){
 if(type==NEW){assert(on&&share==0&&access==(WRITE|0x10000)&&flags==0xa4000080);
  assert(starts(name,"\\\\?\\VOLUME{ABC}\\FX"));
  if(fail==8)return BAD;
  filesOpen++;return (H)10;
 }
 assert(type==OPEN);if(IS(name,"disk"))return (H)3;
 if(IS(name,"\\\\.\\PhysicalDrive2"))return (H)2;
 if(IS(name,"\\\\.\\C:"))return (H)1;
 if(IS(name,"\\\\.\\Scsi4:"))return (H)4;
 assert(0);return BAD;
}
int GetFileInformationByHandle(H h,Finfo*t){assert(h==(H)10);zero(t,sizeof(*t));t->rest[6]=fail==20?234:123;t->attr=fail==7?0x800:0;return 1;}
int CloseHandle(H f){if(f==(H)10)filesOpen--;return 1;}
H VirtualAlloc(H a,U n,U b,U c){return calloc(1,n);}
int VirtualFree(H a,U b,U c){free(a);return 1;}
B SystemFunction036(void*d,U n){for(U i=0;i<n;i++)((B*)d)[i]=(i*7+(i>>7));return fail!=22;}
static B pattern[512];
int WriteFile(H f,const void*d,U n,U*out,H a){
 assert(on&&f==(H)10&&n==MiB);
 assert(!memcmp(pattern,d,512)&&!memcmp(pattern,(const B*)d+n-512,512));writes++;
 *out=fail==6?n-1:n;return 1;
}
int DeviceIoControl(H h,U code,void *in,U ins,void *out,U n,U *nr,H ov){
 *nr=n;
 if(code==0x2d1080){Number v={7,h==(H)1&&fail==3?1:2,1};memcpy(out,&v,sizeof(v));return 1;}
 if(code==0x560000){Extent e={fail==4?2:1,0,2,0,MiB,(Q)32<<30};memcpy(out,&e,sizeof(e));return 1;}
 if(code==0x90078){*(U*)out=fail==5?1:0;return 1;}
 if(code==0x41018){Addr a={8,4,0,1,0};memcpy(out,&a,8);return fail!=16;}
 if(code==0x2d1400){U *v=out;v[7]=fail==15?7:3;v[4]=64;strcpy((char*)out+64,"CompactFlash");return 1;}
 if(code==0x4d02c){
  Ata*p=out;assert(route!=NVME&&p->task[6]==0xec&&p->flags==2);scans++;if(fail==1||fail==2||fail==41)return 0;
  p->task[6]=0x50;memcpy(p->data,id,512);return 1;
 }
 if(code==0x7c088){assert(((B*)in)[10]==0xec);if(fail==2||fail==41)return 0;memcpy((B*)out+16,id,512);return 1;}
 if(code==0x4d028){assert(((B*)in)[6]==0xec);if(fail!=41)return 0;memcpy((B*)out+12,id,512);((B*)out)[6]=0x50;return 1;}
 assert(h==(H)4&&code==0x4d008);
 Packet*p=out;assert(!memcmp(p->sig,sigs[route],8));p->result=0;
 if(p->cmd==(route==NVME?0x1004:0x22)){
  Trim s={0,1,0,on?7:3,512,(U)writes*MiB,0,0,0};
  if(fail==9&&writes)s.writeL=MiB;
  if(fail==10&&writes)s.trimL=0;
  if(fail==11)s.flags=1;
  if(fail==18)s.flags=7;
  if(fail==19)*nr=0;
  if(fail==21&&on)s.block=4096;
  if(fail==23&&writes)s.id=0;
  memcpy(p->data,&s,sizeof(s));loads++;return 1;
 }
 if(p->cmd==(route==NVME?0x1001:0x20)){assert(!on&&p->len==4096);memcpy(pattern,p->data,512);on=1;oncalls++;return 1;}
 assert(p->cmd==(route==NVME?0x1002:0x21));on=0;wasOff++;return fail!=24;
}
static void progress(U n,U max){if(fail==25&&n==1)cancelled=1;}
static void check(int k,int fault,int ok,int count){
 init(k);fail=fault;Info f;
 loadInfo(&f,'C');describe(&f);assert(strstr(report,"UNIQUE")==NULL);
 assert(!writes&&!on&&!oncalls);
 S err=perform(&f,0);
 if((err==NULL)!=ok||writes!=count)fprintf(stderr,"fault=%d %s\n%s\n",fault,err?err:"success",report);
 assert((err==NULL)==ok&&writes==count&&wasOff==oncalls&&on==0&&!filesOpen);
 if(ok)assert(done==6);
 if(fail==24)assert(offFailed);
 cases++;
}
int main(void){
 for(int i=1;i<=3;i++)check(i,0,1,6);
 check(IDE,41,1,6);check(IDE,1,1,6);check(IDE,30,1,6);check(IDE,32,1,6);
 int failures[]={2,3,4,5,7,8,11,12,13,14,15,16,18,19,20,21,22};
 for(unsigned i=0;i<LEN(failures);i++)check(IDE,failures[i],0,0);
 int stops[]={6,9,10,17,23,25};
 for(unsigned i=0;i<LEN(stops);i++)check(IDE,stops[i],0,1);
 check(IDE,24,0,6);
 Info f,g;init(IDE);service="atapi";assert(loadInfo(&f,'C')&&compatible(&f)&&!ready(&f)&&!loads);cases++;
 assert(canStage(&f));fail=40;assert(loadInfo(&f,'C')&&!canStage(&f)&&f.ideCount==2);fail=0;cases++;
 id[169]=0;assert(loadInfo(&f,'C')&&f.trim==NO&&!compatible(&f));cases++;
 id[169]=0xffff;assert(loadInfo(&f,'C')&&f.trim==UNKNOWN&&!ready(&f));cases++;
 id[169]=1;id[83]=4;assert(loadInfo(&f,'C')&&f.trim==YES&&!supported(&f));cases++;
 id[255]=0xa5;assert(loadInfo(&f,'C')&&!f.valid);cases++;
 init(IDE);remaining=4098;assert(loadInfo(&f,'C')&&!budget(&f)&&!ready(&f));cases++;
 init(IDE);assert(loadInfo(&f,'C')&&f.cf&&IS(f.name,"Apacer CF 32GB")&&ready(&f)&&!perform(&f,1)&&done==1&&writes==1&&wasOff==1);cases++;
 g=f;g.serial++;assert(!same(&g,&f)&&same(&f,&f));cases++;
 init(IDE);remaining=5500;assert(loadInfo(&f,'C')&&!perform(&f,0)&&done==1402&&!filesOpen);cases++;
 Trim t={0,0,0,7,512,0,1,0,0};assert(counter(&t,4096)&&!counter(&t,4095));cases++;
 printf("%d scenarios passed\n",cases);
 return 0;
}
