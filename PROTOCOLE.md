\# Protocole de transfert — ServeurFTP



Communication sur \*\*TCP\*\* en mode binaire.

Tous les entiers multi-octets de l'en-tête et des métadonnées sont transmis en \*\*ordre réseau (Big-Endian)\*\* via `htonl()` / `ntohl()`.



\## 1. Format général des messages



Tout message échangé entre le client et le serveur est composé d'un en-tête fixe de \*\*5 octets\*\* suivi d'une charge utile de taille variable :



| Champ | Type C | Taille | Description |

| :--- | :--- | :--- | :--- |

| `type` | `uint8\\\_t` | 1 octet | Code identifiant le type de message |

| `taille` | `uint32\\\_t` | 4 octets | Nombre d'octets du champ `donnees` (`0` si vide) |

| `donnees` | `uint8\\\_t\\\[taille]` | `taille` octets | Charge utile du message (absente si `taille == 0`) |



Règles techniques :

\- `taille` est converti avec `htonl()` avant l'envoi et `ntohl()` à la réception.

\- `TAILLE\\\_MAX = 65536` octets (64 Kio) : tout message annonçant une `taille` supérieure est rejeté.



\## 2. Types de messages (`type`)



\### Réponses générales (`0x0X`)

| Code | Nom | Sens | Contenu de `donnees` |

| :--- | :--- | :--- | :--- |

| `0x01` | `MSG\\\_OK` | S → C | Vide (`taille = 0`) |

| `0x02` | `MSG\\\_ERREUR` | S → C | `code\\\_erreur` (1 octet, `uint8\\\_t`) + message explicatif UTF-8 |



\### Codes d'erreur (`0x5X`, placés dans `donnees\\\[0]` d'un `MSG\\\_ERREUR`)

| Code | Nom | Signification |

| :--- | :--- | :--- |

| `0x51` | `ERR\\\_AUTH` | Mot de passe incorrect ou client non authentifié |

| `0x52` | `ERR\\\_CHEMIN` | Chemin invalide (contient `..` ou sort du répertoire racine `--root`) |

| `0x53` | `ERR\\\_INTROUVABLE` | Fichier ou dossier introuvable |

