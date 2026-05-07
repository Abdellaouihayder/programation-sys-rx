/*
 * modules/pistes.c
 * Thread de surveillance des pistes — affiche l'état périodiquement
 */
#include <stdio.h>
#include <unistd.h>
#include "../include/shared_data.h"

void* gerer_pistes(void *arg) {
    (void)arg;
    printf("[Thread Pistes] Démarré (%d pistes disponibles)\n", NB_PISTES);

    while (1) {
        pthread_mutex_lock(&airport.mutex_running);
        int running = airport.running;
        pthread_mutex_unlock(&airport.mutex_running);
        if (!running) break;

        pthread_mutex_lock(&airport.mutex_pistes);
        printf("[Thread Pistes] État — %d/%d pistes libres\n",
               airport.pistes_libres, NB_PISTES);
        for (int i = 0; i < NB_PISTES; i++) {
            printf("  Piste %d : %s (vol: %s)\n",
                   airport.pistes[i].id,
                   airport.pistes[i].statut == PISTE_LIBRE ? "LIBRE   " : "OCCUPÉE",
                   airport.pistes[i].vol_en_cours);
        }
        pthread_mutex_unlock(&airport.mutex_pistes);

        sleep(6);
    }

    printf("[Thread Pistes] Arrêt\n");
    return NULL;
}
