#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

#include "client_list.h"
#include "network/network.h"

int client_list(int fd, const char *path, file_entry_t **entries, size_t *count) {

    if ((fd < 0) || (entries == NULL) || (count == NULL)) {
        return -1;
    }

    if (path == NULL) {
        path = ".";
    }

    *entries = NULL;
    *count = 0;

    if (send_message(fd, 0x20, path, strlen(path)) < 0) { //On envoie le chemin dont on veut avoir le listing
        return -1;
    }
    uint8_t resp_type;
    char *buf = malloc(TAILLE_MAX + 1);
    if (buf == NULL) {
        return -1;
    }

    ssize_t bytes_received = recv_message(fd, &resp_type, buf, TAILLE_MAX);// On recoit les données, séparé par des ;

    if (bytes_received < 0) {
        free(buf);
        return -1;
    }

    if (resp_type == 0x02) { // MSG_ERR
        buf[bytes_received] = '\0';

        if (bytes_received > 0) {
            fprintf(stderr, "%s\n", buf + 1);
        }
        free(buf);

        return -1;
    }

    if (resp_type != 0x21) { // MSG_LIST_REP
        fprintf(stderr, "unexpected response from the server\n");
        free(buf);
        return -1;
    }

    if (bytes_received == 0) {
        free(buf);
        return 0;
    }

    buf[bytes_received] = '\0';

    int nb_lignes = 0;

    for (ssize_t i=0; i<bytes_received; i++) {
        if (buf[i] == '\n') {
            nb_lignes++;
        }
    }

    if (nb_lignes == 0) {
        free(buf);
        return 0;
    }

    file_entry_t *tab = malloc((size_t)nb_lignes * sizeof(file_entry_t));
    if (tab == NULL) {
        free(buf);
        return -1;
    }

    char *line = buf;
    size_t i = 0;

    while (i < (size_t)nb_lignes) {

        char *end = strchr(line, '\n');// On cherche d'abord la fin de la ligne pour comencer le découpage
        if (end == NULL) {
            break;
        }
        *end = '\0';
        char *p1 = strchr(line, ';');// On découpe notre premiere case:le type
        if (p1 == NULL) {
            free_file_entries(tab, i);
            free(buf);
            return -1;
        }
        *p1 = '\0';

        char *p2 = strchr(p1 + 1, ';');//Deuxième case les permissions
        if (p2 == NULL) {
            free_file_entries(tab, i);
            free(buf);
            return -1;
        }
        *p2 = '\0';

        char *p3 = strchr(p2 + 1, ';');//Troisième case la taille
        if (p3 == NULL) {
            free_file_entries(tab, i);
            free(buf);
            return -1;
        }
        *p3 = '\0';

        tab[i].type = line[0];// Ici on rempli notre structure avec les pointeurs que l'on à placé précédemment.
        strncpy(tab[i].permissions, p1 + 1, 4);
        tab[i].permissions[4] = '\0';
        tab[i].size = strtoull(p2 + 1, NULL, 10);
        tab[i].name = malloc(strlen(p3 + 1) + 1);
        
        if (tab[i].name == NULL) {
            free_file_entries(tab, i);
            free(buf);
            return -1;
        }

        strcpy(tab[i].name, p3 + 1); // p3 + 1 pointe donc sur le nom.
        i++;
        line = end + 1;
    }

    free(buf);
    *entries = tab;// On place notre tableau de structure dans le paramètre de la fonction.
    *count = i;
    return 0;
}

void free_file_entries(file_entry_t *entries, size_t count) {
    if (entries == NULL) {
        return;
    }

    for (size_t i=0; i<count; i++) {
        free(entries[i].name);
    }

    free(entries);
}

void print_file_entries(const file_entry_t *entries, size_t count) {
    if ((entries == NULL) || (count == 0)) {
        fprintf(stderr, "dossier vide\n");
        return;
    }

    for (size_t i=0; i<count; i++) {
        printf("%c %s %llu %s\n", entries[i].type, entries[i].permissions, (unsigned long long)entries[i].size, entries[i].name);
    }
}