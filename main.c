#include "ids.h"
#include "dashboard.h"

// ──────────────────────────────────────
// VARIABLES PARTAGÉES — définies ici
// ──────────────────────────────────────
Paquet          buffer[BUFFER_SIZE];
int             buf_tete    = 0;
int             buf_queue   = 0;
pthread_mutex_t mutex_buffer;
sem_t           sem_vide;
sem_t           sem_plein;

Alerte          file_alertes[256];
int             alerte_tete  = 0;
int             alerte_queue = 0;
pthread_mutex_t mutex_log;
pthread_cond_t  cond_alerte;

StatIP          stats_ip[MAX_IP];
int             nb_stats_ip  = 0;
pthread_mutex_t mutex_stats;
int             total_paquets = 0;
int             total_alertes = 0;

// ──────────────────────────────────────
// MAIN
// ──────────────────────────────────────
int main() {

    printf("=== Mini-IDS demarrage ===\n");

    // 1. Initialiser la synchronisation
    init_synchronisation();

    // 2. Déclarer les threads
    pthread_t tid_recepteur;
    pthread_t tid_analyseur;
    pthread_t tid_logger;
    pthread_t tid_affichage;
    pthread_t tid_http;

    // 3. Lancer les threads
    pthread_create(&tid_recepteur,  NULL, thread_recepteur,  NULL);
    pthread_create(&tid_analyseur,  NULL, thread_analyseur,  NULL);
    pthread_create(&tid_logger,     NULL, thread_logger,     NULL);
    pthread_create(&tid_affichage,  NULL, thread_affichage,  NULL);
    pthread_create(&tid_http,       NULL, thread_http,       NULL);

    printf("Threads lances.\n");
    printf("Ecoute trafic  : UDP port %d\n", PORT);
    printf("Dashboard web  : http://localhost:8080\n");

    // 4. Attendre la fin des threads
    pthread_join(tid_recepteur,  NULL);
    pthread_join(tid_analyseur,  NULL);
    pthread_join(tid_logger,     NULL);
    pthread_join(tid_affichage,  NULL);
    pthread_join(tid_http,       NULL);

    return 0;
}
