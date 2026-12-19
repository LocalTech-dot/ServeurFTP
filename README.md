# ServeurFTP

Projet d'étude réalisé dans le cadre de l'UE **LP25** à l'**UTBM** (semestre A26).
Il s'agit d'un **serveur FTP et de son client** écrits en **C**, permettant d'envoyer, télécharger et supprimer des fichiers et des répertoires via **TCP**, avec une interface interactive **ncurses** et une compression optionnelle via **zlib**.

---

## Prérequis et dépendances

Le code est conçu pour compiler et fonctionner sous **Linux** (Debian / Ubuntu ou WSL).
Installez les outils de compilation et les bibliothèques de développement nécessaires :

```bash
sudo apt update
sudo apt install build-essential libncurses-dev zlib1g-dev valgrind