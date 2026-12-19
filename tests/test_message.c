#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include "network/network.h"

int main(void) {

    int sv[2];
    uint8_t type;

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        perror("socketpair");
        return EXIT_FAILURE;
    }


    //Test 1 Message Vide
    assert(send_message(sv[0], 0x01, NULL, 0) == 0);
    type = 0;

    assert(recv_message(sv[1], &type, NULL, 0) == 0);
    assert(type == 0x01);

    //Test 2 Message de 1 octet
    uint8_t tx = 0x42;
    uint8_t rx = 0;
    type = 0;

    assert(send_message(sv[0], 0x33, &tx, 1) == 0);
    assert(recv_message(sv[1], &type, &rx, 1) == 1);
    printf("Type : %d, Message : %d\n", type, rx);
    assert(type == 0x33);
    assert(rx == 0x42);

    //Test 3 Message de TAILLE_MAX (65 536)

    uint8_t *tx_big = malloc(TAILLE_MAX * sizeof(uint8_t));
    uint8_t *rx_big = malloc(TAILLE_MAX * sizeof(uint8_t));

    assert(tx_big != NULL);
    assert(rx_big != NULL);

    for (int i=0; i<TAILLE_MAX; i++) {
        tx_big[i] = (uint8_t)(i % 256);
    }

    type = 0;

    assert(send_message(sv[0], 0x33, tx_big, TAILLE_MAX) == 0);
    assert(recv_message(sv[1], &type, rx_big, TAILLE_MAX) == TAILLE_MAX);
    assert(type == 0x33);
    assert(memcmp(tx_big, rx_big, TAILLE_MAX) == 0);

    free(tx_big);
    free(rx_big);

    //Test 4 Taille annoncé trop grande

    uint8_t little_msg[10] = {0};
    uint8_t toolittle_box[5];

    assert(send_message(sv[0], 0x33, little_msg, 10) == 0);
    errno = 0;
    assert(recv_message(sv[1], &type, toolittle_box, 5) == -1);
    assert(errno == EMSGSIZE);

    close(sv[0]);// Car les morceaux restant sont toujours dans la socket donc on la ferme et on en créer une nouvelle
    close(sv[1]);

    //Test 5 Connexion coupée

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        perror("socketpair");
        return EXIT_FAILURE;
    }

    close(sv[0]);

    assert(recv_message(sv[1], &type, NULL, 0) == NET_EOF);

    close(sv[1]);

    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
        perror("socketpair");
        return EXIT_FAILURE;
    }
    
    uint8_t partiel[3] = {0x01, 0x00, 0x00};

    assert(send_all(sv[0], partiel, 3) == 3);
    close(sv[0]);

    assert(recv_message(sv[1], &type, NULL, 0) == -1);
    close(sv[1]);

    return EXIT_SUCCESS;
}