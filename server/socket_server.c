/*
 * server/socket_server.c
 * Serveur TCP multi-clients — chaque connexion est servie dans son propre thread
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include "../include/shared_data.h"
#include "../include/protocol.h"

typedef struct {
    int               client_fd;
    struct sockaddr_in addr;
    int               id;
} ClientInfo;

static int client_counter = 0;
static pthread_mutex_t mutex_counter = PTHREAD_MUTEX_INITIALIZER;

static int send_text(int fd, const char *text) {
    size_t len = strlen(text);
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, text + sent, len - sent, 0);
        if (n < 0) {
            perror("send");
            return -1;
        }
        if (n == 0) break;
        sent += n;
    }
    return (sent == len) ? 0 : -1;
}

/* ─────────────────────────────────────────────
   THREAD HANDLER — un par client connecté
───────────────────────────────────────────── */
static void* handle_client(void *arg) {
    ClientInfo *info  = (ClientInfo *)arg;
    int         fd    = info->client_fd;
    int         id    = info->id;
    char        ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &info->addr.sin_addr, ip, sizeof(ip));
    free(info);

    printf("[Serveur] Client #%d connecté depuis %s\n", id, ip);

    /* Message de bienvenue */
    const char *welcome =
        "=== Mini ERP Aéroport ===\n"
        "Tapez HELP pour voir les commandes disponibles.\n"
        "> ";
    if (send_text(fd, welcome) < 0) {
        close(fd);
        pthread_detach(pthread_self());
        return NULL;
    }

    char buffer[BUFFER_SIZE];
    while (1) {
        memset(buffer, 0, sizeof(buffer));
        int n = recv(fd, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0) break;                        /* déconnexion */

        /* Supprimer \r\n */
        buffer[strcspn(buffer, "\r\n")] = '\0';

        if (strlen(buffer) == 0) {
            if (send_text(fd, "> ") < 0) break;
            continue;
        }

        printf("[Client #%d] → %s\n", id, buffer);

        if (strcmp(buffer, CMD_QUIT) == 0) {
            (void)send_text(fd, "Au revoir!\n");
            break;
        }

        char *rep = traiter_commande(buffer);
        if (send_text(fd, rep) < 0) break;
        if (send_text(fd, "\n> ") < 0) break;
    }

    close(fd);
    printf("[Serveur] Client #%d déconnecté\n", id);
    pthread_detach(pthread_self());
    return NULL;
}

/* ─────────────────────────────────────────────
   THREAD SERVEUR PRINCIPAL
───────────────────────────────────────────── */
void* run_server(void *arg) {
    (void)arg;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) { perror("socket"); pthread_exit(NULL); }

    /* Réutilisation immédiate du port après redémarrage */
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family      = AF_INET;
    addr.sin_port        = htons(PORT);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(server_fd); pthread_exit(NULL);
    }
    if (listen(server_fd, BACKLOG) < 0) {
        perror("listen"); close(server_fd); pthread_exit(NULL);
    }

    printf("[Serveur] En écoute sur le port %d...\n", PORT);

    while (1) {
        /* Vérifier si le serveur doit s'arrêter */
        pthread_mutex_lock(&airport.mutex_running);
        int running = airport.running;
        pthread_mutex_unlock(&airport.mutex_running);
        if (!running) break;

        ClientInfo *info = malloc(sizeof(ClientInfo));
        if (!info) {
            perror("malloc");
            continue;
        }
        socklen_t len    = sizeof(info->addr);
        info->client_fd  = accept(server_fd,
                                  (struct sockaddr*)&info->addr, &len);
        if (info->client_fd < 0) {
            if (errno != EINTR) perror("accept");
            free(info);
            continue;
        }

        pthread_mutex_lock(&mutex_counter);
        info->id = ++client_counter;
        pthread_mutex_unlock(&mutex_counter);

        pthread_t t;
        pthread_create(&t, NULL, handle_client, info);
        /* pthread_detach est appelé dans handle_client lui-même */
    }

    close(server_fd);
    printf("[Serveur] Arrêt du serveur TCP.\n");
    return NULL;
}
