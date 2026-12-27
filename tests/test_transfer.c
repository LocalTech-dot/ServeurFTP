#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

#include "transfer/transfer.h"

/**
 * @brief Contexte de suivi pour tester le callback de progression.
 */
typedef struct {
    uint64_t last_done;
    uint64_t last_total;
    uint64_t calls;
} progress_ctx_t;

/**
 * @brief Callback de progression utilisé dans les tests.
 * @param done Nombre d'octets déjà transférés.
 * @param total Taille totale attendue.
 * @param user_data Pointeur vers progress_ctx_t.
 */
static void test_progress_cb(uint64_t done, uint64_t total, void *user_data) {
    progress_ctx_t *ctx = (progress_ctx_t *)user_data;

    assert(ctx != NULL);
    assert(done <= total);
    assert(done >= ctx->last_done);
    ctx->last_done = done;
    ctx->last_total = total;
    ctx->calls++;
}

/**
 * @brief Génère un fichier binaire pseudo-aléatoire de taille exacte.
 * @param path Chemin du fichier à créer.
 * @param size Taille voulue en octets.
 */
static void create_test_file(const char *path, uint64_t size) {
    FILE *f = fopen(path, "wb");
    assert(f != NULL);

    uint8_t buf[4096];
    uint64_t remaining = size;
    uint8_t seed = (uint8_t)(size & 0xFF);

    while (remaining > 0) {
        size_t chunk = (remaining > sizeof(buf)) ? sizeof(buf) : (size_t)remaining;
        for (size_t i=0; i<chunk; ++i) {
            buf[i] = (uint8_t)(seed + i * 31);
        }
        assert(fwrite(buf, 1, chunk, f) == chunk);
        remaining -= chunk;
        seed++;
    }

    assert(fclose(f) == 0);
}

/**
 * @brief Teste un transfert complet via socketpair + fork et vérifie avec cmp.
 * @param size Taille du fichier à tester en octets.
 */
static void run_transfer_test(uint64_t size) {
    char src_path[128];
    char dst_path[128];
    char cmd[300];
    int sv[2];

    snprintf(src_path, sizeof(src_path), "/tmp/ftp_src_%llu.bin", (unsigned long long)size);
    snprintf(dst_path, sizeof(dst_path), "/tmp/ftp_dst_%llu.bin", (unsigned long long)size);

    create_test_file(src_path, size);
    unlink(dst_path);

    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == 0);

    pid_t pid = fork();
    assert(pid >= 0);

    if (pid == 0) {
        /* Fils : récepteur */
        close(sv[0]);
        progress_ctx_t recv_ctx = {0, 0, 0};

        int rc = transfer_recv_file(sv[1], dst_path, size, test_progress_cb, &recv_ctx);
        close(sv[1]);

        if (rc != 0 || recv_ctx.last_done != size || recv_ctx.last_total != size || recv_ctx.calls == 0) {
            _exit(1);
        }
        _exit(0);
    }

    /* Père : émetteur */
    close(sv[1]);
    progress_ctx_t send_ctx = {0, 0, 0};

    assert(transfer_send_file(sv[0], src_path, test_progress_cb, &send_ctx) == 0);
    close(sv[0]);

    assert(send_ctx.last_done == size);
    assert(send_ctx.last_total == size);
    assert(send_ctx.calls > 0);

    int status = 0;
    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

    snprintf(cmd, sizeof(cmd), "cmp -s %s %s", src_path, dst_path);
    assert(system(cmd) == 0);

    unlink(src_path);
    unlink(dst_path);

    printf("OK : %llu octets transférés et identiques (cmp).\n", (unsigned long long)size);
}

/**
 * @brief Lance les tests unitaires du module transfer (issue #57).
 * @return EXIT_SUCCESS si tous les tests passent.
 */
int main(void) {
    uint64_t sizes[] = {0, 1, 4095, 4096, 4097, 100ULL * 1024ULL * 1024ULL};
    size_t count = sizeof(sizes) / sizeof(sizes[0]);

    for (size_t i=0; i<count; ++i) {
        run_transfer_test(sizes[i]);
    }

    printf("Tous les tests transfer ont réussi.\n");
    return EXIT_SUCCESS;
}