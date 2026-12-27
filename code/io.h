/* FlashXP. Aucun descripteur physique ne sert à WriteFile.
   Les seuls registres ATA envoyés ici demandent IDENTIFY DEVICE (ECh). */
static H device(S path,U mode){return CreateFileA(path,mode,3,0,OPEN,0,0);}
static int query(H h,U ctl,void *out,U sz){
 U n=0;return DeviceIoControl(h,ctl,0,0,out,sz,&n,0)&&n>=sz;
}
static int number(H h,Number *v){return query(h,0x2d1080,v,12)&&v->type==7&&v->index<65536;}
static void prop(U node,U attr,char *s,U len){
 U type=0,n=len-2;zero(s,len);
 if(CM_Get_DevNode_Registry_PropertyA(node,attr,&type,s,&n,0)!=0||(type!=1&&type!=7))zero(s,len);
}
static void parents(Info *f,U node){
 static char id[512],ids[4096];
 U next;
 for(U i=0;i<10;i++){
  if(CM_Get_Parent(&next,node,0)!=0)return;
  node=next;zero(id,sizeof(id));
  if(CM_Get_Device_IDA(node,id,sizeof(id)-1,0))return;
  if(starts(id,"USB")||starts(id,"1394")||starts(id,"SBP2")){f->bus=7;return;}
  if(!starts(id,"PCI\\"))continue;
  for(U j=4;id[j];j++)if(id[j]=='\\'){id[j]=0;break;}
  lstrcpynA(f->pci,id,sizeof(f->pci));prop(node,3,ids,sizeof(ids));
  f->kind=classify(ids);
  prop(node,1,f->controller,sizeof(f->controller));prop(node,5,f->service,sizeof(f->service));
  return;
 }
}
static U countIDE(void){
 static char ids[4096];U count=0;
 H set=SetupDiGetClassDevsA(0,"PCI",0,6);
 if(set==BAD)return ~0u;
 for(U i=0;;i++){
  Dev dev;zero(&dev,sizeof(dev));dev.cb=sizeof(dev);
  if(!SetupDiEnumDeviceInfo(set,i,&dev)){
   if(GetLastError()!=259)count=~0u;
   break;
  }
  prop(dev.node,3,ids,sizeof(ids));
  if(classify(ids)==IDE)count++;
 }
 SetupDiDestroyDeviceInfoList(set);
 return count;
}
static void getBus(Info *f){
 static const Guid g={0x53f56307,0xb6bf,0x11d0,{0x94,0xf2,0,0xa0,0xc9,0x1e,0xfb,0x8b}};
 static Detail dt;
 H set=SetupDiGetClassDevsA(&g,0,0,0x12);
 if(set==BAD)return;
 for(U i=0;i<512;i++){
  Dev dev,iface;zero(&dev,sizeof(dev));zero(&iface,sizeof(iface));dev.cb=iface.cb=sizeof(Dev);
  if(!SetupDiEnumDeviceInterfaces(set,0,&g,i,&iface))break;
  dt.cb=5;
  if(!SetupDiGetDeviceInterfaceDetailA(set,&iface,&dt,sizeof(dt),0,&dev))continue;
  H file=device(dt.path,0);if(file==BAD)continue;
  Number v; int found=number(file,&v)&&v.index==f->disk;CloseHandle(file);
  if(found){parents(f,dev.node);break;}
 }
 SetupDiDestroyDeviceInfoList(set);
}
static void describeDisk(H file,Info *f){
 static U desc[1024];U req[3]={0},n=0;
 zero(desc,sizeof(desc));
 if(!DeviceIoControl(file,0x2d1400,req,sizeof(req),desc,sizeof(desc),&n,0)||n<36||n>sizeof(desc))return;
 f->bus=desc[7];U off=desc[4],k=0;
 if(off>=36&&off<n){
  for(;off<n&&k<sizeof(f->media)-1;off++){B c=((B*)desc)[off];if(!c)break;f->media[k++]=c>=32&&c<=126?c:' ';}
  while(k&&f->media[k-1]==' ')f->media[--k]=0;
 }
}
static void identify(Info *f,H h){
 Ata a;U n=0;zero(&a,sizeof(a));a.len=40;a.flags=2;a.transfer=512;a.timeout=6;a.offset=40;
 a.task[1]=1;a.task[5]=0xa0;
 if(f->hasAddr&&f->kind==IDE)a.task[5]|=(f->addr.id&1)<<4;
 a.task[6]=0xec;
 if(DeviceIoControl(h,0x4d02c,&a,sizeof(a),&a,sizeof(a),&n,0)){
  if(n>=552 && a.transfer==512 && !(a.task[6]&0xa9)&&decode(f,a.data)){f->source=1;return;}
  f->ataErr=13;
 }else f->ataErr=GetLastError();
 /* Compatibilité avec les anciens pilotes IDE de XP. */
 B in[32]={0};W out[264];zero(out,sizeof(out));
 in[1]=2;in[5]=1;in[6]=1;in[9]=0xa0;in[10]=0xec;
 if(f->hasAddr&&f->kind==IDE){in[12]=f->addr.id;in[9]|=(in[12]&1)<<4;}
 if(DeviceIoControl(h,0x7c088,in,sizeof(in),out,sizeof(out),&n,0)){
  if(n>=528&&out[2]==0&&decode(f,out+8)){f->source=2;return;}
  f->smartErr=13;
 }else f->smartErr=GetLastError();
 if(f->kind==IDE||f->bus==3){
  /* Ancien IOCTL IDE de XP. Pas de repli sur une commande d'écriture. */
  struct {B regs[8];U length;W words[256];} old;
  zero(&old,sizeof(old));old.length=512;old.regs[1]=1;old.regs[5]=in[9];old.regs[6]=0xec;
  if(DeviceIoControl(h,0x4d028,&old,sizeof(old),&old,sizeof(old),&n,0)){
   if(n>=524&&old.length==512&&!(old.regs[6]&0xa9)&&decode(f,old.words)){f->source=3;return;}
   f->ideErr=13;
  }else f->ideErr=GetLastError();
 }
}
static H port(const Info *f){
 char s[44];wsprintfA(s,"\\\\.\\Scsi%u:",(U)f->addr.port);
 return device(s,READ|WRITE);
}
/* Interface documentée des miniports RDC. Ne jamais sonder en mode ON. */
static int control(H h,const Info *f,U code,void *data,U length){
 static Packet p;U n=0;
 if(!active(f)||h==BAD||length>4096)return 0;
 zero(&p,sizeof(p));p.head=28;copy(p.sig,sigs[f->kind],8);
 p.timeout=30;p.cmd=code;p.len=length;p.result=0xffffffff;
 if(length)copy(p.data,data,length);
 if(!DeviceIoControl(h,0x4d008,&p,28+length,&p,28+length,&n,0)||n<28||
    p.result||p.head!=28||p.cmd!=code||!equal(p.sig,sigs[f->kind],8))return 0;
 if(length==sizeof(Trim)){
  if(n<28+length||p.len!=length)return 0;
  copy(data,p.data,length);
 }
 return 1;
}
static int status(H h,const Info *f,Trim *s){
 zero(s,sizeof(Trim));s->path=f->addr.path;s->id=f->addr.id;s->lun=f->addr.lun;
 return control(h,f,f->kind==NVME?0x1004:0x22,s,sizeof(Trim))&&s->path==f->addr.path&&
 s->id==f->addr.id&&s->lun==f->addr.lun&&s->flags<=7;
}
static int mode(H h,const Info *f,B *pattern){
 U cmd=f->kind==NVME?0x1001:0x20;
 return control(h,f,pattern?cmd:cmd+1,pattern,pattern?4096:0);
}
static int loadInfo(Info *f,char letter){
 char vol[12]="\\\\.\\C:",path[80],win[260];U spc,bps,total,fre;Number v,p;Extent ex;Addr va;
 zero(f,sizeof(*f));f->root[0]=vol[4]=letter;f->root[1]=':';f->root[2]='\\';
 f->dirty=~0u;f->disk=~0u;f->bus=~0u;f->drive=GetDriveTypeA(f->root);
 if((f->drive!=2&&f->drive!=3)||letter<'A'||letter>'Z')return 0;
 f->sys=letter=='C'||!GetWindowsDirectoryA(win,260)||letter==(win[0]&~32);
 if(!GetVolumeInformationA(f->root,0,0,&f->serial,0,0,f->fs,sizeof(f->fs)))return 0;
 if(!GetVolumeNameForVolumeMountPointA(f->root,f->guid,sizeof(f->guid)))f->guid[0]=0;
 if(GetDiskFreeSpaceA(f->root,&spc,&bps,&fre,&total)){f->sector=bps;f->cluster=spc*bps;}
 if(!GetDiskFreeSpaceExA(f->root,&f->avail,&f->capacity,0))return 0;
 H vh=device(vol,READ);if(vh==BAD)vh=device(vol,0);if(vh==BAD)return 0;
 int have=number(vh,&v);
 int single=query(vh,0x560000,&ex,sizeof(ex))&&ex.count==1;
 U dirty;if(query(vh,0x90078,&dirty,4))f->dirty=dirty;
 int av=query(vh,0x41018,&va,8)&&va.size==8;
 CloseHandle(vh);
 if(!have&&!single)return 0;
 if(single&&have&&ex.disk!=v.index)return 0;
 if(single){f->offset=ex.offset;f->size=ex.length;}
 f->unique=single&&have;f->disk=have?v.index:ex.disk;
 f->part=have&&v.part&&v.part!=~0u?v.part:0;
 wsprintfA(path,"\\\\.\\PhysicalDrive%u",f->disk);
 H ph=device(path,READ|WRITE);int rw=ph!=BAD;
 if(!rw)ph=device(path,0);
 if(ph==BAD)return 0;
 if(!number(ph,&p)||p.index!=f->disk){CloseHandle(ph);return 0;}
 describeDisk(ph,f); getBus(f);
 f->hasAddr=query(ph,0x41018,&f->addr,8)&&f->addr.size==8;
 if(f->hasAddr&&av&&!equal(&va,&f->addr,8))f->hasAddr=0;
 f->connection=f->kind&&(f->bus==1||f->bus==3||f->bus==11||f->bus==17||f->bus==0||f->bus==~0u);
 if(f->kind==IDE)f->ideCount=countIDE();
 if((f->connection&&(f->kind==IDE||f->kind==AHCI))||(!f->kind&&(f->bus==3||f->bus==11))){
  if(rw)identify(f,ph);else f->ataErr=5;
 }
 CloseHandle(ph);
 f->ok=1;
 if(f->connection&&active(f)&&f->hasAddr){
  H h=port(f);
  if(h!=BAD){f->okport=status(h,f,&f->st);CloseHandle(h);}
 }
 return 1;
}
