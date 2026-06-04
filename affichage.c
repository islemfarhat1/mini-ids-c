#include "ids.h"

void *thread_affichage(void *arg) {
    (void)arg;

    printf("[AFFICHAGE] Thread démarré\n");

    while (1) {

        // Attendre 2 secondes entre chaque rafraîchissement
        sleep(2);

        // Effacer le terminal
        printf("\033[2J\033[H");

        // En-tête du dashboard
        printf("╔══════════════════════════════════════════════════╗\n");
        printf("║        Mini-IDS — Dashboard Temps Réel           ║\n");
        printf("╚══════════════════════════════════════════════════╝\n\n");

        // Statistiques globales
        pthread_mutex_lock(&mutex_stats);

        printf("  Paquets recus   : %d\n", total_paquets);
        printf("  Alertes totales : %d\n\n", total_alertes);

        // Tableau des IPs
        printf("  %-15s %-10s %-10s %-10s %-10s\n",
               "IP Source", "Paquets", "Ports", "Score", "Statut");
        printf("  %-15s %-10s %-10s %-10s %-10s\n",
               "---------------", "--------",
               "------", "-------", "-------");

        for (int i = 0; i < nb_stats_ip; i++) {

            if (!stats_ip[i].actif) continue;

            char *statut;
            if (stats_ip[i].score >= 10.0f)
                statut = "CRITIQUE";
            else if (stats_ip[i].score >= 5.0f)
                statut = "SUSPECT";
            else
                statut = "NORMAL";

            printf("  %-15s %-10d %-10d %-10.1f %-10s\n",
                   stats_ip[i].ip,
                   stats_ip[i].nb_paquets,
                   stats_ip[i].nb_ports_distincts,
                   stats_ip[i].score,
                   statut);
        }

        pthread_mutex_unlock(&mutex_stats);

        // Heure de mise à jour
        printf("\n  Derniere mise a jour : ");
        time_t now = time(NULL);
        char temps[32];
        strftime(temps, sizeof(temps), "%H:%M:%S", localtime(&now));
        printf("%s\n", temps);
        printf("\n══════════════════════════════════════════════════\n");
    }

    return NULL;
}
