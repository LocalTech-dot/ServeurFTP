#ifndef NETWORK_H
#define NETWORK_H

#include <stddef.h>
#include <sys/types.h>

/**
 * @brief Envoie la totalite d'un tampon sur une socket TCP.
 * Boucle sur send() jusqu'a ce que len octets soient envoyes ou qu'une
 * erreur survienne.
 * @param fd Descripteur de fichier de la socket connectee.
 * @param buf Pointeur vers les donnees a envoyer.
 * @param len Nombre total d'octets a envoyer.
 * @return Le nombre total d'octets envoyes (len), ou -1 en cas d'erreur.
 * @details La variable errno est utilisé pour détailler les erreurs, notament avce l'utilisation du flag MSG_NOSIGNAL pour éviter que le noyau ne tue le processus avec SIGPIPE
 * errno peut renvoyer trois valeur dans cette fonction :
 * EINVAL : argument invalide
 * EINTR : appel système interrompue, on relance automatiquement avec continue
 * EPIPE : tentative d'écriture dans une socket fermée par le client
 */
ssize_t send_all(int fd, const void *buf, size_t len);

/**
 * @brief Recoit exactement len octets depuis une socket TCP.
 *
 * Boucle sur recv() jusqu'a obtenir len octets, que la connexion soit fermee
 * par le pair, ou qu'une erreur survienne.
 * @param fd Descripteur de fichier de la socket connectee.
 * @param buf Pointeur vers le tampon de reception (taille >= len).
 * @param len Nombre exact d'octets attendus.
 * @return Le nombre total d'octets recus, 0 si la connexion est fermee proprement avant le premier octet, ou -1 en cas d'erreur / coupure prematuree.
 * @details La variable errno est utilisé pour détailler les erreurs
 * EINVAL : argument invalide
 * EINTR : appel système interrompue, on relance automatiquement avec continue
 * ECONNRESET : connexion réinitialisé par le pair
 */
ssize_t recv_all(int fd, void *buf, size_t len);

#endif