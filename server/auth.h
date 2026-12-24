#ifndef AUTH_H
#define AUTH_H


/**
* @brief Fonction qui gère la phase d'authentification d'un client connecté par mot de passe (3 essais maximum).
* @param client_fd La socket de connexion avec le client
* @param expected_pswd Le mot de passe attendu par le serveur
* @return La fonction renvoie 1 si l'authentification à réussie, 0 si l'authentification est refusé (par exemple après les 3 essais limite) ou -1 en cas d'erreur
*/
int handle_auth(int client_fd, const char *expected_pswd);

#endif

