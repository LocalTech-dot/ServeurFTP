#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "network/network.h"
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

    printf("- Tentative de connexion à l'adresse %s sur le port %d\n", optc.server, optc.port);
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

    int descripteur = net_connect(optc.server, optc.port);

    if (descripteur < 0) {
        return EXIT_FAILURE;
    }

    printf("connexion au serveur réussi.\n");
    close(descripteur);
    return EXIT_SUCCESS;
}