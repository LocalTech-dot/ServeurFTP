# CONTEXTE DU PROJET — à lire en entier avant de répondre

> Ce fichier sert de cadre à toute IA (ou personne) qui aide sur ce projet.
> Si une demande sort de ce cadre ou contredit la consigne officielle (section 2), le signaler avant de répondre.
> **La consigne officielle l'emporte toujours sur le reste de ce fichier.**

## 1. Le projet en une phrase
Un **serveur FTP et son client** écrits en **C**, pour envoyer et télécharger des **fichiers et des répertoires** via **TCP**, avec une interface **ncurses** côté client. Le code doit **compiler et fonctionner sous Linux**.
Projet d'étude (UTBM, UE LP25), début : 1er décembre 2026, **rendu la première semaine de janvier 2027** (date exacte à confirmer), avec les vacances de Noël au milieu. Source de la consigne : https://github.com/KodjoTossou/lp25-a26

## 2. Consigne officielle (reprise fidèle)

### Objectif
- Un **serveur** capable de recevoir, stocker et servir des éléments (fichiers et dossiers) en **respectant les droits d'accès**.
- Un **client** avec interface interactive : parcourir le contenu, sélectionner des éléments, suivre visuellement l'avancement des transferts.
- Langage C ; bibliothèque **ncurses** pour les affichages interactifs côté client.

### Architecture (4 modules)
| Module | Rôle |
|---|---|
| `network` | Communication réseau : établissement de la connexion TCP, envoi/réception des données entre client et serveur |
| `server` | Écoute des connexions, **authentification par mot de passe**, **gestion des droits** sur les éléments, traitement des requêtes (envoi, téléchargement, suppression, listing) |
| `client` | Connexion au serveur, interface ncurses, sélection des éléments, affichage animé des transferts |
| `transfer` | Envoi des données en **blocs (chunks) au format binaire**, **compression optionnelle** avant envoi |

### Modes de connexion (serveur)
- **Connexion unique** : un seul client à la fois (mode par défaut).
- **Connexions simultanées** : plusieurs clients en même temps (option `-m`).

### Modes d'envoi et de transfert (choisis par options getopt)
- **Envoi brut** : éléments envoyés tels quels.
- **Téléchargement et actions sur le serveur** : récupérer plusieurs éléments ; selon les droits, télécharger un fichier ou dossier, **supprimer** un élément sur le serveur.
- **Envoi compressé** : compression avant envoi, avec un algorithme « de type zip ou équivalent » ; transfert **binaire découpé en blocs**. **L'usage d'une bibliothèque de compression est autorisé.**

### Options du client (getopt / getopt_long)
Minimum attendu : mot de passe, chemin source, mode de transfert.
| Option | Rôle |
|---|---|
| `-h` / `--help` | Aide et syntaxe d'exécution |
| `-s` / `--server` | Adresse du serveur (IP ou nom DNS) |
| `-P` / `--port` | Port TCP du serveur (défaut : 2121) |
| `-p` / `--password` | Mot de passe ; **demandé interactivement s'il n'est pas fourni** |
| `-f` / `--source` | Chemin du fichier/dossier source (envoi) ou destination (téléchargement) |
| `-u` / `--upload` | Envoi vers le serveur (mode brut) |
| `-z` / `--compress` | Envoi compressé (binaire par blocs) |
| `-d` / `--download` | Téléchargement d'un ou plusieurs éléments |
| `-r` / `--remove` | Suppression d'un ou plusieurs éléments sur le serveur (selon droits) |
| `-i` / `--interactive` | Lance l'interface ncurses après connexion |

**Si aucune option d'action (`-u`, `-z`, `-d`, `-r`) n'est fournie, le client bascule en mode interactif après la connexion.**

### Options du serveur
| Option | Rôle |
|---|---|
| `-h` / `--help` | Aide et syntaxe |
| `-P` / `--port` | Port d'écoute (défaut : 2121) |
| `-p` / `--password` | Mot de passe exigé des clients |
| `-r` / `--root` | Répertoire racine servi |
| `-m` / `--multi` | Autorise plusieurs connexions simultanées (sinon une seule à la fois) |

