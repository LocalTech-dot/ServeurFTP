#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h> 
#include <stddef.h> 
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#include <limits.h>

#include "transfer.h"
#include "network/network.h"

int transfer_send_file(int fd, const char *path, progress_cb cb, void *user_data) {

    if ((fd < 0) || (path == NULL) || (path[0] == '\0')) { // Vérification usuelle
        errno = EINVAL;
        return -1;
    }

    FILE *f = fopen(path, "rb"); //On ouvre le fichier en mode lecture binaire
    if (f == NULL) {
        perror("fopen");
        return -1;
    }

    struct stat st;// st est une structure destiné à recevoir des informations sur un fichier

    if (fstat(fileno(f), &st) != 0) { // On va chercher le descripteur de notre fichier et on rempli notre structure avec
        perror("fstat");
        fclose(f);
        return -1;
    }

    uint64_t total_size = (uint64_t)st.st_size;

    uint8_t buf[TAILLE_BLOC];
    uint64_t total_sent = 0;
    size_t bytes_read;

    while ((bytes_read = fread(buf, 1, sizeof(buf), f)) > 0) {// On boucle tant que la totalité des octets n'ont pas été envoyé

        if (send_message(fd, MSG_BLOC, buf, (uint32_t)bytes_read) < 0) {// On envoie le maximum (taille bloc)
            fclose(f);
            return -1;
        }

        total_sent += bytes_read;// On incrémente le compteur

        if (cb != NULL) {
            cb(total_sent, total_size, user_data);// S'il existe on envoie les informations à notre callback
        }
    }

    if (ferror(f)) {
        fprintf(stderr, "erreur disque pendant la lecture\n");
        fclose(f);
        return -1;
    }
    fclose(f);

    if (total_size == 0 && cb != NULL) {
        cb(0, 0, user_data);
    }

    if (send_message(fd, MSG_FIN_FICHIER, NULL, 0) < 0) {// On envoie un message de taille vide pour dire au au client que le fichier à été envoyé en totalité
        return -1;
    }
    
    return 0;
}

int transfer_recv_file(int fd, const char *dest_path, uint64_t expected_size, progress_cb cb, void *user_data) {

    if ((fd < 0) || (dest_path == NULL) || (dest_path[0] == '\0')) { // Vérification usuelle
        errno = EINVAL;
        return -1;
    }

    char tmp_path[PATH_MAX];
    int written = snprintf(tmp_path, sizeof(tmp_path), "%s.part", dest_path);
    if (written < 0 || written >= (int)sizeof(tmp_path)) {
        errno = ENAMETOOLONG;
        return -1;
    }

    FILE *f = fopen(tmp_path, "wb");

    if (f == NULL) {
        perror("fopen");
        return -1;
    }

    uint8_t buf[TAILLE_BLOC];
    uint8_t msg_type = 0;
    uint64_t total_recv = 0;

    while (1) {
        ssize_t n = recv_message(fd, &msg_type, buf, TAILLE_BLOC);

        if ((n == NET_EOF) || (n < 0)) {// erreur réseau
            fclose(f);
            unlink(tmp_path);
            return -1;
        }

        if (msg_type == MSG_FIN_FICHIER) {
            if (n != 0) {
                fclose(f);
                unlink(tmp_path);
                return -1;
            }
            break;
        }

        if (msg_type == MSG_BLOC) {
            if (n <= 0) {
                fclose(f);
                unlink(tmp_path);
                return -1;
            }

            if ((size_t)n > fwrite(buf, 1, (size_t)n, f)) {
                perror("fwrite");
                fclose(f);
                unlink(tmp_path);
                return -1;
            }

            total_recv += (uint64_t)n;

            if (cb != NULL) {
                cb(total_recv, expected_size, user_data);
            }
        } else {
            fclose(f);
            unlink(tmp_path);
            return -1;
        }
    }

    if (fclose(f) != 0) {
        perror("fclose");
        unlink(tmp_path);
        return -1;
    }

    if (rename(tmp_path, dest_path) != 0) {
        perror("rename");
        unlink(tmp_path);
        return -1;
    }

    if (expected_size == 0 && cb != NULL) {
        cb(0, 0, user_data);
    }

    return 0;

}
