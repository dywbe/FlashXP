# FlashXP

Diagnostic des SSD et cartes CompactFlash sous **Windows XP SP3 32 bits**, avec prise en charge expérimentale du TRIM manuel sur certains contrôleurs. L’interface est en français et fonctionne hors ligne, sans .NET.

[**Télécharger FlashXP 1.0 pour XP x86**](dist/FlashXP-1.0-XP-SP3-x86.zip) · [Guide](docs/Guide.txt) · [SHA-256](dist/SHA256SUMS) · [Sources](code/)

> [!WARNING]
> Sur le disque de démarrage d’origine, limitez-vous au diagnostic. Le pilote IDENT désactive plusieurs pilotes IDE natifs de Windows et peut empêcher le redémarrage. Avant de remplacer un pilote, préparez une image vérifiée, un support de restauration externe et un clone amorçable pour les essais. Cette version n’a pas été validée sur une machine XP physique.

## Premier lancement

1. Extrayez le ZIP et ouvrez `Installer.exe` avec un compte administrateur.
2. Choisissez **Non** pour le diagnostic portable ou **Oui** pour ajouter FlashXP au menu Démarrer. Les deux options conservent le pilote en place.
3. Sélectionnez le volume puis cliquez sur **Enregistrer le rapport**. Le rapport est enregistré localement sur le Bureau.
4. Si le TRIM est absent ou indéterminé, conservez le pilote actuel. Si le support annonce le TRIM, consultez le [guide](docs/Guide.txt) avant de poursuivre sur une copie de test.

Le bouton **Préparer le pilote** extrait les fichiers du pilote correspondant et propose d’ouvrir le Gestionnaire de périphériques. Windows demande ensuite de sélectionner et de valider le changement. Le bouton **Tester 1 Mio** lance une opération réelle qui peut rendre des données supprimées irrécupérables.

## Compatibilité

| Matériel | Pilote intégré | Conditions |
| --- | --- | --- |
| SSD IDE/PATA, SATA en mode IDE, CF sur IDE | [IDENT 1.3](https://github.com/Retro-Driver-Consortium/rdc-idewin/tree/17bf0867ace205c8ed49e9097c222596cc812070) | TRIM ATA, LBA48 et DMA. Le pilote doit utiliser le DMA. |
| SSD SATA en AHCI | [AHCINT 1.8](https://github.com/Retro-Driver-Consortium/rdc-ahciwin/tree/8600f52dbb592cb3ef3e301f8d6561565bdbc450) | Contrôleur AHCI direct et SSD compatible |
| SSD NVMe | [NVMEWIN 3.6](https://github.com/Retro-Driver-Consortium/rdc-nvmewin/tree/0c68a6f3e21693f3febd2d0c21322ffcc4563567) | Contrôleur NVMe direct déjà visible sous XP et désallocation confirmée par le pilote |
| USB, RAID ou contrôleur inconnu | Aucun | Diagnostic partiel uniquement |

Utilisez une partition de base MBR en NTFS, FAT ou FAT32 avec des secteurs logiques de 512 octets dans les deux premiers Tio. La gestion interne de l’usure d’une carte CF ne garantit pas la disponibilité du TRIM. Aucun pilote ne peut ajouter une commande absente du micrologiciel.

## Fonctionnement

FlashXP vérifie le lien entre le volume, le disque physique et le contrôleur. Pour les supports ATA, il interroge notamment le mot 169 de la réponse IDENTIFY. Un pilote RDC actif doit ensuite confirmer sa capacité de traitement.

Pendant une passe manuelle, FlashXP crée des fichiers temporaires exclusifs. Le pilote reconnaît leur motif et demande au support de libérer les blocs correspondants. FlashXP contrôle les compteurs après chaque Mio et interrompt la passe en cas d’écart. Ces compteurs ne garantissent pas l’effacement physique des cellules. La passe laisse une réserve d’espace libre et ne traite donc qu’une partie du volume. Aucune tâche automatique n’est installée.

## Compilation et vérification

Depuis la racine du dépôt, sur Linux x86-64 avec Python 3, GCC compatible `-m32`, GNU Binutils avec la cible `i386pe` et les bibliothèques de test ASan et UBSan, lancez la commande suivante.

```sh
sh code/check.sh
```

Le script produit `out/Installer.exe` avec les binaires x86 amont fournis. Il exécute 42 scénarios simulés de diagnostic et de maintenance, 12 simulations de l’installateur et des contrôles statiques du binaire. Les tests fonctionnent hors XP sans charger de pilote. Consultez les [instructions de compilation](docs/Compilation.txt) et les [résultats](docs/Verification.txt).

## Licences

FlashXP est distribué sous [GPL v3](LICENSE). Les pilotes et leurs sources conservent leurs licences et mentions d’origine. Consultez [IDENT](IDENT/LICENSE), [AHCINT](AHCINT/LICENSE), [NVMEWIN](NVMEWIN/LICENSE) et [MPL](NVMEWIN/LICENSE-MPL). Les fichiers `TESTS.TXT` de ces projets décrivent les essais effectués par leurs auteurs.
