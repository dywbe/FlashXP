/* Le rapport ne reproduit ni les numéros de série ni les noms de fichiers. */
static char report[8192];
static void add(S s){U n=lstrlenA(report);if(n<sizeof(report)-1)lstrcpynA(report+n,s,sizeof(report)-n);}
#define line(...) do{char tmp_[1024];wsprintfA(tmp_,__VA_ARGS__);add(tmp_);add("\r\n");}while(0)
static S ouiNon(U yes){return yes?"oui":"non";}
static S why(const Info *f){
 if(!f->ok)return "Identification incomplète. Relancer avec un compte administrateur.";
 if(f->bus==7)return "USB détecté. Aucun pilote de ce pack ne convient à ce branchement.";
 if(!f->connection)return "Aucun chemin PCI direct reconnu vers un contrôleur IDE, AHCI ou NVMe.";
 if(f->kind!=NVME){
  if(!f->valid||f->trim==UNKNOWN)return "TRIM indéterminé. Conserver le pilote actuel.";
  if(f->trim==NO)return "TRIM non annoncé par le support. Garder le pilote actuel.";
  if(!f->lba48||!f->dma)return "TRIM annoncé, mais LBA48 ou DMA manque pour ces pilotes.";
 }
 if(!compatible(f))return "Volume non admissible. Vérifier partition, état du volume et taille des secteurs.";
 if(!active(f)&&!canStage(f))return "Nombre de contrôleurs IDE incertain ou multiple. Conserver le pilote actuel.";
 if(!active(f))return "Pilote compatible à étudier sur un clone. Le TRIM reste désactivé.";
 if(!f->okport||!f->hasAddr)return "Adresse ou réponse du pilote absente. Relancer en administrateur.";
 if(f->st.flags&4)return "Mode TRIM déjà actif. Attendre la fin de l'opération ou redémarrer XP.";
 if(!ready(f))return "TRIM bloqué par le pilote, mode PIO possible ou espace insuffisant.";
 return "Pilote prêt pour le test de 1 Mio. Le TRIM reste manuel.";
}
static void describe(const Info *f){
 *report=0;
 line("FlashXP 1.0   /   Windows XP x86   /   Lecteur %c:%s",f->root[0],f->sys?"   (réserve système)":"");
 line("%s",why(f));add("\r\n");
 if(!f->ok){line("Aucune commande de maintenance envoyée.");return;}
 line("Disque physique %u   |   Partition %u   |   %s   |   %s",f->disk,f->part,f->fs,f->drive==2?"amovible":"fixe");
 line("Espace libre   %u Mio sur %u Mio    |    Secteur %u o    |    Cluster %u o",(U)(f->avail>>20),(U)(f->capacity>>20),f->sector,f->cluster);
 line("Volume simple confirmé   %s    |    État   %s",ouiNon(f->unique),f->dirty==~0u?"inconnu":(f->dirty?"à vérifier":"propre"));
 if(f->unique)line("Décalage   %u Kio    |    Alignement 4 Kio   %s",(U)(f->offset>>10),ouiNon(!(f->offset&4095)));
 line("Modèle Windows   %s    |    Bus Windows   %u",*f->media?f->media:"inconnu",f->bus);
 line("Contrôleur   %s",*f->controller?f->controller:"non identifié");
 if(f->kind==IDE&&f->ideCount!=~0u)line("Contrôleurs PCI IDE identifiés   %u",f->ideCount);
 if(*f->pci)line("%s",f->pci);
 line("Service actif   %s",*f->service?f->service:"inconnu");
 if(f->hasAddr)line("Port %u   |   Chemin %u   |   Cible %u   |   LUN %u",f->addr.port,f->addr.path,f->addr.id,f->addr.lun);
 if(f->valid){
  add("\r\n");line("ATA   %s    |    Firmware   %s",f->name,f->fw);
  line("TRIM ATA   %s    |    Lecture   %s",f->trim==UNKNOWN?"indéterminé":(f->trim==YES?"annoncé":"non annoncé"),f->source==1?"ATA IDENTIFY":(f->source==2?"SMART / IDENTIFY":"IDE / IDENTIFY"));
  line("Signature CF   %s    |    LBA48   %s    |    DMA annoncé   %s    |    SMART   %s",ouiNon(f->cf),ouiNon(f->lba48),ouiNon(f->dma),ouiNon(f->smart));
  line("Mots ATA   0 = %04X    83 = %04X    88 = %04X    169 = %04X",f->word0,f->word83,f->word88,f->word169);
 }else if(f->kind==IDE||f->kind==AHCI){
  line("Réponse ATA indisponible. Codes ATA / SMART / IDE   %u / %u / %u",f->ataErr,f->smartErr,f->ideErr);
 }else if(f->kind==NVME)line("NVMe   La désallocation se vérifie via le pilote NVMEWIN.");
 if(f->okport)line("TRIM_STATUS   0x%02X    |    Blocs de %u o    |    Capacité TRIM du pilote   %s",f->st.flags,f->st.block,ouiNon(f->st.flags&2));
 if(canStage(f))line("Candidat à vérifier   %s %s x86",names[f->kind],versions[f->kind]);
 if(ready(f))line("Limite indicative   %u Mio    |    Réserve   %u Mio",budget(f),reserve(f));
 if(f->sys&&(f->kind==IDE||!f->kind))add("\r\nCF de démarrage   Ne jamais retirer à chaud. Tester tout pilote sur un clone.\r\n");
}
