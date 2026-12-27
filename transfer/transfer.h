#ifndef TRANSFER_H
#define TRANSFER_H

#include <stdint.h>

#define TAILLE_BLOC 4096
#define MSG_BLOC 0x33
#define MSG_FIN_FICHIER 0x34

typedef void (*progress_cb)(uint64_t alrd_trsf, uint64_t total_size, void *user_data);


/**
* @brief La fonction permet d'envoyer un fichier provenant de path par bloc sur la socket
* @param fd La socket de connexion
* @param path Le chemin du fichier local à envoyer
* @param cb Le callback de progression
* @param user_data Une contexte utilisateur pouvant être NULL (sert à ncurses)
* @return La fonction retourne 0 si tout s'est bien passé et -1 en cas d'erreur
*/
int transfer_send_file(int fd, const char *path, progress_cb cb, void *user_data);


/**
* @brief La fonction permet de recevoir des blocs pour reconstituer une fichier et l'envoyer vers dest_path
* @param fd La socket de connexion
* @param dest_path le chemin de destintion finale
* @param expected_size La taille totale attendu du fichier
* @param cb Le callback de progression
* @param user_data Une contexte utilisateur pouvant être NULL (sert à ncurses)
* @return La fonction retourne 0 si tout s'est bien passé et -1 en cas d'erreur
*/
int transfer_recv_file(int fd, const char *dest_path, uint64_t expected_size, progress_cb cb, void *user_data);


#endif