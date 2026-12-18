# Aide-mémoire Git

## Le vocabulaire en 30 secondes

* **Dépôt (repo)** : le dossier du projet suivi par Git.
* **Commit** : une « photo » de ton code à un instant donné, avec un message.
* **Branche** : une version parallèle du code où tu travailles sans gêner les autres.
* **Push** : envoyer tes commits de ton PC vers GitHub.
* **Pull** : récupérer sur ton PC ce que les autres ont mis sur GitHub.
* **Pull Request (PR)** : demande sur GitHub pour fusionner ta branche dans `dev`, après relecture.

## Les 3 règles d'or

1. **On ne code JAMAIS directement sur `main` ou `dev`.** Toujours sur sa branche de tâche.
2. **On vérifie sa branche avant de coder** : `git status` (la 1re ligne indique la branche).
3. **On ne fusionne jamais sa propre PR sans relecture** d'un autre membre.

\---

## Première fois : récupérer le projet

```bash
git clone https://github.com/LocalTech-dot/ServeurFTP.git
cd ServeurFTP
git checkout dev
```

\---

## Je commence une NOUVELLE tâche

Remplace `12` et le nom par ceux de ton issue.

```bash
git checkout dev                         # 1. se placer sur dev
git pull origin dev                      # 2. récupérer le travail des autres
git checkout -b feature/12-recv-line     # 3. créer ma branche et s'y placer
```

Nom de branche : `type/numéro-description` (types : `feature`, `fix`, `docs`, `test`), en minuscules avec des tirets.

## Je reprends une tâche déjà commencée

```bash
git checkout feature/12-recv-line        # revenir sur ma branche
git pull origin feature/12-recv-line     # récupérer d'éventuels changements
```

\---

## Pendant que je code : sauvegarder mon travail

À faire souvent (au moins à chaque fonction terminée, et toujours en fin de séance).

```bash
git status                               # voir ce qui a changé
git add fichier.c fichier.h              # choisir les fichiers à sauvegarder
git commit -m "Ajoute recv\\\_line (lecture jusqu'à \\\\r\\\\n)"   # sauvegarder avec un message
git push                                 # envoyer sur GitHub
```

> La toute première fois sur une nouvelle branche, utilise `git push -u origin feature/12-recv-line`.

Un bon message de commit dit **ce qui a été fait** : « Ajoute la commande LIST », pas « modif » ni « ça marche ».

\---

## Ma tâche est terminée

1. Je vérifie que ça compile **sans warning** : `make`
2. Je teste mon code.
3. `git push` une dernière fois.
4. Sur GitHub : **Compare \& pull request**, destination **`dev`**.
5. Dans la description, j'écris `Closes #12` (numéro de mon issue).
6. Je demande à un autre membre de relire et d'approuver.
7. Une fois approuvée : bouton **Merge**, puis **Delete branch**.

## Après la fusion : nettoyage

```bash
git checkout dev
git pull origin dev
git branch -d feature/12-recv-line
```

\---

## Ma tâche dure plusieurs jours : rester à jour avec `dev`

Une fois de temps en temps (au moins tous les 2 jours) :

```bash
git fetch origin
git merge origin/dev
```

Cela évite d'avoir de gros conflits à la fin.

\---

## Ça ne marche pas ? (problèmes fréquents)

**« Je ne sais plus où j'en suis »**

```bash
git status        # branche actuelle + fichiers modifiés
git branch        # liste des branches (\\\* = celle où je suis)
git log --oneline # derniers commits
```

**« J'ai modifié des fichiers sur `dev` par erreur (sans commit) »**
Pas de panique, crée ta branche, tes modifications la suivent :

```bash
git checkout -b feature/12-recv-line
```

**« Le push est refusé (rejected) »**
Quelqu'un a poussé avant toi sur la même branche :

```bash
git pull
git push
```

**« Il y a un conflit (CONFLICT) »**
Git ne sait pas fusionner deux modifications au même endroit. Ouvre le fichier concerné, tu verras :

```
<<<<<<< HEAD
ta version
=======
la version de l'autre
>>>>>>> origin/dev
```

Garde ce qui est correct (souvent un mélange des deux), **supprime les 3 lignes de marqueurs** (`<<<<<<<`, `=======`, `>>>>>>>`), puis :

```bash
git add fichier.c
git commit
```

En cas de doute, **demande à un autre membre avant de continuer**, ne force rien.

**« Je veux annuler mes modifications sur un fichier » (attention : définitif)**

```bash
git restore fichier.c
```

**« Git dit que je ne peux pas changer de branche (changes would be overwritten) »**
Sauvegarde d'abord : `git add` + `git commit` sur la branche actuelle, puis change de branche.

\---



ligne de commande pour synthétiser uniquement le code pour une review par IA : 

```bash

find . -maxdepth 2 \\( -name "\*.c" -o -name "\*.h" -o -name "Makefile" -o -name "protocole.md" \\) -exec head -n 1000 {} + > projet.txt

```



## Ce qu'il ne faut JAMAIS faire

* `git push --force` (c'est de toute façon bloqué sur `main` et `dev`)
* Commiter des fichiers compilés (`\\\*.o`, exécutables). Le `.gitignore` est là pour ça.
* Coller le code de l'autre dans un message plutôt que de passer par Git.
* Travailler plusieurs jours sans commit ni push.

