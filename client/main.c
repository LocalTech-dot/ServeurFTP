#include <stdio.h>
#include <stdlib.h>
#include "client_args.h"

int main(int argc, char *argv[]) {

    client_option_t optc;

    int retour = fill_struct(argc, argv, &optc);

    if (retour == 1) {
        return EXIT_SUCCESS;
    }

    if (retour != 0) {
        return EXIT_FAILURE;
    }

    printf("Configuration serveur :\n");

    printf("- Vous etes connecter à l'adresse %s sur le port %d\n", optc.server, optc.port);
    if (optc.source != NULL) {
        printf("- Vous êtes à l'emplacement %s\n", optc.source);
    } else {
        printf("- Aucun chemin n'a été spécifier\n");
    }

    printf("\n");

    printf("Vous avez sélectionner l'action suivante:\n");

    switch (optc.client_action) {
        case no_action:
            printf("Vous n'avez sélectionner aucune action\n");
            break;
        case action_brutupload:
            printf("Vous avez sélectionner l'envoie d'un fichier par envoie brut\n");
            break;
        case action_compressupload:
            printf("Vous avez sélectionné l'envoie d'un fichier par envoie compressé\n");
            break;
        case action_download:
            printf("Vous avez sélectionné le téléchargement d'un fichier\n");
            break;
        case action_remove:
            printf("Vous avez sélectionné la suppression d'un fichier\n");
            break;
        case action_interactive:
            printf("Vous avez sélectionné le mode interactif\n");
            break;
        default:
            return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}