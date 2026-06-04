#include "ids.h"

void init_socket(int *sock) {

    struct sockaddr_in serveur;

    // 1. Créer le socket UDP
    *sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (*sock < 0) {
        perror("Erreur création socket");
        exit(EXIT_FAILURE);
    }

    // 2. Configurer l'adresse du serveur
    memset(&serveur, 0, sizeof(serveur));
    serveur.sin_family      = AF_INET;
    serveur.sin_addr.s_addr = INADDR_ANY;
    serveur.sin_port        = htons(PORT);

    // 3. Lier le socket au port
    if (bind(*sock, (struct sockaddr*)&serveur, sizeof(serveur)) < 0) {
        perror("Erreur bind");
        exit(EXIT_FAILURE);
    }

    printf("[SOCKET] Serveur UDP prêt sur le port %d\n", PORT);
}
