#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <time.h>

#define PORT        9999
#define SERVEUR_IP  "127.0.0.1"

typedef struct {
    char   ip_src[16];
    char   ip_dst[16];
    int    port_dst;
    char   protocole[8];
    time_t timestamp;
} Paquet;

void envoyer_paquet(int sock, struct sockaddr_in *serveur,
                    const char *ip_src, int port_dst,
                    const char *protocole) {
    Paquet p;
    memset(&p, 0, sizeof(p));
    strncpy(p.ip_src,    ip_src,     15);
    strncpy(p.ip_dst,    SERVEUR_IP, 15);
    strncpy(p.protocole, protocole,   7);
    p.port_dst  = port_dst;
    p.timestamp = time(NULL);
    sendto(sock, &p, sizeof(p), 0,
           (struct sockaddr*)serveur, sizeof(*serveur));
}

void scenario_normal(int sock, struct sockaddr_in *serveur) {
    printf("[AGENT] Scenario : trafic normal\n");
    for (int i = 0; i < 10; i++) {
        envoyer_paquet(sock, serveur, "192.168.1.10", 80, "TCP");
        usleep(500000);
    }
}

void scenario_port_scan(int sock, struct sockaddr_in *serveur) {
    printf("[AGENT] Scenario : port scan\n");
    for (int port = 1; port <= 100; port++) {
        envoyer_paquet(sock, serveur, "192.168.1.99", port, "TCP");
        usleep(50000);
    }
}

void scenario_flood(int sock, struct sockaddr_in *serveur) {
    printf("[AGENT] Scenario : flood\n");
    for (int i = 0; i < 200; i++) {
        envoyer_paquet(sock, serveur, "10.0.0.5", 80, "UDP");
        usleep(10000);
    }
}

void scenario_mixte(int sock, struct sockaddr_in *serveur) {
    printf("[AGENT] Scenario : attaque mixte\n");
    for (int port = 1; port <= 50; port++) {
        envoyer_paquet(sock, serveur, "172.16.0.1", port, "TCP");
        usleep(30000);
    }
    for (int i = 0; i < 150; i++) {
        envoyer_paquet(sock, serveur, "172.16.0.1", 22, "TCP");
        usleep(20000);
    }
}

int main(int argc, char *argv[]) {

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("Erreur socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_in serveur;
    memset(&serveur, 0, sizeof(serveur));
    serveur.sin_family = AF_INET;
    serveur.sin_port   = htons(PORT);
    inet_pton(AF_INET, SERVEUR_IP, &serveur.sin_addr);

    printf("=== Agent simulateur demarré ===\n");
    printf("Cible : %s:%d\n\n", SERVEUR_IP, PORT);

    int choix = argc > 1 ? atoi(argv[1]) : 1;

    switch (choix) {
        case 1: scenario_normal(sock, &serveur);    break;
        case 2: scenario_port_scan(sock, &serveur); break;
        case 3: scenario_flood(sock, &serveur);     break;
        case 4: scenario_mixte(sock, &serveur);     break;
        default:
            printf("Usage: ./agent [1=normal 2=portscan 3=flood 4=mixte]\n");
    }

    printf("\n[AGENT] Scenario termine.\n");
    close(sock);
    return 0;
}
