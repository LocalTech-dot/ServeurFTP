#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "network/network.h"
#include "server_args.h"

int main(int argc, char *argv[]) {

    server_option_t opts;//on déclare notre structure
    int status = 0;// on initialise un entier qui stockeras le résultat de fill_struct pour pouvoir tester les différents renvoie de cette fonction
    status = fill_struct(argc, argv, &opts);

    if (status == 1) {
        return EXIT_SUCCESS;//fill_struc à déjà afficher l'aide avec print_help donc on peut quitter sans soucis
    }

    if (status != 0) {
        return EXIT_FAILURE;//Si fill structure renvoie -1 (ou autre chose d'inconnue) on quitte avec erreur
    }

    if (opts.mdp == NULL || opts.mdp[0] == '\0') {
        fprintf(stderr, "Erreur : le mot de passe est obligatoire (-p).\n");
        return EXIT_FAILURE;
    }

    printf("Port : %d\n", opts.port);// Pour vérifier que la fonction fill_struct à correctement rempli notre structure
    printf("Root Path : %s\n", opts.root_path);

    if (opts.multi_client) {
        printf("Multi : actif\n");
    } else {
        printf("Multi : inactif\n");
    }

    int descripteur = net_listen(opts.port);
    if (descripteur < 0) {
        return EXIT_FAILURE;
    }

    int descripteur_client = net_accept(descripteur);
    if (descripteur_client < 0) {
        close(descripteur);
        return EXIT_FAILURE;
    }

    printf("Un client s'est connecté au serveur.\n");
    close(descripteur);
    close(descripteur_client);
    
    return EXIT_SUCCESS;

}