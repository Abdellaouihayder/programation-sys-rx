/*
 * modules/alertes.c
 * Thread des alertes — se réveille à chaque nouvelle alerte (pthread_cond)
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "../include/shared_data.h"

void* gerer_alertes(void *arg) {
    (void)arg;
    printf("[Thread Alertes] Démarré — en attente de nouvelles alertes\n");

    int derniere_vue = 0;

    while (1) {
        pthread_mutex_lock(&airport.mutex_running);
        int running = airport.running;
        pthread_mutex_unlock(&airport.mutex_running);
        if (!running) break;

        pthread_mutex_lock(&airport.mutex_alertes);

        /* Attente conditionnelle : dort jusqu'à nouvelle alerte */
        while (airport.nb_alertes == derniere_vue && airport.running) {
            pthread_cond_wait(&airport.cond_nouvelle_alerte,
                              &airport.mutex_alertes);
        }

        /* Traiter toutes les alertes non encore traitées */
        for (int i = derniere_vue; i < airport.nb_alertes; i++) {
            Alerte *a = &airport.alertes[i];
            const char *niveau = (a->type == ALERTE_URGENCE) ? "🚨 URGENCE" :
                                 (a->type == ALERTE_METEO)   ? "🌩 METEO"   :
                                 (a->type == ALERTE_TECHNIQUE)? "🔧 TECH"   : "ℹ INFO";
            printf("[Thread Alertes] %s [%s] %s\n", niveau, a->timestamp, a->message);

            /* Urgence → broadcast aux threads vols et pistes */
            if (a->type == ALERTE_URGENCE) {
                printf("[Thread Alertes] ⚠ URGENCE — notification diffusée!\n");
                pthread_cond_broadcast(&airport.cond_piste_dispo);
            }
        }
        derniere_vue = airport.nb_alertes;
        pthread_mutex_unlock(&airport.mutex_alertes);
    }

    printf("[Thread Alertes] Arrêt\n");
    return NULL;
}
