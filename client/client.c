/*
 * client/client.c
 * Terminal client interactif — agent ou contrôleur de l'aéroport
 * Usage : ./client_erp [adresse_ip] [port]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>

#define DEFAULT_IP   "127.0.0.1"
#define DEFAULT_PORT 8080
#define BUFFER_SIZE  4096

static int sock_fd = -1;
static int running = 1;
static pthread_mutex_t lock_state = PTHREAD_MUTEX_INITIALIZER;

static void* receive_thread(void *arg) {
    (void)arg;
    char buffer[BUFFER_SIZE];
    while (1) {
        int is_running;
        pthread_mutex_lock(&lock_state);
        is_running = running;
        pthread_mutex_unlock(&lock_state);
        if (!is_running) break;
        
        memset(buffer, 0, sizeof(buffer));
        int n = recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
        if (n <= 0) {
            printf("\n[Client] Serveur déconnecté.\n");
            pthread_mutex_lock(&lock_state);
            running = 0;
            pthread_mutex_unlock(&lock_state);
            break;
        }
        printf("%s", buffer);
        fflush(stdout);
    }
    return NULL;
}

static void aide_locale(void) {
    printf("\n── Aide ─────────────────────────────────────────────────\n");
    printf("  LIST_VOLS | GET_VOL <num>\n");
    printf("  ADD_VOL <num> <dest> <comp> <h_dep> <h_arr> <cap>\n");
    printf("  UPDATE_STATUT <num> <A_LHEURE|RETARDE|ANNULE|EN_VOL|ATTERRI|EN_EMBARQUEMENT>\n");
    printf("  ADD_PASSAGER <nom> <prenom> <cin> <numero_vol>\n");
    printf("  CHECKIN <cin> <numero_vol> | LIST_PASSAGERS <vol>\n");
    printf("  DEMANDER_PISTE <vol> | LIBERER_PISTE <id> | LIST_PISTES\n");
    printf("  ALERTE <INFO|URGENCE|METEO|TECHNIQUE> <message>\n");
    printf("  LIST_ALERTES | HELP | QUIT\n");
    printf("─────────────────────────────────────────────────────────\n\n");
}

int main(int argc, char *argv[]) {
    const char *ip   = (argc >= 2) ? argv[1] : DEFAULT_IP;
    int         port = (argc >= 3) ? atoi(argv[2]) : DEFAULT_PORT;

    printf("╔══════════════════════════════════════╗\n");
    printf("║   Mini ERP Aéroport — Client         ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("Connexion à %s:%d...\n\n", ip, port);

    sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd < 0) { perror("socket"); return EXIT_FAILURE; }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_port   = htons(port);
    if (inet_pton(AF_INET, ip, &server.sin_addr) <= 0) {
        fprintf(stderr, "IP invalide: %s\n", ip); return EXIT_FAILURE;
    }
    if (connect(sock_fd, (struct sockaddr*)&server, sizeof(server)) < 0) {
        perror("connect"); return EXIT_FAILURE;
    }
    printf("Connecté! Tapez '?' pour l'aide locale.\n\n");

    pthread_t recv_t;
    pthread_create(&recv_t, NULL, receive_thread, NULL);

    char input[BUFFER_SIZE];
    while (1) {
        int is_running;
        pthread_mutex_lock(&lock_state);
        is_running = running;
        pthread_mutex_unlock(&lock_state);
        if (!is_running) break;
        
        if (!fgets(input, sizeof(input), stdin)) break;
        input[strcspn(input, "\n")] = '\0';
        if (strcmp(input, "?") == 0) { aide_locale(); continue; }
        if (strlen(input) == 0) continue;
        strncat(input, "\n", sizeof(input) - strlen(input) - 1);
        if (send(sock_fd, input, strlen(input), 0) < 0) { perror("send"); break; }
        if (strncmp(input, "QUIT", 4) == 0) {
            pthread_mutex_lock(&lock_state);
            running = 0;
            pthread_mutex_unlock(&lock_state);
            break;
        }
    }

    pthread_mutex_lock(&lock_state);
    running = 0;
    pthread_mutex_unlock(&lock_state);
    shutdown(sock_fd, SHUT_RDWR);
    close(sock_fd);
    pthread_join(recv_t, NULL);
    printf("\n[Client] Déconnecté.\n");
    return EXIT_SUCCESS;
}
