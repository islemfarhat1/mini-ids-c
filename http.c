#include "ids.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include "dashboard.h"
#define HTTP_PORT  8080
#define MAX_CONN   5

// ──────────────────────────────────────
// GÉNÉRER LE JSON DES STATS
// ──────────────────────────────────────
void generer_json(char *buf, int buf_size) {

    int pos = 0;

    pos += snprintf(buf + pos, buf_size - pos,
        "{\"total_paquets\":%d,\"total_alertes\":%d,\"ips\":[",
        total_paquets, total_alertes);

    pthread_mutex_lock(&mutex_stats);

    for (int i = 0; i < nb_stats_ip; i++) {
        if (!stats_ip[i].actif) continue;

        char *statut;
        if (stats_ip[i].score >= 10.0f)
            statut = "CRITIQUE";
        else if (stats_ip[i].score >= 5.0f)
            statut = "SUSPECT";
        else
            statut = "NORMAL";

        pos += snprintf(buf + pos, buf_size - pos,
            "%s{\"ip\":\"%s\","
            "\"paquets\":%d,"
            "\"ports\":%d,"
            "\"score\":%.1f,"
            "\"statut\":\"%s\"}",
            i > 0 ? "," : "",
            stats_ip[i].ip,
            stats_ip[i].nb_paquets,
            stats_ip[i].nb_ports_distincts,
            stats_ip[i].score,
            statut);
    }

    pthread_mutex_unlock(&mutex_stats);

    // Ajouter les dernières alertes
    pos += snprintf(buf + pos, buf_size - pos,
        "],\"alertes\":[");

    pthread_mutex_lock(&mutex_log);

    int start = alerte_queue - 5;
    if (start < 0) start = 0;

    for (int i = start; i < alerte_queue; i++) {
        int idx = i % 256;
        pos += snprintf(buf + pos, buf_size - pos,
            "%s{\"ip\":\"%s\","
            "\"type\":\"%s\","
            "\"score\":%.1f}",
            i > start ? "," : "",
            file_alertes[idx].ip_src,
            file_alertes[idx].type,
            file_alertes[idx].score);
    }

    pthread_mutex_unlock(&mutex_log);

    pos += snprintf(buf + pos, buf_size - pos, "]}");
}

// ──────────────────────────────────────
// GÉRER UNE CONNEXION CLIENT
// ──────────────────────────────────────
void gerer_client(int client_sock) {

    char requete[1024];
    char reponse[16384];

    memset(requete, 0, sizeof(requete));
    recv(client_sock, requete, sizeof(requete) - 1, 0);

    if (strstr(requete, "GET /stats")) {

        // Répondre avec le JSON
        char json[8192];
        generer_json(json, sizeof(json));
        snprintf(reponse, sizeof(reponse),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: application/json\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Connection: close\r\n\r\n"
            "%s", json);
        send(client_sock, reponse, strlen(reponse), 0);

    } else if (strstr(requete, "GET /chart.min.js")) {

        // Servir Chart.js depuis le fichier local
        FILE *f = fopen("chart.min.js", "rb");
        if (f) {
            char header[256];
            snprintf(header, sizeof(header),
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: application/javascript\r\n"
                "Connection: close\r\n\r\n");
            send(client_sock, header, strlen(header), 0);

            char fbuf[4096];
            int n;
            while ((n = fread(fbuf, 1, sizeof(fbuf), f)) > 0)
                send(client_sock, fbuf, n, 0);
            fclose(f);
        }

    } else {

        // Servir la page HTML
        snprintf(reponse, sizeof(reponse),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Connection: close\r\n\r\n"
            "%s", HTML_PAGE);
        send(client_sock, reponse, strlen(reponse), 0);
    }

    close(client_sock);
}
// ──────────────────────────────────────
// THREAD HTTP PRINCIPAL
// ──────────────────────────────────────
void *thread_http(void *arg) {
    (void)arg;

    int server_sock, client_sock;
    struct sockaddr_in serveur, client;
    socklen_t client_len = sizeof(client);

    // Créer le socket TCP
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Configurer l'adresse
    memset(&serveur, 0, sizeof(serveur));
    serveur.sin_family      = AF_INET;
    serveur.sin_addr.s_addr = INADDR_ANY;
    serveur.sin_port        = htons(HTTP_PORT);

    // Bind et listen
    bind(server_sock, (struct sockaddr*)&serveur, sizeof(serveur));
    listen(server_sock, MAX_CONN);

    printf("[HTTP] Serveur web demarre sur http://localhost:%d\n", HTTP_PORT);

    while (1) {
        client_sock = accept(server_sock,
                             (struct sockaddr*)&client,
                             &client_len);
        if (client_sock < 0) continue;
        gerer_client(client_sock);
    }

    close(server_sock);
    return NULL;
}
