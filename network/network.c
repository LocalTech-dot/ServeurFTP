#define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#include "network.h"


ssize_t send_all(int fd, const void *buf, size_t len) {
    size_t total_sent = 0;// on déclare une taille correspondant à la taille du message de type size_t pour correpondre au type de len
    const char *ptr = buf;//ici on converti l'adresse de notre message en tableau de char pour pouvoir ajouter total_sent

    if (buf == NULL && len > 0) {// vérification de pointeur Null
        fprintf(stderr, "send_all: tampon invalide (NULL)\n");
        errno = EINVAL;
        return -1;
    }

    while (total_sent < len) {// On boucle tant que la totalité du message n'est pas passé par send
        ssize_t sent = send(fd, ptr + total_sent, len - total_sent, MSG_NOSIGNAL);//MSG_NOSIGNAL est un flag qui permet d'éviter que le noyau renvoye sigpipe qui est un signal tuant le processus, send renvoie donc -1 et fixe errno = EPIPE

        if (sent < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("send_all: send");
            return -1;
        }
        if (sent == 0) {
            errno = EPIPE;
            return -1;
        }
        if (sent > 0) {// On ajoute la taille envoyé à ce tour au compteur, si tout le message à été envoyé en une fois on quitte directement la boucle
            total_sent = total_sent + sent;
        }
    }
    return (ssize_t)total_sent;// La fonction à pour objectif de renvoyer le nombre d'octet envoyé
}

ssize_t recv_all(int fd, void *buf, size_t len) { 
    size_t total_recv = 0;
    char *ptr = buf;

    if (buf == NULL && len > 0) {// vérification de pointeur Null
        errno = EINVAL;
        return -1;
    }

    while (total_recv < len) {// On boucle tant que la totalité du message n'a pas été recu
        ssize_t received = recv(fd, ptr + total_recv, len - total_recv, 0);

        if (received < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("recv_all: recv");
            return -1;
        }
        if (received == 0) {// Boucle permettant de sortir si received tombe à 0 alors qu'on est toujours dans la boucle (on ne recoit plus rien mais le message entier n'a pas été recu puisque si on est dans la boucle c'est que total_recv < len)
            if (total_recv == 0) {
                break;// Si total_received = 0 on break et on va donc renvoyer 0
            }
            fprintf(stderr, "recv_all: connexion fermee prematurement\n");
            errno = ECONNRESET;
            return -1;// Cas erreur : message incomplet
        }
        if (received > 0) {// On ajoute la taille reçu à ce tour au compteur, si tout le message à été reçu en une fois on quitte directement la boucle
            total_recv = total_recv + received;
        }
    }
    return (ssize_t)total_recv;
}

int net_listen(int port) {

    int  opt = 1; 
    
    if (port < 1 || port > 65535) { //vérification que le port est correct
        fprintf(stderr, "port incorrect\n");
        return -1;
    }

    int sd = socket(AF_INET, SOCK_STREAM, 0); // ouverture de la socket d'écoute

    if (sd < 0) {
        perror("socket");
        return -1;
    }

    if (setsockopt(sd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {//setsockopt pour permettre de réutiliser immédiatement le port après un arrêt du serveur
        perror("setsockopt");
        close(sd);
        return -1;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));//On met notre structure à 0
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {//Liaison de la socket d'écoute avec la structure
        perror("bind");
        close(sd);
        return -1;
    }

    if (listen(sd, 10) < 0) { //On écoute sur la socket avec une file d'attente de 10
        perror("listen");
        close(sd);
        return -1;
    }
    return sd;
}

int net_accept(int server_fd) {

    if (server_fd < 0) {//Vérification que la socket est correct
        fprintf(stderr, "erreur : socket errone\n");
        return -1;
    }

    int client_fd = accept(server_fd, NULL, NULL);//On ne stock pas l'adresse ip et le port du client

    if (client_fd < 0) {
        if (errno != EINTR) {
            perror("accept");
        }
        return -1;
    }

    return client_fd;
}

int net_connect(const char *host, int port) {

    char local_tab[6];// Allocation d'un tableau pour la conversion du port pour getaddrinfo

    if (host == NULL || host[0] == '\0' || port < 1 || port > 65535) {
        fprintf(stderr, "erreur d'argument\n");
        return -1;
    }

    snprintf(local_tab, sizeof(local_tab), "%d", port);//Conversion du port en tableau de caractère pour getaddrinfo

    struct addrinfo result;
    struct addrinfo *res = NULL;// le pointeur vers la tête de la liste chainée des addresses trouvée par getaddrinfo
    memset(&result, 0, sizeof(result));
    result.ai_family = AF_INET;//On se met en IPv4
    result.ai_socktype = SOCK_STREAM;// Et on annonce l'utilisation du protocole TCP


    int status = getaddrinfo(host, local_tab, &result, &res);// getaddrinfo alloue dynamiquement une liste chaînée de résultats où chaque maillon est une struct addrinfo.
    if (status != 0) {
        fprintf(stderr, "%s\n", gai_strerror(status));
        return -1;
    }
    int sd = -1;
    struct addrinfo *p;//pointeur d'itération sur chaque adresse candidate de la liste chaînée

    for (p=res; p!=NULL; p=p->ai_next) {
        sd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sd < 0) {
            continue;
        }
        if (connect(sd, p->ai_addr, p->ai_addrlen) == 0) {// Dans ce cas on à trouver une connexion
            break;
        } else {
            close(sd);// Échec sur cette adresse : on ferme la socket avant de tester l'adresse suivante
            sd = -1;
        }

    }

    freeaddrinfo(res);// On libère notre structure car getaddrinfo alloue dynamiquement il faut donc libérer

    if (sd == -1) {
        fprintf(stderr, "aucune réponses, connexion échoué\n");
        return -1;
    }

    return sd;
}

