/* Livraison en un fichier, sans scripts de démarrage ou installation forcée. */
#include "payload.h"
static int folder(int id,char *base){
 return !SHGetFolderPathA(0,id,0,0,base)&&*base&&lstrlenA(base)<190&&base[1]==':'&&GetDriveTypeA((char[]){base[0],':','\\',0})==3;
}
static U crc(const B *d,U len){
 U c=~0u;while(len--){c^=*d++;for(int j=0;j<8;j++)c=(c>>1)^((0-(c&1))&0xedb88320u);}
 return ~c;
}
static int writeNew(S path,const void *ptr,U len){
 U n=0;H h=CreateFileA(path,WRITE,0,0,NEW,0x80,0);if(h==BAD)return 0;
 int ok=WriteFile(h,ptr,len,&n,0)&&n==len;
 if(!CloseHandle(h))ok=0;
 if(!ok)DeleteFileA(path);
 return ok;
}
static int sameFile(S a,S b){
 static B x[4096],y[4096];U n,m;int ok=0;
 H f=device(a,READ),g=device(b,READ);
 if(f!=BAD&&g!=BAD)while(ReadFile(f,x,sizeof(x),&n,0)&&ReadFile(g,y,sizeof(y),&m,0)&&m==n&&equal(x,y,n)){
  if(!n){ok=1;break;}
 }
 if(f!=BAD)CloseHandle(f);
 if(g!=BAD)CloseHandle(g);
 return ok;
}
static void install(void){
 static char base[260],folderPath[260],self[260],dest[260],msg[800];
 U ln=GetModuleFileNameA(0,self,sizeof(self));
 if(!ln||ln>=sizeof(self))return;
 S name=self;for(S p=self;*p;p++)if(*p=='\\')name=p+1;
 if(IS(name,"FlashXP.exe"))return;
 if(!folder(2,base)){alert("Menu Démarrer local introuvable. Lancement portable.");return;}
 wsprintfA(folderPath,"%s\\FlashXP 1.0",base);
 wsprintfA(dest,"%s\\FlashXP.exe",folderPath);
 U at=GetFileAttributesA(folderPath);
 if(at!=~0u){
  if(!(at&16)||(at&1024)||!sameFile(self,dest)){
   alert("Le dossier existe déjà et son contenu diffère. Lancement portable.");return;
  }
  int answer=MessageBoxA(0,"FlashXP est installé.\r\n\r\nOui     Ouvrir FlashXP\r\nNon    Désinstaller l'application\r\n\r\nLa désinstallation ne touche pas aux pilotes de stockage.",TITLE,0x23);
  if(answer==7&&ask("Retirer FlashXP du menu Démarrer ?\r\nLes rapports, les pilotes préparés et les pilotes actifs seront conservés.")){
   if(DeleteFileA(dest)){RemoveDirectoryA(folderPath);note("Application retirée du menu Démarrer.");}
   else alert("Impossible de retirer l'application. Fermer FlashXP et réessayer.");
  }
  if(answer!=6)ExitProcess(0);
  return;
 }
 wsprintfA(msg,"FlashXP 1.0   |   Windows XP 32 bits\r\n\r\nOui     Installer dans Démarrer > Programmes > FlashXP 1.0\r\nNon    Lancer le diagnostic portable sans installation\r\n\r\nAucun pilote ne sera remplacé automatiquement.\r\nRelancer cet installateur pour retirer l'application.");
 int a=MessageBoxA(0,msg,TITLE,0x123);
 if(a!=6&&a!=7)ExitProcess(0);
 if(a==7)return;
 if(!CreateDirectoryA(folderPath,0)||!CopyFileA(self,dest,1)){
  alert("Installation impossible. Lancement en mode portable.");return;
 }
 if(!sameFile(self,dest)){
  alert("Copie non vérifiée. Ne pas lancer le fichier du menu Démarrer.");return;
 }
 note("Installation vérifiée. Le diagnostic va s'ouvrir.\r\nAucun pilote de démarrage modifié.");
}
static void saveReport(void){
 char dir[260],to[260],s[400];
 if(!folder(16,dir)){alert("Bureau local inaccessible.");return;}
 for(U i=0;i<1000;i++){
  wsprintfA(to,"%s\\FlashXP-%c-%03u.txt",dir,current.root[0],i);
  if(writeNew(to,report,lstrlenA(report))){
   wsprintfA(s,"Rapport enregistré sur le Bureau\r\n\r\n%s",to);note(s);return;
  }
  if(GetLastError()!=80&&GetLastError()!=183)break;
 }
 alert("Écriture refusée sur le Bureau. Le rapport est copiable à la souris.");
}
static void stage(void){
 static char dir[260],dest[260],path[260],msg[1024],mmc[300],params[300];
 Info now;U k=current.kind;
 if(!canStage(&current)||!loadInfo(&now,current.root[0])||!same(&current,&now)||!canStage(&now))return;
 wsprintfA(msg,"Préparer %s %s pour le contrôleur suivant ?\r\n%s\r\n%s\r\n\r\n%s\r\n\r\nLe remplacement d'un pilote de démarrage peut rendre XP inaccessible. Tester sur une copie de la carte avec un moyen de restauration externe.\r\n\r\nSeuls les fichiers du pilote seront déposés sur le Bureau.",names[k],versions[k],current.controller,current.pci,
 k==IDE?"Attention, l'INF IDENT désactive les pilotes IDE Microsoft, dont atapi et pciide, pour toute la machine.":"Aucun changement du mode BIOS. Ne pas utiliser avec un contrôleur RAID.");
 if(!ask(msg))return;
 if(!folder(16,dir)){alert("Bureau local inaccessible.");return;}
 wsprintfA(dest,"%s\\FlashXP-%s-%s",dir,names[k],versions[k]);
 if(!CreateDirectoryA(dest,0)){alert("Dossier déjà présent sur le Bureau ou accès refusé. Aucun fichier remplacé.");return;}
 wsprintfA(path,"%s\\i386",dest);if(!CreateDirectoryA(path,0))goto error;
 for(U i=0;i<LEN(parts);i++){
  const Part *p=parts+i;if(p->k!=k)continue;
  wsprintfA(path,"%s\\%s",dest,p->name);
  if(crc(p->bytes,p->size)!=p->crc||!writeNew(path,p->bytes,p->size))goto error;
 }
 wsprintfA(msg,"Fichiers préparés dans\r\n%s\r\n\r\nOuvrir le Gestionnaire de périphériques ?\r\n\r\nUniquement sur un clone testé, sélectionner le contrôleur « %s », puis Mettre à jour le pilote > Disque fourni > %s.inf.\r\nNe pas choisir le lecteur de disque. Ne pas forcer une sélection incompatible.\r\n\r\nAucun changement tant que tu ne valides pas l'assistant Windows.",dest,current.controller,names[k]);
 if(ask(msg)){
  U z=GetSystemDirectoryA(dir,260);
  if(!z||z>225){alert("Ouvrir manuellement devmgmt.msc.");return;}
  wsprintfA(mmc,"%s\\mmc.exe",dir);wsprintfA(params,"\"%s\\devmgmt.msc\"",dir);
  if((P)ShellExecuteA(window,"open",mmc,params,dir,1)<=32)alert("Ouvrir manuellement devmgmt.msc.");
 }
 return;
error:
 alert("Extraction incomplète. Ne pas utiliser les fichiers de ce dossier.");
}
