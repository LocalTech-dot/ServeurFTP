#ifndef SAFE_PATH_H
#define SAFE_PATH_H

#include <stddef.h>


/**
* @brief Fonction vérifiant l'honneteté du chemin indiqué par l'utilisateur pour toute action effectué sur le serveur
* @param root Chemin de la racine du serveur
* @param rel_path Chemin relatif entré par le client
* @param out Tampon dans lequel on enverra un chemin absolu et sécurisé
* @param La taille maximal du tampon de sortie
* @return 0 si le chemin est sûr, on l'aura alors sécurisé dans out, -1 si le chemin était erroné ou interdit.
*/
int safe_path(const char *root, const char *rel_path, char *out, size_t out_size);

#endif