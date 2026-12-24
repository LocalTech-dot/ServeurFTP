#ifndef CLIENT_LIST_H
#define CLIENT_LIST_H

#include <stdint.h>
#include <stddef.h>


typedef struct file_entry_t {
    char type;
    char permissions[5];
    uint64_t size;
    char *name;
}file_entry_t;


/**
* @brief Demande la liste au server, elle servira plus tard pour ncurses.
* @param fd La socket pour se connecter au serveur
* @param path Chemin du répertoir à lister sur le sevrveur
* @param entries Notre structure alloué et rempli par la fonction avec les éléments de la liste
* @param count Place le nombre d'éléments  de la liste (et du tableau) dans count
* @return La fonction renvoie 0 si le tableau à été correctement alloué et -1 en cas d'erreur
 */
int client_list(int fd, const char *path, file_entry_t **entries, size_t *count);


/**
* @brief Libère proprement chaque entries[i].name puis le tableau entries
* @param entries Notre structure déclaré plus haut
* @param count Permet de connaitre le nombre d'éléments à libérer dans la boucle
*/
void free_file_entries(file_entry_t *entries, size_t count);


/**
* @brief On affiche notre tableau dans la console avant d'utiliser ncurses
* @param entries Notre structure déclaré plus haut
* @param count Pour afficher la vraible count également dans la console
 */
void print_file_entries(const file_entry_t *entries, size_t count);

#endif