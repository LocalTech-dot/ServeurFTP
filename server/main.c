#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <stdint.h>
#include <arpa/inet.h>

#include "network/network.h"
#include "server_args.h"
#include "cmd_list.h"
#include "auth.h"

static volatile sig_atomic_t stop_server = 0;//Stop server pour gérer un éventuel ctrl+c

void handle_sigint(int sig) {
    (void)sig;
    stop_server = 1;
}

int main(int argc, char *argv[]) {

    int ret = EXIT_SUCCESS;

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

    struct stat st;
    if ((stat(opts.root_path, &st)) !=0 ) {//la fonction stat rempli le chemin dans la structure st et va chercher les vrais information même dans le cas d'un lien symbolique
        perror("stat");
        return EXIT_FAILURE;
    }
    if (S_ISDIR(st.st_mode) == 0) {// On test si notre structure contient bien un dossier et pas un fichier
        fprintf(stderr, "Not a directory\n");
        return EXIT_FAILURE;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));// On initialise notre structure à 0.
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction");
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


    while (!stop_server) {
        int descripteur_client = net_accept(descripteur);
        if (descripteur_client < 0) {
            if (errno == EINTR) {
                continue;
            }
            ret = EXIT_FAILURE;
            break;
        }
        printf("Un client s'est connecté au serveur.\n");
        if (handle_auth(descripteur_client, opts.mdp) != 1) {
            close(descripteur_client);
            continue;
        }

        while (!stop_server) {
            uint8_t msg_type = 0;
            char payload[TAILLE_MAX] = {0};
            ssize_t n = recv_message(descripteur_client, &msg_type, payload, sizeof(payload));
            if ((n == NET_EOF) || (n < 0)) {
                break;
            }

            if (msg_type == 0x20) {
                handle_cmd_list(descripteur_client, 1, opts.root_path, payload, (size_t)n);
            } else {
                fprintf(stderr, "Commande non prise en charge\n");
                uint8_t buf_error[256];
                buf_error[0] = 0x55;
                const char *err_msg = "Commande non prise en charge";
                size_t err_len = strlen(err_msg);
                memcpy(&buf_error[1], err_msg, err_len);
                if (send_message(descripteur_client, 0x02, buf_error, (uint32_t)(err_len + 1)) < 0) {
                    break;
                }
            }
        }
        close(descripteur_client);
    }

    close(descripteur);
    
    return ret;

}