| `0x54` | `ERR\\\_DROITS` | Permission refusée (droits d'accès insuffisants) |

| `0x55` | `ERR\\\_INTERNE` | Erreur interne serveur (ouverture fichier, allocation mémoire, etc.) |



\### Authentification (`0x1X`)

| Code | Nom | Sens | Contenu de `donnees` |

| :--- | :--- | :--- | :--- |

| `0x10` | `MSG\\\_AUTH` | C → S | Mot de passe du serveur (chaîne sans `\\\\0` final, longueur = `taille`) |



Règles d'authentification :

\- Dès l'ouverture de la connexion TCP, le client doit envoyer `MSG\\\_AUTH` avant toute autre requête.

\- Le serveur compare le mot de passe reçu avec celui défini au démarrage (`-p`) et répond `MSG\\\_OK` ou `MSG\\\_ERREUR` (`0x51`) avant de fermer la connexion.



\### Listing (`0x2X`)

| Code | Nom | Sens | Contenu de `donnees` |

| :--- | :--- | :--- | :--- |

| `0x20` | `MSG\\\_LISTE\\\_REQ` | C → S | Chemin relatif du dossier à lister |

| `0x21` | `MSG\\\_LISTE\\\_REP` | S → C | Liste des entrées séparées par `\\\\n` |



Format d'une ligne dans `MSG\\\_LISTE\\\_REP` :

`<type>;<permissions>;<taille\\\_octets>;<nom>\\\\n`

\- `<type>` : `F` (fichier) ou `D` (dossier).

\- `<permissions>` : droits Unix en octal sur 4 chiffres.

\- `<taille\\\_octets>` : taille du fichier en octets (`0` pour un dossier).

\- `<nom>` : nom de l'élément sans chemin parent.



\### Transfert : envoi et téléchargement (`0x3X`)

| Code | Nom | Sens | Contenu de `donnees` |

| :--- | :--- | :--- | :--- |

| `0x30` | `MSG\\\_ENVOI\\\_INIT` | C → S | `mode` (1 octet) + `taille\\\_totale` (8 octets, `uint64\\\_t`) + `chemin\\\_relatif` |

| `0x31` | `MSG\\\_TELECH\\\_REQ` | C → S | `chemin\\\_relatif` du fichier ou dossier demandé |

| `0x32` | `MSG\\\_TELECH\\\_INIT` | S → C | `mode` (1 octet) + `taille\\\_totale` (8 octets, `uint64\\\_t`) + `chemin\\\_relatif` |

| `0x33` | `MSG\\\_BLOC` | C ↔ S | Données binaires du morceau de fichier (`1` à `4096` octets) |

| `0x34` | `MSG\\\_FIN\\\_FICHIER` | C ↔ S | Vide (`taille = 0`) — fin du fichier en cours |

| `0x35` | `MSG\\\_MKDIR` | C ↔ S | `chemin\\\_relatif` du dossier à créer (transferts récursifs) |

| `0x36` | `MSG\\\_FIN\\\_TRANSFERT` | C ↔ S | Vide (`taille = 0`) — fin complète de l'opération |



Valeurs du champ `mode` (1 octet) :

\- `0x00` : transfert brut (option `-u`).

\- `0x01` : transfert compressé avec `zlib` (option `-z`).



\### Suppression (`0x4X`)

| Code | Nom | Sens | Contenu de `donnees` |

| :--- | :--- | :--- | :--- |

| `0x40` | `MSG\\\_SUPPR\\\_REQ` | C → S | `chemin\\\_relatif` du fichier ou dossier à supprimer |



\## 3. Découpage en blocs (chunks)



Tout transfert de fichier respecte la procédure suivante :

1\. L'émetteur ouvre le fichier en mode binaire (`"rb"`) et le lit par tranches de \*\*`TAILLE\\\_BLOC = 4096` octets\*\* maximum.

2\. Si `mode == 0x01`, chaque tranche lue est compressée en mémoire via `zlib` (`compress()`) avant envoi, puis décompressée à la réception (`uncompress()`).

3\. Chaque tranche est encapsulée dans un message `MSG\\\_BLOC` (`0x33`) dont le champ `taille` indique la longueur exacte du bloc transmis.

4\. À la fin du fichier, l'émetteur envoie `MSG\\\_FIN\\\_FICHIER` (`0x34`, `taille = 0`).

5\. Une fois tous les fichiers et dossiers de l'opération traités, l'émetteur envoie `MSG\\\_FIN\\\_TRANSFERT` (`0x36`, `taille = 0`).



\## 4. Déroulement des échanges



\- \*\*Authentification :\*\* `MSG\\\_AUTH` → `MSG\\\_OK` (ou `MSG\\\_ERREUR` `0x51` puis fermeture).

\- \*\*Listing :\*\* `MSG\\\_LISTE\\\_REQ` → `MSG\\\_LISTE\\\_REP` (ou `MSG\\\_ERREUR`).

\- \*\*Envoi :\*\* `MSG\\\_ENVOI\\\_INIT` → `MSG\\\_OK` → boucle de `MSG\\\_BLOC` → `MSG\\\_FIN\\\_FICHIER` → `MSG\\\_FIN\\\_TRANSFERT` → `MSG\\\_OK`.

\- \*\*Téléchargement :\*\* `MSG\\\_TELECH\\\_REQ` → (`MSG\\\_MKDIR` si dossier) → `MSG\\\_TELECH\\\_INIT` → boucle de `MSG\\\_BLOC` → `MSG\\\_FIN\\\_FICHIER` → `MSG\\\_FIN\\\_TRANSFERT`.

\- \*\*Suppression :\*\* `MSG\\\_SUPPR\\\_REQ` → `MSG\\\_OK` (ou `MSG\\\_ERREUR`).

## 5\. Syntaxe CLI pour `-d` et `-r` (issue #26)

Les éléments distants à télécharger (`-d`) ou supprimer (`-r`) sont fournis en **arguments positionnels** (sans option) :

* **Téléchargement (`-d`) :** `ftp\_client -d -f <destination\_locale> <element\_distant\_1> \[element\_distant\_2 ...]`

  * Le client envoie une requête `MSG\_TELECH\_REQ` (`0x31`) par argument positionnel.
* **Suppression (`-r`) :** `ftp\_client -r <element\_distant\_1> \[element\_distant\_2 ...]`

  * Le client envoie une requête `MSG\_SUPPR\_REQ` (`0x40`) par argument positionnel.

