#include "ids.h"

void *thread_analyseur(void *arg) {

    Paquet paquet;

    printf("[ANALYSEUR] Thread démarré\n");

    while (1) {

        // 1. Attendre qu'un paquet soit disponible dans le buffer
        sem_wait(&sem_plein);
        pthread_mutex_lock(&mutex_buffer);

        // 2. Extraire le paquet du buffer circulaire
        paquet = buffer[buf_tete];
        buf_tete = (buf_tete + 1) % BUFFER_SIZE;

        pthread_mutex_unlock(&mutex_buffer);
        sem_post(&sem_vide);

        // 3. Afficher le paquet en cours d'analyse
        printf("[ANALYSEUR] Analyse de %s → port %d (%s)\n",
               paquet.ip_src, paquet.port_dst, paquet.protocole);

        // 4. Protéger l'accès aux stats par IP
        pthread_mutex_lock(&mutex_stats);

        // 5. Trouver ou créer la stat pour cette IP
        StatIP *stat = trouver_ou_creer_stat(paquet.ip_src);

        if (stat != NULL) {

            // 6. Mettre à jour le score
            mettre_a_jour_score(stat, paquet.port_dst, paquet.timestamp);

            // 7. Vérifier si cette IP est suspecte
            verifier_anomalie(stat);
        }

        pthread_mutex_unlock(&mutex_stats);
    }

    return NULL;
}
