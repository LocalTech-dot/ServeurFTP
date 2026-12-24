#include "cmd_list.h"
#include "safe_path.h"
#include "../network/network.h"

#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MSG_ERREUR       0x02
#define MSG_LISTE_REP    0x21
#define ERR_AUTH         0x51
#define ERR_CHEMIN       0x52
#define ERR_INTROUVABLE  0x53
#define ERR_DROITS       0x54
#define ERR_INTERNE      0x55

/* Envoie un message d'erreur (0x02) avec un code (0x51..0x55) et un texte court */
static int send_list_error(int fd, uint8_t code, const char *text) {
    uint8_t payload[256]; /* 1 octet de code + texte */
    size_t text_len = 0;

    if (text != NULL) {
        text_len = strlen(text);
        if (text_len > sizeof(payload) - 1) {
            text_len = sizeof(payload) - 1; /* Tronque si trop long */
        }
    }

    payload[0] = code;

    if (text_len > 0) {
        memcpy(&payload[1], text, text_len);
    }

    return send_message(fd, MSG_ERREUR, payload, (uint32_t)(1 + text_len));
}

/* Ajoute une ligne formatee au tampon dynamique en respectant TAILLE_MAX */
static int append_line(char **buf, size_t *len, size_t *cap, const char *line) {
    size_t line_len = strlen(line);
    size_t needed = *len + line_len;
    char *tmp;

    if (needed > TAILLE_MAX) {
        return -1; /* Depasse la taille max du protocole */
    }

    if (needed + 1 > *cap) {
        size_t new_cap = (*cap == 0) ? 1024u : *cap;
        while (new_cap < needed + 1) {
            new_cap = (new_cap * 2u > TAILLE_MAX + 1) ? (TAILLE_MAX + 1) : new_cap * 2u;
        }

        tmp = realloc(*buf, new_cap); /* Passe par tmp pour ne pas perdre *buf */
        if (tmp == NULL) {
            return -1;
        }

        *buf = tmp;
        *cap = new_cap;
    }

    memcpy(*buf + *len, line, line_len);
    *len += line_len;
    (*buf)[*len] = '\0';
    return 0;
}

int handle_cmd_list(int client_fd, int is_authenticated, const char *root_dir, const char *rel_path, size_t rel_path_len) {
    char rel_buf[PATH_MAX];
    char resolved_path[PATH_MAX];
    DIR *dir;
    struct dirent *entry;
    char *listing_buf = NULL;
    size_t listing_len = 0;
    size_t listing_cap = 0;

    /* Verifications de base */
    if (root_dir == NULL) {
        return -1;
    }

    if (!is_authenticated) {
        return send_list_error(client_fd, ERR_AUTH, "Client non authentifie");
    }

    if (rel_path == NULL && rel_path_len > 0) {
        return send_list_error(client_fd, ERR_CHEMIN, "Chemin invalide");
    }

    if (rel_path_len >= sizeof(rel_buf)) {
        return send_list_error(client_fd, ERR_CHEMIN, "Chemin trop long");
    }

    /* Preparation et securisation du chemin dans root_dir */
    if (rel_path_len == 0 || rel_path[0] == '\0') {
        snprintf(rel_buf, sizeof(rel_buf), "."); /* Racine par defaut */
    } else {
        memcpy(rel_buf, rel_path, rel_path_len);
        rel_buf[rel_path_len] = '\0';
    }

    if (safe_path(root_dir, rel_buf, resolved_path, sizeof(resolved_path)) != 0) {
        return send_list_error(client_fd, ERR_CHEMIN, "Chemin interdit ou hors racine");
    }

    /* Ouverture du dossier */
    dir = opendir(resolved_path);
    if (dir == NULL) {
        if (errno == ENOENT || errno == ENOTDIR) {
            return send_list_error(client_fd, ERR_INTROUVABLE, "Dossier introuvable");
        }
        if (errno == EACCES) {
            return send_list_error(client_fd, ERR_DROITS, "Acces au dossier refuse");
        }
        return send_list_error(client_fd, ERR_INTERNE, "Erreur ouverture dossier");
    }

    /* Lecture du dossier et formatage des lignes */
    errno = 0;

    while ((entry = readdir(dir)) != NULL) {
        char entry_path[PATH_MAX];
        struct stat st;
        char line[PATH_MAX + 64];
        char type_char;
        unsigned long long size_val;
        int n;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue; /* Ignore . et .. */
        }

        n = snprintf(entry_path, sizeof(entry_path), "%s/%s", resolved_path, entry->d_name);

        if (n < 0 || (size_t)n >= sizeof(entry_path) || stat(entry_path, &st) != 0) {
            errno = 0;
            continue; /* Ignore une entree illisible ou trop longue */
        }

        if (S_ISDIR(st.st_mode)) {
            type_char = 'D';
            size_val = 0;
        } else if (S_ISREG(st.st_mode)) {
            type_char = 'F';
            size_val = (unsigned long long)st.st_size;
        } else {
            continue; /* Ignore les autres types */
        }

        n = snprintf(line, sizeof(line), "%c;%04o;%llu;%s\n",
                     type_char, (unsigned int)(st.st_mode & 07777u), size_val, entry->d_name);

        if (n < 0 || (size_t)n >= sizeof(line) ||
            append_line(&listing_buf, &listing_len, &listing_cap, line) != 0) {
            closedir(dir);
            free(listing_buf);
            return send_list_error(client_fd, ERR_INTERNE, "Listing trop grand ou memoire pleine");
        }
        errno = 0;
    }

    if (errno != 0) {
        closedir(dir);
        free(listing_buf);
        return send_list_error(client_fd, ERR_INTERNE, "Erreur lecture dossier");
    }

    closedir(dir);

    /* Envoi de la reponse MSG_LISTE_REP (0x21) et nettoyage */
    if (send_message(client_fd, MSG_LISTE_REP, listing_buf, (uint32_t)listing_len) != 0) {
        free(listing_buf);
        return -1;
    }

    free(listing_buf);
    return 0;
}