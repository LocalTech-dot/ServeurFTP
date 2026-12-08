#include "server_args.h"
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <getopt.h>

void print_help(void) {
    printf("Aide Concernant les options disponibles\n");
    printf("\n");
    printf("Utilisation des options :\n");
    printf("Pour ajouter des options à votre requête : - suivie de la lettre correspondant à l'option\n");
    printf("\n");
    printf("Options disponibles :\n");
    printf("Help:     -h/--help              Affiche cette aide et quitte\n");
    printf("Port:     -P/--port              Spécifie le port TCP d'écoute (défaut : 2121)\n");
    printf("Password  -p/--password          Spécifie le mot de passe exigé des clients\n");
    printf("Root:     -r/--root              Spécifie le répertoire racine servi par le serveur\n");
    printf("Multi:    -m/--multi             Autorise plusieurs connexions simultanées (défaut : une seule)\n");
}

int fill_struct(int argc, char *argv[], server_option_t *opts) {

    if (opts == NULL) {
        return -1;
    }

    int opt = 0;

    opts->port = 2121;// on rempli notre structure avec les valeurs par défaut, si l'utilisateur ne spécifie pas de port par exemple
    opts->mdp = NULL;
    opts->root_path = ".";// Chemin racine
    opts->multi_client = false;
    
    static struct option options_tab[] = {// Remplissage du tableau d'option de type option (type contenue dans getopt.h)
        {"help", no_argument, NULL, 'h'},//On rempli chaque case du tableau suivant la structure option : {"nom",argument nécessaire, NULL pour envoyer le champ suivant dans opt, lettre courte de l'option}
        {"port", required_argument, NULL, 'P'},
        {"password", required_argument, NULL, 'p'},
        {"root", required_argument, NULL, 'r'},
        {"multi", no_argument, NULL, 'm'},
        {NULL, 0, NULL, 0}
    };

    char *endptr = NULL;//on déclare un pointeur que strtol va placer à la fin du nombre lu (sur le premier caractère) de cette façon en testant le pointeur on sait si l'argument est bien un nombre ou autre chose.
    errno = 0;
    long port_value = 0;//variable de type long pour stocker le numéro de port qui est renvoyé sous la forme d'un char[] par optarg


    while ((opt = getopt_long(argc, argv, "hP:p:r:m", options_tab, NULL)) != -1) {//getopt_long renvoie le caractère (lettre courte) ou ? en cas d'erreurde l'argument en cours de traitement, en fin d'argument la fonction renvoie -1
        switch (opt) {
            case 'h':
                print_help();
                return 1;
            case 'P':
                errno = 0;//On remet les erreurs à 0 pour bien vérifier la validité de la conversion par strtol
                port_value = strtol(optarg, &endptr, 10);//conversion de char à long
                if (errno != 0 || endptr == optarg || *endptr != '\0' || (port_value < 1 || port_value > 65535)) {//Tout les cas ou la conversion n'aurais pas fonctionner ou une mauvaise saisie
                    fprintf(stderr, "Erreur : le port '%s' est invalide.\n", optarg);//On affiche l'erreur dans le canal stderr
                    return -1;
                }
                opts->port = (int)port_value;//conversion de sécurité car on à déclaré notre élément de structure port en int
                break;
            case 'p':
                opts->mdp = optarg;// on rempli les champs de notre structure avec optarg, valeur rempli par getopt à chaque tour de boucle
                break;
            case 'r':
                opts->root_path = optarg;
                break;
            case 'm':
                opts->multi_client = true;
                break;
            case '?':
                fprintf(stderr, "Veuillez consulter Help (option -h/--help)\n");
                return -1;
            default:
                return -1;
        }

    }
    return 0;
}