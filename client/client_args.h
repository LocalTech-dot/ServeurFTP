#ifndef CLIENT_ARGS_H
#define CLIENT_ARGS_H

typedef enum {
    no_action,
    action_brutupload, //upload brut
    action_compressupload, //upload compressé
    action_download, //download
    action_remove, //remove
    action_interactive //interactive mode
} action;


typedef struct {
    char *server;
    int port;
    char *password;
    char *source;
    action client_action;//Ici on accueilera l'action sélectionner par le client
} client_option_t;

/**
* @brief affiche a l'utilisateur les differentes options et leurs descriptions
*/
void print_help(void);

/**
* @brief analyse les arguments saisie par l'utilisateur et rempli la structure client_option_t
* @param argc le nombre d'argument saisie par l'utilisateur
* @param argv le tableau contenant la chaine des arguments saisie par l'utilisateur
* @param optc  vers la structure que l'on va remplir
* @return 0 si le parsing est réussi, 1 si le client à demandé l'aide -h/--help et -1 si erreur (syntaxe, option inconnue ou autre)
*/
int fill_struct(int argc, char *argv[], client_option_t *optc);



#endif