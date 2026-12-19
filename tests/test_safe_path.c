#define _XOPEN_SOURCE 700
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "server/safe_path.h"

/**
 * @brief Teste le confinement des chemins dans server/safe_path.c (issue #35).
 * @return EXIT_SUCCESS si tous les tests passent, EXIT_FAILURE sinon.
 */
int main(void) {
    char root_template[] = "/tmp/ftp_test_XXXXXX";
    char *root = mkdtemp(root_template);
    if (root == NULL) {
        perror("mkdtemp");
        return EXIT_FAILURE;
    }

    char dir_a[PATH_MAX];
    char file_b[PATH_MAX];
    char file_dots[PATH_MAX];
    char link_root[PATH_MAX];
    char expected_b[PATH_MAX];
    char expected_dots[PATH_MAX];
    char out[PATH_MAX];

    /* Construction de l'arborescence de test dans /tmp */
    assert(snprintf(dir_a, sizeof(dir_a), "%s/a", root) > 0);
    assert(mkdir(dir_a, 0700) == 0);

    assert(snprintf(file_b, sizeof(file_b), "%s/a/b.txt", root) > 0);
    FILE *f = fopen(file_b, "wb");
    assert(f != NULL);
    fclose(f);

    assert(snprintf(file_dots, sizeof(file_dots), "%s/notes..txt", root) > 0);
    f = fopen(file_dots, "wb");
    assert(f != NULL);
    fclose(f);

    assert(snprintf(link_root, sizeof(link_root), "%s/lien_vers_racine", root) > 0);
    assert(symlink("/", link_root) == 0);

    /* Resolution des chemins attendus pour comparaison */
    assert(realpath(file_b, expected_b) != NULL);
    assert(realpath(file_dots, expected_dots) != NULL);

    /* Test 1 : chemin valide a/b.txt -> accepte */
    assert(safe_path(root, "a/b.txt", out, sizeof(out)) == 0);
    assert(strcmp(out, expected_b) == 0);

    /* Test 2 : remontee ../x -> refuse */
    errno = 0;
    assert(safe_path(root, "../x", out, sizeof(out)) == -1);
    assert(errno == EACCES);

    /* Test 3 : chemin absolu /etc/passwd -> refuse */
    errno = 0;
    assert(safe_path(root, "/etc/passwd", out, sizeof(out)) == -1);
    assert(errno == EACCES);

    /* Test 4 : remontee deguisee a/../../x -> refuse */
    errno = 0;
    assert(safe_path(root, "a/../../x", out, sizeof(out)) == -1);
    assert(errno == EACCES);

    /* Test 5 : lien symbolique vers / -> refuse */
    errno = 0;
    assert(safe_path(root, "lien_vers_racine", out, sizeof(out)) == -1);
    assert(errno == EACCES);

    /* Test 5 bis : traverse du lien symbolique vers /etc/passwd -> refuse */
    errno = 0;
    assert(safe_path(root, "lien_vers_racine/etc/passwd", out, sizeof(out)) == -1);
    assert(errno == EACCES);

    /* Test 6 : nom legitime contenant deux points -> accepte */
    assert(safe_path(root, "notes..txt", out, sizeof(out)) == 0);
    assert(strcmp(out, expected_dots) == 0);

    /* Test 7 : pointeurs NULL et tampon vide -> refuses */
    errno = 0;
    assert(safe_path(NULL, "a/b.txt", out, sizeof(out)) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(safe_path(root, NULL, out, sizeof(out)) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(safe_path(root, "a/b.txt", NULL, sizeof(out)) == -1);
    assert(errno == EINVAL);

    errno = 0;
    assert(safe_path(root, "a/b.txt", out, 0) == -1);
    assert(errno == EINVAL);

    /* Test 8 : tampon de sortie trop petit -> refuse */
    char tiny_out[4];
    errno = 0;
    assert(safe_path(root, "a/b.txt", tiny_out, sizeof(tiny_out)) == -1);
    assert(errno == ENAMETOOLONG);

    /* Nettoyage des fichiers et dossiers temporaires */
    unlink(link_root);
    unlink(file_dots);
    unlink(file_b);
    rmdir(dir_a);
    rmdir(root);

    printf("Tous les tests safe_path ont reussi.\n");
    return EXIT_SUCCESS;
}