int send_message(int fd, uint8_t type, const void *buf, uint32_t len) {

    if (fd < 0) {
        errno = EINVAL; // On renvoie que le type d'argument passé à la fonction est invalide
        return -1;
    }

    if (buf == NULL && len > 0) {// Un message vide (len == 0) à le droit d'avoir un buf NULL
        errno = EINVAL; // On renvoie que le type d'argument passé à la fonction est invalide
        return -1;
    }

    if (len > TAILLE_MAX) {
        errno = EMSGSIZE; //EMSGSIZE est le code d'erreur pour spécifier un message trop long
        return -1;
    }

    uint8_t header[TAILLE_ENTETE]; // On utilise un tableau de 5 octet pour éviter le padding
    uint32_t net_len = htonl(len); // On déclare une entier de 32 bits qui stocke la longueur de notre message directement converti en format réseau

    header[0] = type; // On stocke le type dans le premier octet de notre étiquette comme décrit dans PROTOCOLE.md
    memcpy(&header[1], &net_len, sizeof(net_len)); //On stocke donc la lopngueur de notre message
    if (send_all(fd, header, TAILLE_ENTETE) < 0) {
        return -1;
    }

    if (len > 0) {
        if (send_all(fd, buf, len) < 0) {
            return -1;
        }
    }

    return 0;

}

ssize_t recv_message(int fd, uint8_t *type, void *buf, uint32_t max_len) {

    if (fd < 0 || type == NULL) {
        errno = EINVAL;
        return -1;
    }

    if (buf == NULL && max_len > 0) {
        errno = EINVAL;
        return -1;
    }

    uint8_t header[TAILLE_ENTETE]; // On utilise un tableau de 5 octet pour éviter le padding

    ssize_t code_retour = recv_all(fd, header, TAILLE_ENTETE); //recv_all renvoie un entier que l'on peut tester pour vérifier que le message a été correctement reçu, ssize_t pour un entier signé

    if (code_retour == 0) {
        return NET_EOF;
    } else if (code_retour < 0) {
        fprintf(stderr, "erreur de recv_all\n");
        return -1;
    }

    *type = header[0]; // On copie le type stocké dans l'étiquette dans notre pointeur dédié

    uint32_t net_len; // Déclaration de l'entier stockant la longueur du message
    memcpy(&net_len, &header[1], sizeof(net_len)); // On copie cette information dans net_len
    uint32_t len = ntohl(net_len); //Ici on re converti de l'ordre réseau vers l'ordre hote de la machine

    if (len > TAILLE_MAX || len > max_len) {// On refuse de lire le corp pour éviter tout buffer overflow
        fprintf(stderr, "oversizing\n");
        errno = EMSGSIZE;
        return -1;
    }

    if (len == 0) {
        return 0;
    }

    ssize_t message = recv_all(fd, buf, len); // Pareil que send_all, recv_all renvoie un entier de test

    if (message == 0) {
        fprintf(stderr, "connexion coupée avant réception du corps\n");
        errno = ECONNRESET;
        return -1;
    }

    if (message < 0) {
        fprintf(stderr, "erreur lors de la réception du corps du message\n");
        return -1;
    }

    return (ssize_t)len;
}