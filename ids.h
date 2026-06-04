#ifndef IDS_H
#define IDS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>
#include <math.h>

// ──────────────────────────────────────
// CONFIGURATION
// ──────────────────────────────────────
#define PORT         9999
#define BUFFER_SIZE  64
#define MAX_IP       128
#define SEUIL_ECART  2.0f
#define WINDOW_SEC   5

// ──────────────────────────────────────
// STRUCTURE PAQUET RÉSEAU
// ──────────────────────────────────────
typedef struct {
    char   ip_src[16];
    char   ip_dst[16];
    int    port_dst;
    char   protocole[8];
    time_t timestamp;
} Paquet;

// ──────────────────────────────────────
// STATISTIQUES PAR IP (scoring)
// ──────────────────────────────────────
typedef struct {
    char  ip[16];
    int   nb_paquets;
    int   nb_paquets_fenetre;
    float moyenne;
    float variance;
    int   ports_vus[1024];
    int   nb_ports_distincts;
    float score;
    time_t debut_fenetre;
    int   actif;
} StatIP;

// ──────────────────────────────────────
// ALERTE
// ──────────────────────────────────────
typedef struct {
    char   ip_src[16];
    char   type[32];
    float  score;
    float  taux;
    float  moyenne;
    time_t timestamp;
} Alerte;

// ──────────────────────────────────────
// VARIABLES PARTAGÉES (définies dans main.c)
// ──────────────────────────────────────
extern Paquet          buffer[BUFFER_SIZE];
extern int             buf_tete;
extern int             buf_queue;
extern pthread_mutex_t mutex_buffer;
extern sem_t           sem_vide;
extern sem_t           sem_plein;

extern Alerte          file_alertes[256];
extern int             alerte_tete;
extern int             alerte_queue;
extern pthread_mutex_t mutex_log;
extern pthread_cond_t  cond_alerte;

extern StatIP          stats_ip[MAX_IP];
extern int             nb_stats_ip;
extern pthread_mutex_t mutex_stats;
extern int             total_paquets;
extern int             total_alertes;

// ──────────────────────────────────────
// PROTOTYPES — ta partie (Islem)
// ──────────────────────────────────────
void *thread_recepteur(void *arg);
void *thread_analyseur(void *arg);
void  init_socket(int *sock);
StatIP *trouver_ou_creer_stat(const char *ip);
void  mettre_a_jour_score(StatIP *stat, int port, time_t ts);
void  verifier_anomalie(StatIP *stat);
void  generer_alerte(const char *ip, const char *type,
                     float score, float taux, float moyenne);

// ──────────────────────────────────────
// PROTOTYPES — partie Nagham
// ──────────────────────────────────────
void *thread_logger(void *arg);
void *thread_affichage(void *arg);
void *thread_http(void *arg);
void  init_synchronisation(void);

#endif
