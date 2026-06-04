#include "ids.h"

void *thread_recepteur(void *arg) {

    int sock;
    struct sockaddr_in client;
    socklen_t client_len = sizeof(client);
    Paquet paquet;

    // 1. Initialiser le socket UDP
    init_socket(&sock);

    printf("[RECEPTEUR] Thread démarré, en attente de paquets...\n");

    while (1) {

        // 2. Recevoir un paquet depuis l'agent
        memset(&paquet, 0, sizeof(paquet));
        int ret = recvfrom(sock, &paquet, sizeof(paquet), 0,
                           (struct sockaddr*)&client, &client_len);

        if (ret < 0) {
            perror("Erreur recvfrom");
            continue;
        }

        // 3. Horodater le paquet à la réception
        paquet.timestamp = time(NULL);

        printf("[RECEPTEUR] Paquet reçu de %s → port %d\n",
               paquet.ip_src, paquet.port_dst);

        // 4. Attendre qu'il y ait de la place dans le buffer
        sem_wait(&sem_vide);
        pthread_mutex_lock(&mutex_buffer);

        // 5. Déposer le paquet dans le buffer circulaire
        buffer[buf_queue] = paquet;
        buf_queue = (buf_queue + 1) % BUFFER_SIZE;
        total_paquets++;

        // 6. Libérer le mutex et signaler qu'un paquet est dispo
        pthread_mutex_unlock(&mutex_buffer);
        sem_post(&sem_plein);
    }

    close(sock);
    return NULL;
}
