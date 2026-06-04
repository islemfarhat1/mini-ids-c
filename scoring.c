#include "ids.h"

// ──────────────────────────────────────
// TROUVER OU CRÉER UNE STAT POUR UNE IP
// ──────────────────────────────────────
StatIP *trouver_ou_creer_stat(const char *ip) {

    for (int i = 0; i < nb_stats_ip; i++) {
        if (stats_ip[i].actif &&
            strcmp(stats_ip[i].ip, ip) == 0) {
            return &stats_ip[i];
        }
    }

    if (nb_stats_ip >= MAX_IP) {
        printf("[SCORING] Limite MAX_IP atteinte\n");
        return NULL;
    }

    StatIP *stat = &stats_ip[nb_stats_ip++];
    memset(stat, 0, sizeof(StatIP));
    strncpy(stat->ip, ip, 15);
    stat->actif         = 1;
    stat->debut_fenetre = time(NULL);
    stat->moyenne       = 0.0f;
    stat->variance      = 0.0f;
    stat->score         = 0.0f;

    printf("[SCORING] Nouvelle IP trackée : %s\n", ip);
    return stat;
}

// ──────────────────────────────────────
// METTRE À JOUR LE SCORE D'UNE IP
// ──────────────────────────────────────
void mettre_a_jour_score(StatIP *stat, int port, time_t ts) {

    // 1. Compter le paquet
    stat->nb_paquets++;
    stat->nb_paquets_fenetre++;

    // 2. Enregistrer le port si nouveau
    if (port >= 0 && port < 1024) {
        if (stat->ports_vus[port] == 0) {
            stat->ports_vus[port] = 1;
            stat->nb_ports_distincts++;
        }
    }

    // 3. Vérifier si la fenêtre temporelle est écoulée
    double elapsed = difftime(ts, stat->debut_fenetre);

    if (elapsed >= WINDOW_SEC) {

        float taux = (float)stat->nb_paquets_fenetre / (float)elapsed;

        // Mise à jour moyenne glissante
        float ancienne_moyenne = stat->moyenne;
        stat->moyenne = stat->moyenne * 0.7f + taux * 0.3f;

        // Mise à jour variance glissante
        float diff = taux - ancienne_moyenne;
        stat->variance = stat->variance * 0.7f + (diff * diff) * 0.3f;

        // Réinitialiser la fenêtre
        stat->nb_paquets_fenetre = 0;
        stat->debut_fenetre      = ts;
    }
}

// ──────────────────────────────────────
// VÉRIFIER SI UNE IP EST SUSPECTE
// ──────────────────────────────────────
void verifier_anomalie(StatIP *stat) {

    float ecart_type  = sqrtf(stat->variance);
    float taux_actuel = (float)stat->nb_paquets_fenetre;

    // ── Règle 1 : Anomalie statistique (flooding)
    if (stat->moyenne > 0 &&
        taux_actuel > stat->moyenne + SEUIL_ECART * ecart_type) {

        stat->score += 3.0f;
        generer_alerte(stat->ip, "FLOOD",
                       stat->score, taux_actuel, stat->moyenne);
    }

    // ── Règle 2 : Port scan
    // Alerte une seule fois par palier de 10 ports
    if (stat->nb_ports_distincts > 15 &&
        stat->nb_ports_distincts % 10 == 0) {

        stat->score += 2.0f;
        generer_alerte(stat->ip, "PORT_SCAN",
                       stat->score,
                       stat->nb_ports_distincts,
                       15.0f);
    }

    // ── Règle 3 : Score critique
    // Alerte une seule fois par palier de 50 points
    if (stat->score >= 10.0f &&
        (int)stat->score % 50 == 0) {

        generer_alerte(stat->ip, "CRITIQUE",
                       stat->score, taux_actuel, stat->moyenne);
    }
}

// ──────────────────────────────────────
// GÉNÉRER UNE ALERTE
// ──────────────────────────────────────
void generer_alerte(const char *ip, const char *type,
                    float score, float taux, float moyenne) {

    pthread_mutex_lock(&mutex_log);

    Alerte a;
    memset(&a, 0, sizeof(a));
    strncpy(a.ip_src, ip,   15);
    strncpy(a.type,   type, 31);
    a.score     = score;
    a.taux      = taux;
    a.moyenne   = moyenne;
    a.timestamp = time(NULL);

    file_alertes[alerte_queue] = a;
    alerte_queue = (alerte_queue + 1) % 256;
    total_alertes++;

    pthread_cond_signal(&cond_alerte);
    pthread_mutex_unlock(&mutex_log);

    printf("[ALERTE] %s → %s | score=%.1f | taux=%.1f | moy=%.1f\n",
           ip, type, score, taux, moyenne);
}
