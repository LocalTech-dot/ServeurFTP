#ifndef NETWORK_H
#define NETWORK_H

#define TAILLE_ENTETE 5
#define TAILLE_MAX 65536
#define NET_EOF -2


#include <stdint.h>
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


/**
* @brief créer et ouvre la socket d'écoute du serveur
* @param port Port TCP d'écoute imposé au serveur
* @return Renvoie un entier : le descripteur de la socket d'écoute ou -1 en cas d'erreur
*/
int net_listen(int port);

/**
* @brief Accepter une connexion entrante à partir de la socket d'écoute du serveur
* @param server_fd La socket d'écoute du serveur créer par net_listen
* @return Renvoie un entier : le descripteur dédié au client connecté ou -1 en cas d'erreur
*/
int net_accept(int server_fd);

/**
* @brief Résoudre l'hôte et se connecter au serveur
* @param host Une IP ou un nom DNS
* @param port Port TCP du serveur cible
* @return Renvoie un entier : le descripteur de la socket connecté ou -1 en cas d'erreur
*/
int net_connect(const char *host, int port);


/**
* @brief Envoie l'étiquette définie dans PROTOCOLE.md sur chaque message
* @param fd La socket sur laquelle on est connecté pour envoyé le message
* @param type Le code du message, définie dans PROTOCOLE.md pour la syntaxe
* @param buf Le pointeur vers les données à envoyer, il peut être NULL si on envoie une simple instruction
* @param len Le nombre d'octet à envoyer dans buf (doit être <= TAILLE_MAX)
* @return Renvoie un entier : 0 si le message est bien partie avec l'étiquette ou -1 en cas d'erreur
*/
int send_message(int fd, uint8_t type, const void *buf, uint32_t len);

/**
* @brief Reçois un message complet en lisant en priorité l'étiquette et en stockant dans le tampon la charge utile 
* @param fd La socket sur laquelle on est connecté pour recevoir le message
* @param type Adresse d'une variable uint8_t que la fonction va remplir avec le type reçu
* @param buf Tampon de destination pour stocker temporairement les données reçu
* @param max_len La taille maximal que buf peut accueillir
* @return Renvoie un entier : 0 si le message est bien partie avec l'étiquette ou -1 en cas d'erreur
*/
ssize_t recv_message(int fd, uint8_t *type, void *buf, uint32_t max_len);


#endif