#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "network/network.h"

#define MSG_OK        0x01
#define MSG_ERREUR    0x02
#define MSG_AUTH      0x10
#define MSG_LISTE_REQ 0x20
#define MSG_LISTE_REP 0x21
#define ERR_AUTH      0x51

#define TEST_HOST "127.0.0.1"
#define TEST_PORT 2121
#define TEST_PASS "secret"

/**
 * @brief Teste l'authentification cote serveur (issue #33).
 * Le serveur doit tourner avant le lancement : ./ftp_server -p secret -r /tmp
 * @return EXIT_SUCCESS si tous les tests passent.
 */
int main(void) {
    uint8_t type = 0;
    uint8_t buf[TAILLE_MAX];
    ssize_t n = 0;
    int fd = -1;

    /* Test 1 : commande LIST avant AUTH -> refusee avec ERR_AUTH (0x51) */
    fd = net_connect(TEST_HOST, TEST_PORT);
    assert(fd >= 0);

    assert(send_message(fd, MSG_LISTE_REQ, ".", 1) == 0);
    n = recv_message(fd, &type, buf, sizeof(buf));
    assert(n >= 1);
    assert(type == MSG_ERREUR);
    assert(buf[0] == ERR_AUTH);
    close(fd);
    printf("Test 1 OK : LIST avant AUTH refuse.\n");

    /* Test 2 : 3 mauvais mots de passe -> 3 ERR_AUTH puis fermeture (NET_EOF) */
    fd = net_connect(TEST_HOST, TEST_PORT);
    assert(fd >= 0);

    for (int i=0; i<3; ++i) {
        assert(send_message(fd, MSG_AUTH, "mauvais", 7) == 0);
        n = recv_message(fd, &type, buf, sizeof(buf));
        assert(n >= 1);
        assert(type == MSG_ERREUR);
        assert(buf[0] == ERR_AUTH);
    }

    assert(recv_message(fd, &type, buf, sizeof(buf)) == NET_EOF);
    close(fd);
    printf("Test 2 OK : connexion fermee apres 3 echecs.\n");

    /* Test 3 : 1 echec puis bon mot de passe -> MSG_OK puis LIST autorise */
    fd = net_connect(TEST_HOST, TEST_PORT);
    assert(fd >= 0);

    assert(send_message(fd, MSG_AUTH, "faux", 4) == 0);
    n = recv_message(fd, &type, buf, sizeof(buf));
    assert(n >= 1);
    assert(type == MSG_ERREUR);
    assert(buf[0] == ERR_AUTH);

    assert(send_message(fd, MSG_AUTH, TEST_PASS, (uint32_t)strlen(TEST_PASS)) == 0);
    n = recv_message(fd, &type, buf, sizeof(buf));
    assert(n == 0);
    assert(type == MSG_OK);

    assert(send_message(fd, MSG_LISTE_REQ, ".", 1) == 0);
    n = recv_message(fd, &type, buf, sizeof(buf));
    assert(n >= 0);
    assert(type == MSG_LISTE_REP);
    close(fd);
    printf("Test 3 OK : echec puis reussite puis LIST autorise.\n");

    /* Test 4 : bon mot de passe du premier coup -> MSG_OK */
    fd = net_connect(TEST_HOST, TEST_PORT);
    assert(fd >= 0);

    assert(send_message(fd, MSG_AUTH, TEST_PASS, (uint32_t)strlen(TEST_PASS)) == 0);
    n = recv_message(fd, &type, buf, sizeof(buf));
    assert(n == 0);
    assert(type == MSG_OK);
    close(fd);
    printf("Test 4 OK : bon mot de passe accepte.\n");

    printf("Tous les tests auth ont reussi.\n");
    return EXIT_SUCCESS;
}