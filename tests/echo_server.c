#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "network.h"


/**
 * @brief Démarre un serveur TCP echo sur le port 2121.
 * @return 0 en cas de succès, 1 en cas d'erreur système.
 */
 
int main(void) {

    int descripteur = net_listen(2121);

    if (descripteur < 0) {
        return 1;
    }

    int client_fd = net_accept(descripteur);//on ouvre une connexion privé entre le client et le serveur

    if (client_fd < 0) {//Acceptation d'un client sur le port 2121
        close(descripteur);
        return 1;
    }


    FILE *f = fopen("tests/test_out.bin", "wb");
    if (f == NULL) {
        perror("fopen");
        close(client_fd);
        close(descripteur);
        return 1;
    }

    char buffer[4096];//allocation de l'espace nécessaire pour accueilir le message

    while (1) {
        ssize_t bytes_read = recv_all(client_fd, buffer, sizeof(buffer));
        if (bytes_read == 0) {
            break;
        }
        if (bytes_read < 0) {
            perror("recv_all");
            break;
        }
        fwrite(buffer, 1, (size_t)bytes_read, f);
    }
    fclose(f);

    close(client_fd);//On ferme bien les deux descripteurs
    close(descripteur);

    return 0;

}