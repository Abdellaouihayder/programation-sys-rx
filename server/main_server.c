/*
 * server/main_server.c
 * Point d'entrée principal — initialise les données, lance les threads
 * et attend un signal d'arrêt (Ctrl+C).
 */
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include "../include/shared_data.h"

/* Déclarations des fonctions de thread des modules */
extern void* gerer_vols(void *arg);
extern void* gerer_passagers(void *arg);
extern void* gerer_pistes(void *arg);
extern void* gerer_alertes(void *arg);
extern void* run_server(void *arg);

/* ─────────────────────────────────────────────
   GESTIONNAIRE DE SIGNAL — arrêt propre
───────────────────────────────────────────── */
static void signal_handler(int sig) {
    (void)sig;
    printf("\n[Main] Signal reçu — arrêt en cours...\n");
    pthread_mutex_lock(&airport.mutex_running);
    airport.running = 0;
    pthread_mutex_unlock(&airport.mutex_running);
    /* Réveiller les threads bloqués sur des conditions */
    pthread_cond_broadcast(&airport.cond_piste_dispo);
    pthread_cond_broadcast(&airport.cond_nouvelle_alerte);
}

/* ─────────────────────────────────────────────
   MAIN
───────────────────────────────────────────── */
int main(void) {
    printf("╔══════════════════════════════════════╗\n");
    printf("║     Mini ERP Aéroport - Serveur      ║\n");
    printf("╚══════════════════════════════════════╝\n\n");

    /* Initialisation des données partagées et des primitives de sync */
    shared_data_init();
    shared_data_seed();

    /* Un client qui se déconnecte ne doit pas tuer le serveur TCP. */
    signal(SIGPIPE, SIG_IGN);

    /* Gestionnaire Ctrl+C */
    signal(SIGINT,  signal_handler);
    signal(SIGTERM, signal_handler);

    /* ── Lancement des threads métier ── */
    pthread_t t_vols, t_passagers, t_pistes, t_alertes, t_serveur;

    pthread_create(&t_alertes,   NULL, gerer_alertes,   NULL);
    pthread_create(&t_vols,      NULL, gerer_vols,      NULL);
    pthread_create(&t_passagers, NULL, gerer_passagers, NULL);
    pthread_create(&t_pistes,    NULL, gerer_pistes,    NULL);
    pthread_create(&t_serveur,   NULL, run_server,      NULL);

    printf("[Main] 5 threads démarrés (alertes, vols, passagers, pistes, serveur)\n");
    printf("[Main] Appuyez sur Ctrl+C pour arrêter.\n\n");

    /* Attente de la fin de tous les threads */
    pthread_join(t_alertes,   NULL);
    pthread_join(t_vols,      NULL);
    pthread_join(t_passagers, NULL);
    pthread_join(t_pistes,    NULL);
    pthread_join(t_serveur,   NULL);

    /* Nettoyage */
    shared_data_destroy();

    printf("[Main] Serveur arrêté proprement. Au revoir!\n");
    return EXIT_SUCCESS;
}
