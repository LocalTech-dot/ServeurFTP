#ifndef SERVER_ARGS_H
#define SERVER_ARGS_H

#include <stdbool.h>

typedef struct {
    int port;
    char *mdp;
    char *root_path;
    bool multi_client;
} server_option_t;


/**
* @brief affiche a l'utilisateur les differentes options et leurs descriptions
*/
void print_help(void);

/**
* @brief analyse les arguments saisie par l'utilisateur et rempli la structure server_option_t
* @param argc le nombre d'argument saisie par l'utilisateur
* @param argv le tableau contenant la chaine des arguments saisie par l'utilisateur
* @param opts  vers la structure que l'on va remplir
* @return 0 si on demarre le serveur(option valide), 1 si l'utilisateur demande l'aide et -1 si il y a eu une erreur de saisie ou autre.
*/
int fill_struct(int argc, char *argv[], server_option_t *opts);

#endif