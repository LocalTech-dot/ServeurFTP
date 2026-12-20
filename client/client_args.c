#include "client_args.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <getopt.h>
#include <termios.h>
#include <unistd.h>

void print_help(void) {// Affichage de la fonction d'aide
    printf("Aide concernant les options disponibles\n\n");

    printf("Utilisation des options :\n");
    printf("Pour ajouter des options a votre requete : - suivie de la lettre correspondant a l'option\n");
    printf("Une seule option d'action peut etre choisie (vous ne pouvez effectuer qu'une action a la fois)\n\n");

    printf("Options d'action :\n");
    printf("Upload :         -u/--upload           Envoie l'element source vers le serveur (mode brut)\n");
    printf("Compress :       -z/--compress         Envoie l'element source vers le serveur en le compressant (transfert binaire par blocs)\n");
    printf("Download :       -d/--download         Telecharge un ou plusieurs elements depuis le serveur\n");
    printf("Remove :         -r/--remove           Supprime un ou plusieurs elements sur le serveur (selon les droits)\n");
    printf("Interactive :    -i/--interactive      Lance l'interface interactive ncurses apres connexion (mode par defaut)\n\n");

    printf("Options de connexion :\n");
    printf("Help :           -h/--help             Affiche cette aide et quitte\n");
    printf("Port :           -P/--port             Specifie le port TCP du serveur (defaut : 2121)\n");
    printf("Server :         -s/--server           Specifie l'adresse IP ou le nom DNS du serveur (defaut : 127.0.0.1)\n");
    printf("Password :       -p/--password         Specifie le mot de passe de connexion (demande interactivement si absent)\n");
    printf("Source :         -f/--source           Specifie le chemin du fichier ou dossier source (envoi) ou destination (telechargement)\n");
}

int fill_struct(int argc, char *argv[], client_option_t *optc) {

    if (optc == NULL || argv == NULL) {
        return -1;
    }

    int opt = 0;
    static char password_buf[1024];//on déclare un tableau de taille static pour stocker le mot de passe saisie par l'utilisateur

    optc->server = "127.0.0.1";// On remplie les valeurs par défaut du client, ici l'adresse par défaut de la mahcine
    optc->port = 2121;
    optc->password = NULL;
    optc->source = NULL;
    optc->client_action = no_action;// ^Pour pouvoir tester si l'utilisateur était déjà en mode interactif ou non

    struct option options_tab[] = {
        {"upload", no_argument, NULL, 'u'},// on rempli notre tableau de type otpion, no_argument quand aucun argument n'est nécessaire à l'option
        {"compress", no_argument, NULL, 'z'},
        {"download", no_argument, NULL, 'd'},
        {"remove", no_argument, NULL, 'r'},
        {"interactive", no_argument, NULL, 'i'},
        {"help", no_argument, NULL, 'h'},
        {"port", required_argument, NULL, 'P'},//required_argument car par exemple l'option port nécessite de spécifier lequel sinon on reste sur le port par défault (2121)
        {"server", required_argument, NULL, 's'},
        {"password", required_argument, NULL, 'p'},
        {"source", required_argument, NULL, 'f'},
        {0, 0, 0, 0}
    };

    char *endptr = NULL;
    errno = 0;
    long port_value = 0;

    while ((opt = getopt_long(argc, argv, "uzdrihP:s:p:f:", options_tab, NULL)) != -1) {// On boucle sur la fonction getopt_long
        switch (opt) {// Le switch case permet d'effectuer les actions afférantes à chaque option saisie par l'utilisateur
            case 'u':
                if (optc->client_action != no_action) {// ce test qui sera répété dans chaque option d'action permet de n'effectuer qu'une action à la fois.
                    fprintf(stderr, "erreur,plusieurs options d'action ont ete specifiees\n");
                    return -1;
                }
                optc->client_action = action_brutupload;
                break;
            case 'z':
                if (optc->client_action != no_action) {
                    fprintf(stderr, "erreur,plusieurs options d'action ont ete specifiees\n");
                    return -1;
                }
                optc->client_action = action_compressupload;
                break;
            case 'd':
                if (optc->client_action != no_action) {
                    fprintf(stderr, "erreur,plusieurs options d'action ont ete specifiees\n");
                    return -1;
                }
                optc->client_action = action_download;
                break;
            case 'r':
                if (optc->client_action != no_action) {
                    fprintf(stderr, "erreur,plusieurs options d'action ont ete specifiees\n");
                    return -1;
                }
                optc->client_action = action_remove;
                break;
            case 'i':
                if (optc->client_action != no_action) {
                    fprintf(stderr, "erreur,plusieurs options d'action ont ete specifiees\n");
                    return -1;
                }
                optc->client_action = action_interactive;
                break;
            case 'h':
                print_help();
                return 1;
            case 'P':
                errno = 0;
                port_value = strtol(optarg, &endptr, 10);// Ici on convertie le port en Big endian
                if (errno != 0 || endptr == optarg || *endptr != '\0' || port_value < 1 || port_value > 65535) {
                    fprintf(stderr, "erreur : le port '%s' est invalide.\n", optarg);
                    return -1;
                }
                optc->port = (int)port_value;
                break;
            case 'p':
                optc->password = optarg;
                break;
            case 's':
                optc->server = optarg;
                break;
            case 'f':
                optc->source = optarg;
                break;
            case '?':
                fprintf(stderr, "Veuillez consulter Help (option -h/--help)\n");
                return -1;
            default:
                return -1;
        }
    }

    if (optind < argc) {// On rejette tout argument libre (non précédé de - ou --)
        fprintf(stderr, "erreur : argument inattendu '%s'.\n", argv[optind]);
        return -1;
    }

    if (optc->client_action == no_action) {// on applique le mode interactif par défault
        optc->client_action = action_interactive;
    }

    if (optc->client_action != action_interactive && optc->source == NULL) {// Exige l'option -f/--source pour toute action ciblée (hors mode interactif)
        fprintf(stderr, "erreur : l'option -f/--source est obligatoire pour cette action.\n");
        return -1;
    }

    if (optc->password == NULL) { //Demande le mot de passe au clavier s'il n'a pas ete fourni via -p/--password
        struct termios old_tio;
        int has_termios = 0;
        if (tcgetattr(STDIN_FILENO, &old_tio) == 0) {
            struct termios new_tio = old_tio;
            new_tio.c_lflag &= ~ECHO;
            if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &new_tio) == 0) {
                has_termios = 1;
            }
        }
        printf("Mot de passe : ");
        fflush(stdout);
        char *res = fgets(password_buf, sizeof(password_buf), stdin);

        if (has_termios) {
            tcsetattr(STDIN_FILENO, TCSANOW, &old_tio);
        }
        printf("\n");

        if (res == NULL) {
            fprintf(stderr, "erreur : lecture du mot de passe impossible.\n");
            return -1;
        }
        
        password_buf[strcspn(password_buf, "\n")] = '\0';
        if (password_buf[0] == '\0') {
            fprintf(stderr, "erreur : le mot de passe ne peut pas etre vide.\n");
            return -1;
        }
        optc->password = password_buf;
    }

    return 0;
}