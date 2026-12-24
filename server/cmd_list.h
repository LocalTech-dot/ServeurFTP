#ifndef CMD_LIST_H
#define CMD_LIST_H

#include <stddef.h>

/**
 * @brief Traite une requete LIST (0x20) et envoie la reponse au client.
 * Verifie l'authentification, confine le chemin relatif dans root_dir,
 * lit le repertoire via opendir/readdir/stat et envoie MSG_LISTE_REP (0x21)
 * ou MSG_ERREUR (0x02) selon le protocole.
 * @param client_fd Descripteur du socket client connecte.
 * @param is_authenticated Indicateur non nul si le client est authentifie.
 * @param root_dir Chemin du repertoire racine servi (--root).
 * @param rel_path Chemin relatif demande par le client (peut etre vide).
 * @param rel_path_len Longueur en octets de rel_path.
 * @return 0 en cas de succes, -1 en cas d'erreur reseau ou interne.
 */

int handle_cmd_list(int client_fd, int is_authenticated, const char *root_dir, const char *rel_path, size_t rel_path_len);

#endif