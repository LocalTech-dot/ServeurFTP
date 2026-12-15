#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "network.h"

/**
 * @brief Démarre un client TCP echo sur le port 2121 et l'adresse 127.0.0.1
 * @return 0 en cas de succès, 1 en cas d'erreur système.
 */
int main(void) {

    int ret = 0;
    int descripteur_client = net_connect("127.0.0.1", 2121);

    if (descripteur_client < 0) {
        return 1;
    }


   FILE *f = fopen("tests/test_in.bin", "rb");
    if (f == NULL) {
        perror("fopen");
        close(descripteur_client);
        return 1;
    }

    char buffer[4096];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), f)) > 0) {
        if (send_all(descripteur_client, buffer, bytes_read) < 0) {
            fprintf(stderr, "Erreur lors de l'envoi\n");
            ret = 1;
            break;
        }
    }
    
    fclose(f);

    close(descripteur_client);// On ferme la connexion

    return ret;
 }