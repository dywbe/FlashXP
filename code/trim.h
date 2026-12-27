/* Accès uniquement aux fichiers créés par ce processus. L'adaptateur doit
   confirmer la totalité des octets de chaque demande avant la suivante. */
static volatile U cancelled;
static U done,limit;
static int offFailed;
static H files[2048];
static U fileCount;
static void progress(U n,U max);
static int spaceOK(const Info *f){
 Q left,total;
 return GetDiskFreeSpaceExA(f->guid,&left,&total,0)&&total==f->capacity&&
   (left>>20)>reserve(f)+2;
}
static S perform(const Info *f,int test){
 Trim s;H h=BAD,cur=BAD; B *buf=0;S error=0;U n=0,attempt=0,tag=0;
 char path[144];Finfo file;
 done=0;fileCount=0;offFailed=0;
 if(!ready(f))return "Prérequis incomplets.";
 limit=test?1:budget(f);
 if(!limit||limit>LEN(files)*1024)return "Volume hors limites.";
 h=port(f);
 if(h==BAD)return "Accès au contrôleur impossible.";
 if(!status(h,f,&s)||s.flags!=3||s.block!=512){error="Contrôleur indisponible ou occupé.";goto end;}
 buf=VirtualAlloc(0,MiB,0x3000,4);
 if(!buf||!SystemFunction036(buf,512)||!SystemFunction036(&tag,4)||equal(buf,buf+256,256)){
  error="Impossible de générer un motif distinct.";goto end;
 }
 for(U i=512;i<MiB;i++)buf[i]=buf[i&511];
 if(!spaceOK(f)||cancelled){error="Opération annulée ou réserve atteinte.";goto end;}
 attempt=1;
 if(!mode(h,f,buf)||!status(h,f,&s)||!counter(&s,0)){
  error="Le pilote ne confirme pas le démarrage du TRIM.";goto end;
 }
 while(done<limit){
  if(cancelled){error="Arrêt demandé.";break;}
  if(!spaceOK(f)){error="Réserve atteinte ou espace libre inconnu.";break;}
  if(!(done&1023)){
   if(fileCount>=LEN(files)){error="Nombre maximal de fichiers atteint.";break;}
   wsprintfA(path,"%sFX%06X.TMP",f->guid,(tag+fileCount)&0xffffff);
   /* CREATE_NEW, partage nul, WRITE_THROUGH | NO_BUFFERING | DELETE_ON_CLOSE. */
   cur=CreateFileA(path,WRITE|0x10000,0,0,NEW,0xa4000080u,0);
   if(cur==BAD){error="Création du fichier temporaire refusée.";break;}
   files[fileCount++]=cur;
   if(!GetFileInformationByHandle(cur,&file)||file.rest[6]!=f->serial||
      (file.attr&(0x4000|0x800|0x400|0x200|0x10))){
    error="Fichier compressé, chiffré, spécial ou volume différent.";break;
   }
  }
  if(!WriteFile(cur,buf,MiB,&n,0)||n!=MiB){error="Échec du transfert temporaire.";break;}
  if(!status(h,f,&s)||!counter(&s,done+1)){
   error="Compteurs incohérents. Le TRIM n'est pas confirmé. Ne pas poursuivre.";break;
  }
  ++done;
  if(done==1||!(done&31)||done==limit)progress(done,limit);
 }
end:
 if(attempt){
  int stopped=mode(h,f,0);
  if(!stopped||!status(h,f,&s)||(s.flags&4)){
   offFailed=1;error="Fin du mode TRIM non confirmée. Redémarrer XP avant toute autre tentative.";
  }
 }
 if(h!=BAD)CloseHandle(h);
 while(fileCount)if(!CloseHandle(files[--fileCount])&&!error)error="Fermeture d'un fichier temporaire non confirmée.";
 if(buf)VirtualFree(buf,0,0x8000);
 return error;
}
