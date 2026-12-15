#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "network.h"

/**
 * @brief Démarre un client TCP echo sur le port 2121 et l'adresse 127.0.0.1
 * @return 0 en cas de succès, 1 en cas d'erreur système.
 */
 int main(void) {

    int ret = 0;

    int descripteur_client = socket(AF_INET, SOCK_STREAM, 0);
    
    if (descripteur_client < 0) {
        perror("socket");
        return 1;
    }

    struct sockaddr_in server_addr;//Création de la structure server_addr de type sockaddr_in
    memset(&server_addr, 0, sizeof(server_addr));//Mise de la structure à 0
    server_addr.sin_family = AF_INET;//Adresse Family Internet (on indique à linux que l'adresse est en IPV4)
    server_addr.sin_port = htons(2121);

    if (inet_pton(server_addr.sin_family, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        perror("inet_pton");
        close(descripteur_client);
        return 1;
    }

    if (connect(descripteur_client, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        close(descripteur_client);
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