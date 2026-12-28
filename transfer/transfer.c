#define _POSIX_C_SOURCE 200809L

#include "transfer.h"
#include "../network/network.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <unistd.h>

#ifndef MSG_BLOC
#define MSG_BLOC 0x33U
#endif

#ifndef MSG_FIN_FICHIER
#define MSG_FIN_FICHIER 0x34U
#endif

/** @brief Construit <dest>.part.<pid> dans le meme dossier. */
static int build_temp_path(const char *dest, char *out, size_t out_size) {
    int n;

    if (dest == NULL || out == NULL || out_size == 0) {
        return -1;
    }
    n = snprintf(out, out_size, "%s.part.%ld", dest, (long)getpid());
    return (n < 0 || (size_t)n >= out_size) ? -1 : 0;
}

/** @brief Ecrit exactement len octets dans un flux binaire. */
static int write_all_file(FILE *fp, const uint8_t *buf, size_t len) {
    size_t done = 0;

    while (done < len) {
        size_t n = fwrite(buf + done, 1, len - done, fp);
        if (n == 0) {
            perror("fwrite");
            return -1;
        }
        done += n;
    }
    return 0;
}

/**
 * @brief Envoie un fichier par blocs MSG_BLOC puis MSG_FIN_FICHIER.
 * @return 0 si OK, -1 sinon. 
*/
int transfer_send_file(int fd, const char *chemin, uint64_t total, transfer_progress_cb cb, void *ctx) {
    FILE *fp = NULL;
    uint8_t buf[TAILLE_BLOC];
    uint64_t envoyes = 0;
    int ret = -1;

    if (fd < 0 || chemin == NULL) {
        errno = EINVAL;
        return -1;
    }
    fp = fopen(chemin, "rb");
    if (fp == NULL) {
        perror("fopen");
        return -1;
    }
    if (cb != NULL) {
        cb(0, total, ctx);
    }

    while (1) {
        size_t lu = fread(buf, 1, TAILLE_BLOC, fp);

        if (lu > 0) {
            if (send_message(fd, (uint8_t)MSG_BLOC, buf, (uint32_t)lu) < 0) {
                goto cleanup;
            }
            envoyes += (uint64_t)lu;
            if (cb != NULL) {
                cb(envoyes, total, ctx);
            }
        }
        if (lu < TAILLE_BLOC) {
            if (ferror(fp)) {
                perror("fread");
                goto cleanup;
            }
            break;
        }
    }

    if (send_message(fd, (uint8_t)MSG_FIN_FICHIER, NULL, 0) < 0) {
        goto cleanup;
    }
    ret = 0;

cleanup:
    if (fp != NULL && fclose(fp) != 0) {
        perror("fclose");
        ret = -1;
    }
    return ret;
}

/**
 * @brief Recoit un fichier dans un .part.<pid> puis le renomme.
 * @return 0 si OK, -1 sinon.
 */
int transfer_recv_file(int fd, const char *chemin_final, uint64_t total, transfer_progress_cb cb, void *ctx) {
    char temp_path[PATH_MAX];
    FILE *fp = NULL;
    uint8_t buf[TAILLE_BLOC];
    uint64_t recus = 0;
    int keep_temp = 0;
    int ret = -1;

    if (fd < 0 || chemin_final == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (build_temp_path(chemin_final, temp_path, sizeof(temp_path)) < 0) {
        return -1;
    }
    fp = fopen(temp_path, "wb");
    if (fp == NULL) {
        perror("fopen");
        return -1;
    }
    keep_temp = 1;

    if (cb != NULL) {
        cb(0, total, ctx);
    }

    while (1) {
        uint8_t type = 0;
        ssize_t lu = recv_message(fd, &type, buf, TAILLE_BLOC);

        if (lu == NET_EOF || lu < 0) {
            goto cleanup;
        }
        if (type == (uint8_t)MSG_BLOC) {
            if (lu == 0 || (size_t)lu > TAILLE_BLOC || write_all_file(fp, buf, (size_t)lu) < 0) {
                goto cleanup;
            }
            recus += (uint64_t)lu;
            if (cb != NULL) {
                cb(recus, total, ctx);
            }
        } else if (type == (uint8_t)MSG_FIN_FICHIER) {
            if (lu != 0) {
                goto cleanup;
            }
            break;
        } else {
            goto cleanup;
        }
    }

    /* Fermer avant rename() pour vider les tampons. */
    if (fclose(fp) != 0) {
        perror("fclose");
        fp = NULL;
        goto cleanup;
    }
    fp = NULL;

    if (rename(temp_path, chemin_final) != 0) {
        perror("rename");
        goto cleanup;
    }
    keep_temp = 0;
    ret = 0;

cleanup:
    if (fp != NULL) {
        fclose(fp);
    }
    if (keep_temp) {
        remove(temp_path);
    }
    return ret;
}