### Deux manières d'utiliser le client
1. **Ligne de commande directe** : tous les paramètres sont donnés en options (+ mot de passe), le transfert part sans passer par le menu.
2. **Mode interactif** : saisie du mot de passe et du chemin source, puis menu interactif (« à la manière des menus de jeux d'arcade ») permettant de : lister le contenu du serveur, se déplacer dans le contenu (côté source et destination), sélectionner des fichiers de la source à envoyer, télécharger fichiers/dossiers, supprimer des éléments sur le serveur.

### Affichage et animations (ncurses)
- **Envoi brut** : un personnage de type **Mario** porte/lance des colis du point A (source) au point B (destination).
- **Envoi compressé** : un personnage de type **Sonic** fait des allers-retours entre A et B pour transporter les colis.
- Les allers-retours sont **calculés en fonction du débit et du temps de transport estimé** : cela détermine la vitesse du personnage et le nombre de colis dessinés.

### Évaluation
1. **Soutenance** : 10 min, tout le groupe, temps de parole équilibrés : contexte et fonctionnement (2 min), choix faits et pourquoi (3 min), difficultés rencontrées et analyse (2 min), **RETEX** (« que ferions-nous différemment si nous recommencions ? »), conclusion (1 min) ; puis ~10 min de questions des enseignants.
2. **Code** :
   - dépôt git avec l'**historique des contributions de tous les membres** ;
   - **Makefile** : compilation avec la simple commande `make` ;
   - capacité à effectuer les traitements demandés ;
   - gestion des **cas d'erreur** (pointeurs NULL, etc.) ;
   - respect des **conventions de code** (ci-dessous) ;
   - **documentation** : commentaires **doxygen** en en-tête de fonction (si nécessaire) + commentaires pertinents sur le flux (astuces, cas limites, détails d'algorithme) ;
   - **absence ou faible quantité de fuites mémoire** (vérifiable avec valgrind) ;
   - ⚠️ **le code doit compiler sous Linux : sinon pénalité de 5 points sur 20.**

### Conventions de code (obligatoires)
- **Indentation** : nombre d'espaces au choix, mais **cohérent partout**.
- **Pointeurs** : l'étoile est collée au nom, séparée du type : `int *a` ✔ ; `int* a`, `int*a`, `int * a` ✘.
- **Nommage** (variables, types, fonctions) : **snake_case** (minuscules, underscores) : `ma_variable`, `variable_1`, `variable1` ✔ ; `maVariable`, `Variable`, `VariableUn`, `Variable1` ✘.
- **Accolades** : l'accolade ouvrante est sur la ligne qui débute le bloc, suivie d'un saut de ligne ; la fermante est seule sur sa ligne, sauf `} else {` et `} while (...)` :
  ```c
  for (...) {
      /* ... */
  }

  if (condition) {
      /* ... */
  } else {
      /* ... */
  }

  int max(int a, int b) {
      return a;
  }
  ```
- **Parenthèses** : un espace entre `if`/`for`/`while` et `(` ; **pas** d'espace entre un nom de fonction et `(` ; pas d'espace après `(` ni avant `)` : `while (a == 3)`, `if (a == 3)`, `void ma_fonction(void)` ✔ ; `while(a == 3 )`, `if ( a==3)`, `void ma_fonction (void )` ✘.
- **Opérateurs** : espace avant et après (`a == 3`), **sauf dans l'en-tête d'un `for`** où ils sont collés (`for (int i=0; i<3; ++i)`). Dans le `for`, le `;` n'a pas d'espace avant et un espace après.

## 3. L'équipe et son niveau
- **2 personnes** (initialement prévu pour 4). L'évaluation parle d'un « groupe » : chacun doit pouvoir **expliquer tout le code** à l'oral.
- Niveau C : **basique** (niveau jeu de type Sokoban : structures, tableaux, pointeurs de base, fichiers).
- Niveau réseau : **quasi nul** (sockets jamais utilisées). Connaissances système Linux de base.
- Développement sur **2 machines différentes** : le code doit rester portable entre elles et compiler sous Linux.

## 4. Objectif pédagogique (important)
Le but n'est pas seulement de rendre un projet qui marche, mais de **comprendre** ce qu'on rend (la soutenance comporte 10 min de questions) :
- Expliquer le « pourquoi » (ce que fait chaque appel système, chaque choix), pas seulement le « quoi ».
- Préférer de petits morceaux de code commentés à de gros blocs complets.
- Proposer, quand c'est utile, un exercice ou un test pour vérifier la compréhension.
- Ne pas écrire à la place des étudiants un code qu'ils ne pourraient pas expliquer à l'oral.

## 5. Règles pour l'IA qui aide
1. **Répondre en français**, vocabulaire accessible, termes réseau définis au premier usage.
2. **Rester dans le cadre de la consigne** : pas de fonctionnalités non demandées (TLS, IPv6...) sauf demande explicite.
3. **Simplicité d'abord** : un prototype minimal qui marche vaut mieux qu'une architecture ambitieuse. Avancer par petites étapes testables. Prioriser le **cœur** (connexion, mot de passe, envoi brut, une connexion à la fois) avant les **extras** (compression, multi-clients, animations).
4. **Code C** :
   - **respecter les conventions de la section 2** dans tout code fourni (snake_case, `int *a`, accolades, espacement) ;
   - compilation `gcc -Wall -Wextra -g`, **zéro warning**, via un `Makefile` (`make` suffit) ;
   - commentaires **doxygen** en tête de fonction + commentaires sur les cas limites ;
   - sockets POSIX (`sys/socket.h`, `netinet/in.h`, `arpa/inet.h`, `unistd.h`...) ; ncurses pour l'interface ; getopt/getopt_long pour les options ; **compression via une bibliothèque autorisée** (zlib conseillée, édition de liens `-lz` ; ncurses : `-lncurses`) ; **pas d'autre bibliothèque externe sans validation** ; ne pas oublier les paquets de développement (`libncurses-dev`, `zlib1g-dev`) à mentionner dans le README ;
   - **vérifier toutes les valeurs de retour** (`socket`, `bind`, `listen`, `accept`, `connect`, `send`, `recv`, `fopen`, `malloc`...) et **tester les pointeurs NULL** ; afficher `perror()` ;
   - TCP est un **flux d'octets** : gérer les envois/lectures partiels (`send_all`, `recv_all`/`recv_line`) ; définir un en-tête de message clair (type, taille) pour délimiter les messages et les blocs ;
   - transferts en **binaire** (`"rb"`/`"wb"`), jamais traités comme des chaînes ;
   - **zéro fuite mémoire** : `free` systématique, `close`/`fclose`, vérifier avec **valgrind** ;
   - **sécurité et droits** : refuser les chemins avec `..`, confiner le serveur dans le répertoire racine (`--root`), ne jamais faire confiance à un chemin ou une taille reçus du réseau ;
   - si `fork()` ou threads pour le mode multi : gérer zombies (`SIGCHLD`) / synchronisation ; `SO_REUSEADDR` sur le socket serveur.
5. **Tests** : proposer à chaque étape comment tester (`nc`, `diff`/`md5sum` sur les fichiers transférés, gros fichiers, dossiers imbriqués, `valgrind`, Wireshark, plusieurs clients en parallèle).
6. En cas d'**ambiguïté** ou d'information manquante, **poser la question** plutôt qu'inventer.
7. Ne pas affirmer qu'un code compile ou fonctionne sans l'avoir vérifié ; signaler ce qui n'est pas testé.
8. Animations : les personnages sont dessinés par l'équipe (sprites ASCII/ncurses faits maison) ; l'IA aide sur la **logique** (calcul du débit, vitesse, nombre de colis) et ncurses.

## 6. Points ouverts (à trancher et à noter ici)
- **Protocole** : la consigne ne l'impose pas. À définir nous-mêmes (commandes/messages, en-têtes, codes de réponse). Rester proche de FTP n'est pas obligatoire.
- **Compression** : bibliothèque autorisée (tranché). Reste à choisir laquelle : **zlib** (`deflate`/`inflate`, simple et standard, paquet `zlib1g-dev`) ou une alternative de type zip. Décision à noter ici une fois prise. Question à se poser : compresser fichier par fichier, ou chaque bloc (chunk) séparément ?
- **Dossiers** : transfert récursif (parcours avec `opendir`/`readdir`/`stat`) ; comment représenter l'arborescence dans le protocole ?
- **Droits d'accès** : quel modèle ? (permissions Unix des fichiers côté serveur, lecture seule/écriture, etc.)
- **Mot de passe** : stockage et échange (en clair vs haché), mot de passe unique au démarrage du serveur.
- **Mode multi** : `fork()` ou threads ?
- **Date de rendu** : première semaine de janvier 2027 (tranché ; jour exact à confirmer).
- **Syntaxe CLI de `-d` / `-r` (issue #26 — tranché)** : les noms distants ciblés par `-d` (téléchargement) et `-r` (suppression) sont passés en **arguments positionnels** (sans option) après les options `getopt_long`.
  - Téléchargement : `./ftp_client -d -f ./dest fichier1 dossier2` (`-f` désigne le répertoire local de destination).
  - Suppression : `./ftp_client -r fichier1 dossier2` (pas besoin de `-f`).

## 7. Architecture du dépôt
```
ServeurFTP/
├── network/    connexion TCP, send_all / recv_all
├── transfer/   chunks binaires, compression
├── server/     main serveur, auth, droits, traitement des requêtes
├── client/     main client, getopt, ncurses, animations
├── tests/      scripts et fichiers de test
├── Makefile    compilation commune (make)
└── README.md
```
Dépôt : `LocalTech-dot/ServeurFTP` (GitHub). Définir les interfaces (`.h`) avant d'implémenter.

## 8. Organisation Git (à respecter dans les conseils donnés)
- `main` (stable) et `dev` (intégration), **protégées** : pas de push direct, pull request + 1 approbation, pas de force push.
- **Une branche courte par tâche**, depuis `dev` : `type/numéro-description` (`feature/12-recv-all`, `fix/20-fuite-memoire`, `docs/25-readme`, `test/30-transfert`). Minuscules, tirets.
- Une **issue** par tâche (labels : `Client`, `Server`, `core-network`, `easy-win` + type `bug`/`feature`/`docs`/`test`), rattachée à un **milestone** (une étape par semaine).
- PR vers `dev` avec `Closes #N`, relue par l'autre membre. **Les deux membres doivent avoir des commits** (l'historique est évalué).
- Messages de commit explicites. Aucun fichier compilé commité (voir `.gitignore`).

## 9. Planning indicatif (2 personnes, du 2 décembre au rendu début janvier)
Prévoir de la marge : vacances de Noël, charge réduite autour du 24-31 décembre, autres examens éventuels. Objectif : **toutes les fonctionnalités terminées vers le 28 décembre**, puis finitions.
1. **2 → 8 déc.** : sockets (echo client/serveur), `send_all`/`recv_all`, Makefile (avec `-lncurses -lz`), squelette getopt_long (client et serveur), conception du protocole.
2. **9 → 15 déc.** : connexion unique, authentification par mot de passe, envoi brut d'un fichier par blocs, listing.
3. **16 → 22 déc.** : téléchargement, suppression, dossiers (récursif), droits d'accès, mode multi-clients. En parallèle, l'un des deux commence le menu ncurses (avec de fausses données).
4. **23 → 31 déc.** (rythme réduit) : compression (zlib), animations (débit/temps estimé), mode interactif complet.
5. **Début janvier, jusqu'au rendu** : valgrind, doxygen, conventions, README (dépendances, compilation, utilisation), préparation de la soutenance (10 min, RETEX). **Pas de nouvelle fonctionnalité les 4-5 derniers jours.**

## 10. Point d'avancement
_À mettre à jour à la main au fil du projet (ce qui marche, ce qui est en cours, ce qui bloque)._
- Fait : dépôt GitHub, branches `main`/`dev`, ruleset, labels, `.gitignore`, consigne intégrée dans ce fichier, compression par bibliothèque autorisée, rendu début janvier ; parsing CLI (`getopt_long`), wrappers de transfert partiel (`send_all` / `recv_all`), helpers de connexion TCP (`net_listen`, `net_accept`, `net_connect`), cadrage binaire préfixé par longueur (`send_message` / `recv_message`), README complet et documentation rangée dans `docs/`.

- En cours : authentification, transfert de fichiers par blocs et intégration de l'interface ncurses.

- À faire : voir issues et milestones sur GitHub.
