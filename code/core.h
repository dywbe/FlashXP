/* FlashXP, GPL-3.0-only. Evaluation conservatrice, aucune E/S ici. */
enum {OTHER,IDE,AHCI,NVME};
enum {UNKNOWN,NO,YES};
static const S names[]={"Inconnu","IDENT","AHCINT","NVMEWIN"};
static const S sigs[]={"","IDENT   ","AHCINT  ","NVMEWIN "};
static const S versions[]={"","1.3","1.8","3.6"};
typedef struct {
 char root[4],fs[32],guid[80],name[82],fw[16],controller[160],pci[160],service[64],media[112];
 U sys,drive,disk,serial,bus,connection,kind,dirty,unique,sector,cluster,ideCount,part,ok,hasAddr,okport;
 U trim,lba48,dma,valid,cf,smart,source,ataErr,smartErr,ideErr,word169,word83,word88,word0;
 Q offset,size,capacity,avail;
 Addr addr;
 Trim st;
} Info;
static void zero(void *a,U n){B *p=a;while(n--)*p++=0;}
static void copy(void *a,const void *b,U n){B *p=a;const B*q=b;while(n--)*p++=*q++;}
static int equal(const void *a,const void *b,U n){const B*p=a,*q=b;while(n--)if(*p++!=*q++)return 0;return 1;}
static int starts(S s,S pre){
 while(*pre){char c=*s++,d=*pre++;if(c>='a'&&c<='z')c-=32;if(c!=d)return 0;}return 1;
}
static U classify(S ids){
 for(;*ids;ids+=lstrlenA(ids)+1){
  if(starts(ids,"PCI\\CC_0101"))return IDE;
  if(IS(ids,"PCI\\CC_010601"))return AHCI;
  if(IS(ids,"PCI\\CC_010802"))return NVME;
 }
 return OTHER;
}
static void unpack(char *buf,const W *id,U n){
 U i,k=0;for(i=0;i<n;i++){B c=(i&1)?id[i/2]:id[i/2]>>8;
 if(c>32&&c<127)buf[k++]=c;else if(k&&buf[k-1]!=' ')buf[k++]=' ';}
 if(k&&buf[k-1]==' ')k--;
 buf[k]=0;
}
static int decode(Info *f,const W *id){
 U sum=0;char model[41];
 if(!id[0]||id[0]==0xffff||((id[0]&0x8000)&&id[0]!=0x848a&&id[0]!=0x844a))return 0;
 if((id[255]&255)==0xa5){for(U i=0;i<256;i++)sum+=id[i]+(id[i]>>8);if(sum&255)return 0;}
 unpack(model,id+27,40);
 if(!*model || !(id[49]&512)||id[49]==0xffff)return 0;
 lstrcpynA(f->name,model,41);unpack(f->fw,id+23,8);
 f->valid=1; f->word169=id[169];f->word83=id[83];f->word88=id[88];f->word0=id[0];
 f->cf=id[0]==0x848a||id[0]==0x844a||((id[83]&0xc004)==0x4004);
 f->smart=(id[82]!=0xffff && (id[82]&1));
 f->lba48=(id[83]&0xc400)==0x4400 && (id[100]|id[101]|id[102]|id[103]) && id[103]==0;
 f->dma=!!(id[49]&256);
 f->trim=id[169]==0xffff?UNKNOWN:((id[169]&1)?YES:NO);
 return 1;
}
static int active(const Info *f){return f->kind && IS(f->service,names[f->kind]);}
static int supported(const Info *f){
 return f->kind==NVME || ((f->kind==IDE||f->kind==AHCI)&&f->valid&&f->trim==YES&&f->lba48&&f->dma);
}
static U reserve(const Info *f){
 U m=(U)(f->capacity>>23),floor=f->sys?2048:512;
 return m<floor?floor:m;
}
static U budget(const Info *f){
 U m=(U)(f->avail>>20),r=reserve(f);return m>r+2?m-r-2:0;
}
static int compatible(const Info *f){
 return f->ok&&f->connection&&f->unique&&(f->drive==3||(f->drive==2&&f->cf&&f->kind==IDE))&&f->part&&f->sector==512&&
  f->size&&f->offset+f->size>f->offset&&f->offset+f->size<=((Q)2<<40)&&
  f->capacity&&f->capacity<=f->size&&f->avail<=f->capacity&&f->cluster&&
  f->cluster<=65536&&!(f->cluster&(f->cluster-1))&&f->dirty==0&&
  (IS(f->fs,"NTFS")||IS(f->fs,"FAT32")||IS(f->fs,"FAT"))&&
  starts(f->guid,"\\\\?\\VOLUME{")&&supported(f);
}
static int canStage(const Info *f){
 return compatible(f)&&!active(f)&&(f->kind!=IDE||f->ideCount==1);
}
static int ready(const Info *f){
 return compatible(f)&&active(f)&&f->hasAddr&&f->okport&&f->st.flags==3&&
     f->st.block==512&&budget(f)>0;
}
static int same(const Info *a,const Info *b){
 return a->disk==b->disk&&a->serial==b->serial&&a->offset==b->offset&&a->size==b->size&&
 a->ideCount==b->ideCount&&a->kind==b->kind&&IS(a->guid,b->guid)&&IS(a->service,b->service)&&IS(a->pci,b->pci)&&
 IS(a->name,b->name)&&IS(a->media,b->media)&&equal(&a->addr,&b->addr,8);
}
static int counter(const Trim *s,U m){
 return s->flags==7&&s->block==512&&!s->writeL&&!s->writeH&&s->trimL==(m<<20)&&s->trimH==(m>>12);
}
