#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <stdio.h>
#include "network.h"

ssize_t send_all(int fd, const void *buf, size_t len) {// voir Doxygen dans network.h pour les différents paramètres de la fonction
    size_t total_sent = 0;// on déclare une taille correspondant à la taille du message de type size_t pour correpondre au type de len
    const char *ptr = buf;//ici on convertit l'adresse de notre message en tableau de char pour pouvoir ajouter total_sent

    if (buf == NULL && len > 0) {// vérification de pointeur Null
        return -1;
    }

    while (total_sent < len) {// On boucle tant que la totalité du message n'est pas passé par send
        ssize_t sent = send(fd, ptr + total_sent, len - total_sent, 0);

        if (sent < 0) {
            perror("send");
            return -1;
        }
        if (sent == 0) {
            return -1;
        }
        if (sent > 0) {// On ajoute la taille envoyé à ce tour au compteur, si tout le message à été envoyé en une fois on quitte directement la boucle
            total_sent = total_sent + sent;
        }
    }
    return (ssize_t)total_sent;// La fonction à pour objectif de renvoyer le nombre d'octet envoyé
}

ssize_t recv_all(int fd, void *buf, size_t len) { // voir Doxygen dans network.h pour les différents paramètres de la fonction
    size_t total_recv = 0;
    char *ptr = buf;

    if (buf == NULL && len > 0) {// vérification de pointeur Null
        return -1;
    }

    while (total_recv < len) {// On boucle tant que la totalité du message n'a pas été recu
        ssize_t received = recv(fd, ptr + total_recv, len - total_recv, 0);

        if (received < 0) {
            perror("recv");
            return -1;
        }
        if (received == 0) {// Boucle permettant de sortir si received tombe à 0 alors qu'on est toujours dans la boucle (on ne recoit plus rien mais le message entier n'a pas été recu puisque si on est dans la boucle c'est que total_recv < len)
            if (total_recv == 0) {
                break;// Si total_received = 0 on break et on va donc renvoyer 0
            }
            return -1;// Cas erreur : message incomplet
        }
        if (received > 0) {// On ajoute la taille reçu à ce tour au compteur, si tout le message à été reçu en une fois on quitte directement la boucle
            total_recv = total_recv + received;
        }
    }
    return (ssize_t)total_recv;
}