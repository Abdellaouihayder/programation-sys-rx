/*
 * modules/vols.c
 * Thread de gestion des vols — surveille les statuts et simule des changements
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include "../include/shared_data.h"

/* Simule la progression naturelle d'un vol */
static void simuler_progression_vol(Vol *v) {
    if (v->statut != VOL_EN_EMBARQUEMENT) {
        return;
    }

    /* Après embarquement → demande une piste → EN_VOL */
    printf("[Thread Vols] Vol %s prêt pour le décollage\n", v->numero);
    int piste = demander_piste(v->numero);
    if (piste > 0) {
        v->piste_attribuee = piste;
        v->statut = VOL_EN_VOL;
        printf("[Thread Vols] Vol %s passe en %s sur la piste %d\n",
               v->numero, statut_to_string(v->statut), piste);
        sleep(3);                              /* simulation décollage */
        liberer_piste(piste);
        v->piste_attribuee = -1;
        v->statut = VOL_ATTERRI;
        printf("[Thread Vols] Vol %s a atterri\n", v->numero);
    }
}

/* ─────────────────────────────────────────────
   POINT D'ENTRÉE DU THREAD VOLS
───────────────────────────────────────────── */
void* gerer_vols(void *arg) {
    (void)arg;
    printf("[Thread Vols] Démarré\n");

    while (1) {
        pthread_mutex_lock(&airport.mutex_running);
        int running = airport.running;
        pthread_mutex_unlock(&airport.mutex_running);
        if (!running) break;

        pthread_mutex_lock(&airport.mutex_vols);
        for (int i = 0; i < airport.nb_vols; i++) {
            Vol *v = &airport.vols[i];
            if (v->statut == VOL_EN_EMBARQUEMENT)
                simuler_progression_vol(v);
        }
        pthread_mutex_unlock(&airport.mutex_vols);

        sleep(5);   /* vérification toutes les 5 secondes */
    }

    printf("[Thread Vols] Arrêt\n");
    return NULL;
}
