#ifndef TRANSFER_H
#define TRANSFER_H

#include <stdint.h>

#define TAILLE_BLOC 4096

/* Callback optionnel pour la barre/animation de progression */
typedef void (*transfer_progress_cb)(uint64_t envoyes, uint64_t total, void *ctx);

/**
 * @brief Envoie un fichier par blocs MSG_BLOC puis MSG_FIN_FICHIER.
 */
int transfer_send_file(int fd, const char *chemin, uint64_t total,
                       transfer_progress_cb cb, void *ctx);

/**
 * @brief Recoit un fichier dans un fichier temporaire puis le renomme.
 */
int transfer_recv_file(int fd, const char *chemin_final, uint64_t total,
                       transfer_progress_cb cb, void *ctx);

#endif