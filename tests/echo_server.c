#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "network.h"


/**
 * @brief Démarre un serveur TCP echo sur le port 2121.
 * @return 0 en cas de succès, 1 en cas d'erreur système.
 */
 
int main(void) {

    int opt = 1;
    int descripteur = socket(AF_INET, SOCK_STREAM, 0);//la fonction créer le socket : elle créer le point de communication

    if (descripteur < 0) {
        perror("socket");
        return 1;
    }
    
    if (setsockopt(descripteur, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {//la fonction permet au serveur de redémarer
        perror("setsockopt");
        close(descripteur);
        return 1;
    }

    struct sockaddr_in server_addr;//Paramétrage de la structure server_addr de type sockaddr_in
    memset(&server_addr, 0, sizeof(server_addr));//Mise de la structure à 0
    server_addr.sin_family = AF_INET;//Adresse Family Internet (on indique à linux que l'adresse est en IPV4)
    server_addr.sin_port = htons(2121);//Port d'écoute 2121, htons permet de convertir le Little Endian en Big Endian
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(descripteur, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {//Fonction attribuant le port 2121 au point de communication créer par socket
        perror("bind");//On effectue également un cast juste au dessus pour convertir l'adresse de notre structure en adresse générique
        close(descripteur);
        return 1;
    }

    if (listen(descripteur, 5) < 0) {// Mise en écoute du serveur sur le port ouvert par la fonction bind (2121) 
        perror("listen");//5 représente la place maximal en file d'attente
        close(descripteur);
        return 1;
    }

    int client_fd = accept(descripteur, NULL, NULL);//on ouvre une connexion privé entre le client et le serveur

    if (client_fd < 0) {//Acceptation d'un client sur le port 2121
        perror("accept");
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