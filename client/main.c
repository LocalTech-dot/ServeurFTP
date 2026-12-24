#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "network/network.h"
#include "client_args.h"

#define MSG_OK 0x01
#define MSG_ERREUR 0x02
#define MSG_AUTH 0x10
#define ERR_AUTH 0x51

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

    size_t pswd_len = strlen(optc.password);
    if (send_message(descripteur, MSG_AUTH, optc.password, (uint32_t)(pswd_len)) < 0) {
        fprintf(stderr, "erreur d'envoie\n");
        close(descripteur);
        return EXIT_FAILURE;
    }

    uint8_t type_resp;
    char buf[TAILLE_MAX + 1];
    ssize_t n = recv_message(descripteur, &type_resp, buf, TAILLE_MAX);
    if (n == NET_EOF) {
        fprintf(stderr, "le serveur à fermé la connexion avant de répondre\n");
        close(descripteur);
        return EXIT_FAILURE;
    }
        
    if (n < 0) {
        fprintf(stderr, "Erreur lors de la réception de la réponse du serveur\n");
        close(descripteur);
        return EXIT_FAILURE;
    }
    
    if (type_resp == MSG_ERREUR) {
        buf[n] = '\0';
        if (n > 1) {
            fprintf(stderr, "%s\n", buf + 1);
        } else {
            fprintf(stderr, "Authentification refusé\n");
        }
        close(descripteur);
        return EXIT_FAILURE;
    }
    if (type_resp == MSG_OK) {
        printf("Connexion et authentification réussi\n");
        close(descripteur);
        return EXIT_SUCCESS;
    } else {
        fprintf(stderr, "Réponse inatendu du serveur\n");
        close(descripteur);
        return EXIT_FAILURE;
    }
}