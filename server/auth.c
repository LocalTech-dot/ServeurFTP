#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "network/network.h"
#include "server/auth.h"

#define MSG_OK 0x01
#define MSG_ERREUR 0x02
#define MSG_AUTH 0x10
#define ERR_AUTH 0x51
#define MAX_AUTH_ATTEMPTS 3

static int send_auth_error(int fd, const char *text) {
    uint8_t payload[256];
    size_t text_len = 0;

    if (text != NULL) {
        text_len = strlen(text);
        if (text_len > sizeof(payload) - 1) {
            text_len = sizeof(payload) - 1; 
        }
    }

    payload[0] = ERR_AUTH;

    if (text_len > 0) {
        memcpy(&payload[1], text, text_len);
    }

    return send_message(fd, MSG_ERREUR, payload, (uint32_t)(1 + text_len));
}

int handle_auth(int client_fd, const char *expected_pswd) {

    if ((client_fd < 0) || (expected_pswd == NULL) || (expected_pswd[0] == '\0')) {
        return -1;
    }

    size_t expected_len = strlen(expected_pswd);
    int attempts = 0;
    char buf[TAILLE_MAX];

    while (attempts < MAX_AUTH_ATTEMPTS) {
        
        uint8_t msg_type = 0;

        ssize_t n = recv_message(client_fd, &msg_type, buf, TAILLE_MAX);
    

        if (n == NET_EOF) {//Cas de déconnexion : le client est partie avant de s'authentifier
            return 0;   
        }

        if (n < 0) { //Cas d'une erreur réseau : problèmes de lecture ou message trop grand
            return -1;
        }

        if (msg_type != MSG_AUTH) {
            attempts++;// On évite le spam de message inconnue qui paralyse la connexion donc le serveur en cas de mode client unique (mode par défault)
            if (send_auth_error(client_fd, "Authentification requise") != 0) {
                return -1;
            }
        } else {
            if (((size_t)n == expected_len) && (memcmp(buf, expected_pswd, expected_len) == 0)) {
                if (send_message(client_fd, MSG_OK, NULL, 0) == 0) {
                    return 1;
                } else {
                    return -1;
                }
            } else {
                attempts++;
                if (send_auth_error(client_fd, "Mot de passe incorrect") != 0) {
                    return -1;
                }
            }
        }
    }
    return 0;
}