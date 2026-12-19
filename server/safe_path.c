#define _XOPEN_SOURCE 700
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <errno.h>

#include "safe_path.h"

int safe_path(const char *root, const char *rel_path, char *out, size_t out_size) {

    if (root == NULL || rel_path == NULL || out == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (!(out_size > 0)) {
        errno = EINVAL;
        return -1;
    }

    if (root[0] == '\0' || rel_path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }

    if (rel_path[0] == '/') {//chemin absolu
        errno = EACCES;
        return -1;
    }

    char tab_root[PATH_MAX];
    if (realpath(root, tab_root) == NULL) {// La fonction realpath converti root en un chemin absolu, elle range ce chemin converti dans tab_root
        return -1;
    }

    size_t rel_len = strlen(rel_path);

    if (rel_len >= 2) {// on va tester entre autres rel_len - 1 ors size_t ne peut pas être négatif
        for (size_t i=0; i<rel_len-1; i++) {
            if ((rel_path[i] == '.') && (rel_path[i + 1] == '.') && ((i == 0) || (rel_path[i - 1] == '/')) && ((rel_path[i+2] == '/') || (rel_path[i+2] == '\0'))) {// On bloque les .. utilisé comme segment de remonté tout en laissant les noms de fichier légitime
                errno = EACCES;
                return -1;
            }
        }
    }

    

    char tab_rel_path[PATH_MAX];
    int carareturn = snprintf(tab_rel_path, PATH_MAX, "%s/%s", tab_root, rel_path);
    if (carareturn > PATH_MAX - 1 || carareturn < 0) {
        errno = ENAMETOOLONG;
        return -1;
    }
    
    char final_path[PATH_MAX];
    if (realpath(tab_rel_path, final_path) == NULL) {// Ici on utilise la fonction realpath pour suivre et convertir les liens symbolique pour voir où ils mènent réellement
        return -1;
    }

    size_t final_size = strlen(tab_root);
    if (strncmp(final_path, tab_root, final_size) != 0) {// On vérifie que le chemin résolu commence toujours par la racine tab_root
        errno = EACCES;
        return -1;
    }

    if (final_size != 1 || tab_root[0] != '/') {// On vérifie que la racine n'est pas /
        if ((final_path[final_size] != '/') && (final_path[final_size] != '\0')) {// On s'assure qu'on est bien dans le dossier racine ou sur la racine même
            errno = EACCES;
            return -1;
        }
    }

    if (strlen(final_path) + 1 > out_size) {
        errno = ENAMETOOLONG;
        return -1;
    }
    
    memcpy(out, final_path, strlen(final_path) + 1);

    return 0;

}