#include "ids.h"

void *thread_logger(void *arg) {
    (void)arg;

    FILE *fichier = fopen("ids_alerts.log", "a");
    if (fichier == NULL) {
        perror("Erreur ouverture log");
        return NULL;
    }

    printf("[LOGGER] Thread démarré\n");

    while (1) {

        // 1. Attendre qu'une alerte soit disponible
        pthread_mutex_lock(&mutex_log);
        while (alerte_tete == alerte_queue) {
            pthread_cond_wait(&cond_alerte, &mutex_log);
        }

        // 2. Extraire l'alerte de la file
        Alerte a = file_alertes[alerte_tete];
        alerte_tete = (alerte_tete + 1) % 256;

        pthread_mutex_unlock(&mutex_log);

        // 3. Écrire dans le fichier log
        time_t ts = a.timestamp;
        char temps[32];
        strftime(temps, sizeof(temps),
                 "%Y-%m-%d %H:%M:%S", localtime(&ts));

        fprintf(fichier,
                "[%s] ALERTE | IP=%-15s | TYPE=%-10s"
                " | score=%.1f | taux=%.1f | moy=%.1f\n",
                temps, a.ip_src, a.type,
                a.score, a.taux, a.moyenne);

        fflush(fichier);

        printf("[LOGGER] Alerte écrite → %s %s\n",
               a.ip_src, a.type);
    }

    fclose(fichier);
    return NULL;
}
