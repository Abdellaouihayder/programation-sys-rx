/*
 * modules/passagers.c
 * Thread de gestion des passagers — surveille le taux d'embarquement
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "../include/shared_data.h"

static void afficher_taux_embarquement(const char *numero_vol) {
    pthread_mutex_lock(&airport.mutex_passagers);
    int total = 0, embarques = 0, checked = 0;
    for (int i = 0; i < airport.nb_passagers; i++) {
        if (strcmp(airport.passagers[i].numero_vol, numero_vol) == 0) {
            total++;
            if (airport.passagers[i].bagage_enregistre) checked++;
            if (airport.passagers[i].embarque)          embarques++;
        }
    }
    pthread_mutex_unlock(&airport.mutex_passagers);
    if (total > 0)
        printf("[Thread Passagers] Vol %s — passagers: %d | check-in: %d | embarqués: %d\n",
               numero_vol, total, checked, embarques);
}

void* gerer_passagers(void *arg) {
    (void)arg;
    printf("[Thread Passagers] Démarré (sémaphore: %d agents max)\n", MAX_AGENTS);

    while (1) {
        pthread_mutex_lock(&airport.mutex_running);
        int running = airport.running;
        pthread_mutex_unlock(&airport.mutex_running);
        if (!running) break;

        pthread_mutex_lock(&airport.mutex_vols);
        int nb = airport.nb_vols;
        char numeros[MAX_VOLS][16];
        for (int i = 0; i < nb; i++)
            strncpy(numeros[i], airport.vols[i].numero, 15);
        pthread_mutex_unlock(&airport.mutex_vols);

        for (int i = 0; i < nb; i++)
            afficher_taux_embarquement(numeros[i]);

        sleep(8);
    }

    printf("[Thread Passagers] Arrêt\n");
    return NULL;
}
