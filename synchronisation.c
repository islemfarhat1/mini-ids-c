#include "ids.h"

void init_synchronisation(void) {

    // ── Initialiser les sémaphores du buffer
    sem_init(&sem_vide,  0, BUFFER_SIZE);
    sem_init(&sem_plein, 0, 0);

    // ── Initialiser les mutex
    pthread_mutex_init(&mutex_buffer, NULL);
    pthread_mutex_init(&mutex_log,    NULL);
    pthread_mutex_init(&mutex_stats,  NULL);

    // ── Initialiser la variable de condition
    pthread_cond_init(&cond_alerte, NULL);

    printf("[SYNC] Mutex, sémaphores et conditions initialisés\n");
}
