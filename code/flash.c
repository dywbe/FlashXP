/* FlashXP 1.0, interface et installation pour XP x86. GPL-3.0-only */
#include "win32.h"
#include "core.h"
#include "io.h"
#include "report.h"
#include "trim.h"
#define TITLE "FlashXP 1.0   |   SSD et CompactFlash"
static H window,body,choice,banner,again,save,prep,probe,apply,stop,help,inst,ui,strong;
static Info current;
static int verified,busy,fault,testing;
static S result;
static char selected;
static void note(S s){MessageBoxA(window,s,TITLE,0x40);}
static void alert(S s){MessageBoxA(window,s,TITLE,0x30);}
static int ask(S s){return MessageBoxA(window,s,TITLE,YESNO)==6;}
#include "setup.h"
static void progress(U n,U max){PostMessageA(window,0x8021,n,max);}
static void controls(void){
 int eligible=!busy&&!fault&&ready(&current);
 EnableWindow(choice,!busy);EnableWindow(again,!busy);EnableWindow(save,!busy);EnableWindow(help,!busy);
 EnableWindow(prep,!busy&&!fault&&canStage(&current));
 EnableWindow(probe,eligible);EnableWindow(apply,eligible&&verified);
 EnableWindow(stop,busy==2&&!cancelled);
}
static U API work(H unused){
 (void)unused;
 if(busy==1){
  loadInfo(&current,selected);describe(&current);
 }else{
  Info now;
  done=0;offFailed=0;
  if(!loadInfo(&now,selected)||!same(&current,&now)||!ready(&now))result="Configuration modifiée ou indisponible. Relancer le diagnostic.";
  else result=perform(&now,testing);
 }
 PostMessageA(window,0x8022,0,0);
 return 0;
}
static void run(int task){
 busy=task;cancelled=0;controls();
 SetWindowTextA(banner,busy==1?"Identification du disque et du contrôleur...":"Vérification du volume et du pilote...");
 H th=CreateThread(0,0,work,0,0,0);
 if(!th||th==BAD){busy=0;controls();SetWindowTextA(banner,"Échec du lancement. Réessayer.");return;}
 CloseHandle(th);
}
static void scan(void){
 char b[16];int idx=SendMessageA(choice,0x147,0,0);if(idx<0)return;
 if(SendMessageA(choice,0x148,idx,(P)b)!=2)return;
 selected=b[0];verified=0;SetWindowTextA(body,"");run(1);
}
static void finished(void){
 int action=busy;
 if(action==2){
  verified=testing&&!result&&done==1;
  if(offFailed)fault=1;
  char m[500];
  wsprintfA(m,"%s\r\n\r\n%u Mio confirmés par le pilote.%s",result?result:"Opération terminée.",done,verified?" Le TRIM manuel est disponible pour ce volume.":"");
  line("\r\n%s   |   %u Mio confirmés par le pilote",testing?"Essai":"TRIM",done);
  line("%s",result?result:"Fin du mode TRIM confirmée.");
  if(result)alert(m);else note(m);
 }
 busy=0;SetWindowTextA(body,report);
 SendMessageA(body,0xb1,0,0);
 SetWindowTextA(banner,fault?"Redémarrage conseillé. Maintenance bloquée.":(verified?"Test réussi. Le TRIM manuel est disponible.":(action==1?"Diagnostic terminé. Aucun TRIM envoyé.":"Opération terminée. Relancer l'analyse pour actualiser.")));
 controls();
}
static void confirm(int test){
 if(!ready(&current)||fault||(!test&&!verified))return;
 char m[850];
 wsprintfA(m,"%s sur %c:   |   Disque %u   |   %s\r\n\r\nPlafond    %u Mio\r\nRéserve visée    %u Mio\r\n\r\nLe pilote transforme les écritures temporaires en commandes de désallocation. Les fichiers supprimés peuvent devenir irrécupérables. Un défaut du pilote peut endommager les données.\r\n\r\nFermer les autres programmes. Ne pas retirer le support et ne pas éteindre le PC.\r\n\r\nSauvegarde vérifiée et prêt à continuer ?",test?"Essai réel":"TRIM manuel",selected,current.disk,names[current.kind],test?1:budget(&current),reserve(&current));
 if(ask(m)){testing=test;verified=0;run(2);}
}
static H element(S cls,S text,U style,int x,int y,int w,int h,U cmd,H font){
 H o=CreateWindowExA(cmd==40?512:0,cls,text,0x50000000|style,x,y,w,h,window,(H)(P)cmd,inst,0);
 if(!o)ExitProcess(3);
 SendMessageA(o,0x30,(P)font,1);return o;
}
static H button(S label,int x,int w,U id){return element("BUTTON",label,0x10000,x,368,w,32,id,ui);}
static void init(void){
 char drive[4]="A:\\",label[3]="A:";int index=0,idx=0;U drives=GetLogicalDrives();
 element("STATIC","FlashXP",0,16,15,113,36,0,strong);
 choice=element("COMBOBOX","",0x210003,137,16,68,230,10,ui);
 again=element("BUTTON","Analyser",0x10000,215,12,100,30,11,ui);
 save=element("BUTTON","Enregistrer le rapport",0x10000,328,12,173,30,12,ui);
 help=element("BUTTON","Aide",0x10000,513,12,117,30,13,ui);
 body=element("EDIT","",0x210844,16,57,614,265,40,ui);
 /* ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL | WS_TABSTOP */
 banner=element("STATIC","Sélectionner un lecteur local.",0,17,338,609,24,0,ui);
 prep=button("Préparer le pilote...",16,164,14);
 probe=button("Tester 1 Mio",192,126,15);
 apply=button("TRIM manuel",330,142,16);
 stop=button("Arrêter",484,146,17);
 for(int i=0;i<26;i++){
  if(!(drives&(1u<<i)))continue;
  label[0]=drive[0]='A'+i;
  U type=GetDriveTypeA(drive);if(type!=2&&type!=3)continue;
  if(i==2)idx=index;
  SendMessageA(choice,0x143,0,(P)label);++index;
 }
 controls();if(index){SendMessageA(choice,0x14e,idx,0);scan();}
}
static int API proc(H h,U msg,P wp,P lp){
 char linebuf[110];
 switch(msg){
 case 0x111:
  if(busy){if((wp&0xffff)==17&&busy==2){cancelled=1;EnableWindow(stop,0);SetWindowTextA(banner,"Arrêt en cours...");}return 0;}
  switch(wp&0xffff){
  case 10:if((wp>>16)==1)scan();break;
  case 11:scan();break;
  case 12:saveReport();break;
  case 13:note("1. Analyser la lettre du volume. Sauvegarder le rapport si nécessaire.\r\n\r\n2. Si le TRIM est absent ou indéterminé, conserver le pilote actuel. Le nivellement d'usure de la carte fonctionne indépendamment du TRIM.\r\n\r\n3. Pour un support admissible, consulter le guide avant de préparer un pilote. Faire les essais sur un clone. Le bouton de préparation ne change aucun pilote.\r\n\r\n4. Avec le pilote compatible actif, tester 1 Mio avant la passe manuelle. Laisser le PC au repos. Aucun entretien automatique.\r\n\r\nPilotes RDC, licences et sources dans l'archive d'origine.");break;
  case 14:stage();break;
  case 15:confirm(1);break;
  case 16:confirm(0);break;
  }
  return 0;
 case 0x8021:
  if(!cancelled){wsprintfA(linebuf,"TRIM en cours    %u / %u Mio confirmés par le pilote",(U)wp,(U)lp);SetWindowTextA(banner,linebuf);}return 0;
 case 0x8022:finished();return 0;
 case 0x10:case 0x11:if(busy){cancelled=1;SetWindowTextA(banner,"Attendre la fin de l'opération avant de quitter.");return 0;}break;
 case 2:PostQuitMessage(0);return 0;
 }
 return DefWindowProcA(h,msg,wp,lp);
}
void start(void){
 Ver ver;zero(&ver,sizeof(ver));ver.cb=sizeof(ver);
 if(!GetVersionExA(&ver)||ver.major!=5||ver.minor!=1||ver.sp<3||ver.platform!=2){
  alert("Programme destiné à Windows XP SP3 32 bits. Aucun pilote installé.");ExitProcess(1);
 }
 SetErrorMode(1|0x8000);
 H lock=CreateMutexA(0,0,"Global\\FlashXP-10-TRIM");
 if(!lock||GetLastError()==183){alert("Une autre instance est active ou le verrou est inaccessible.");ExitProcess(2);}
 install();inst=GetModuleHandleA(0);
 ui=CreateFontA(-14,0,0,0,400,0,0,0,0,0,0,0,0,"Tahoma");
 strong=CreateFontA(-23,0,0,0,700,0,0,0,0,0,0,0,0,"Tahoma");
 Wclass c={0,proc,0,0,inst,LoadIconA(0,(S)32512),LoadCursorA(0,(S)32512),(H)16,0,"FlashXP10"};
 if(!RegisterClassA(&c))ExitProcess(3);
 int x=(GetSystemMetrics(0)-656)/2,y=(GetSystemMetrics(1)-451)/2;
 window=CreateWindowExA(0,c.name,TITLE,0x00ca0000,x>0?x:0,y>0?y:0,656,451,0,0,inst,0);
 if(!window)ExitProcess(3);
 init();ShowWindow(window,1);UpdateWindow(window);SetFocus(choice);
 Msg m;while(GetMessageA(&m,0,0,0)>0)if(!IsDialogMessageA(window,&m)){TranslateMessage(&m);DispatchMessageA(&m);}
 ExitProcess(0);
}
