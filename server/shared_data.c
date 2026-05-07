/*
 * server/shared_data.c
 * Initialisation, destruction et accès thread-safe aux données partagées
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/shared_data.h"

/* Instance globale unique */
SharedData airport;

/* ─────────────────────────────────────────────
   INIT / DESTROY
───────────────────────────────────────────── */
void shared_data_init(void) {
    memset(&airport, 0, sizeof(SharedData));

    pthread_mutex_init(&airport.mutex_vols,      NULL);
    pthread_mutex_init(&airport.mutex_passagers, NULL);
    pthread_mutex_init(&airport.mutex_pistes,    NULL);
    pthread_mutex_init(&airport.mutex_alertes,   NULL);
    pthread_mutex_init(&airport.mutex_running,   NULL);

    pthread_cond_init(&airport.cond_piste_dispo,      NULL);
    pthread_cond_init(&airport.cond_nouvelle_alerte,  NULL);

    /* Sémaphore : MAX_AGENTS agents simultanés au check-in */
    sem_init(&airport.sem_checkin, 0, MAX_AGENTS);

    /* Initialiser les pistes */
    for (int i = 0; i < NB_PISTES; i++) {
        airport.pistes[i].id     = i + 1;
        airport.pistes[i].statut = PISTE_LIBRE;
        strcpy(airport.pistes[i].vol_en_cours, "---");
    }
    airport.pistes_libres = NB_PISTES;

    airport.running = 1;
    printf("[SharedData] Initialisation OK — %d pistes, %d agents max au check-in\n",
           NB_PISTES, MAX_AGENTS);
}

void shared_data_destroy(void) {
    pthread_mutex_destroy(&airport.mutex_vols);
    pthread_mutex_destroy(&airport.mutex_passagers);
    pthread_mutex_destroy(&airport.mutex_pistes);
    pthread_mutex_destroy(&airport.mutex_alertes);
    pthread_mutex_destroy(&airport.mutex_running);
    pthread_cond_destroy(&airport.cond_piste_dispo);
    pthread_cond_destroy(&airport.cond_nouvelle_alerte);
    sem_destroy(&airport.sem_checkin);
    printf("[SharedData] Ressources libérées.\n");
}

/* ─────────────────────────────────────────────
   DONNÉES DE TEST
───────────────────────────────────────────── */
void shared_data_seed(void) {
    Vol v1 = {"TU101","Paris","Tunisair","08:00","10:30",180,45,VOL_EN_EMBARQUEMENT,-1};
    Vol v2 = {"AF202","Lyon","Air France","09:15","11:45",200,120,VOL_A_LHEURE,-1};
    Vol v3 = {"TK303","Istanbul","Turkish Air","12:00","15:30",250,0,VOL_RETARDE,-1};
    Vol v4 = {"RY404","Rome","Ryanair","14:30","16:00",189,75,VOL_A_LHEURE,-1};
    add_vol(v1); add_vol(v2); add_vol(v3); add_vol(v4);

    Passager p1 = {"Ben Ali","Mohamed","12345678","TU101",1,0};
    Passager p2 = {"Dupont","Claire","87654321","AF202",0,0};
    Passager p3 = {"Sassi","Ines","11223344","TU101",1,1};
    add_passager(p1); add_passager(p2); add_passager(p3);

    add_alerte(ALERTE_INFO,    "Bienvenue sur le système ERP Aéroport");
    add_alerte(ALERTE_METEO,   "Vent fort prévu à 15h — piste 2 sous surveillance");
    printf("[SharedData] Données de test chargées.\n");
}

/* ─────────────────────────────────────────────
   HELPERS VOLS
───────────────────────────────────────────── */
Vol* find_vol(const char *numero) {
    for (int i = 0; i < airport.nb_vols; i++)
        if (strcmp(airport.vols[i].numero, numero) == 0)
            return &airport.vols[i];
    return NULL;
}

int add_vol(Vol v) {
    pthread_mutex_lock(&airport.mutex_vols);
    if (airport.nb_vols >= MAX_VOLS) {
        pthread_mutex_unlock(&airport.mutex_vols);
        return -1;
    }
    airport.vols[airport.nb_vols++] = v;
    printf("[Vols] Vol %s ajouté vers %s\n", v.numero, v.destination);
    pthread_mutex_unlock(&airport.mutex_vols);
    return 0;
}

int update_statut_vol(const char *numero, StatutVol statut) {
    pthread_mutex_lock(&airport.mutex_vols);
    Vol *v = find_vol(numero);
    if (!v) { pthread_mutex_unlock(&airport.mutex_vols); return -1; }
    v->statut = statut;
    printf("[Vols] Vol %s → statut : %s\n", numero, statut_to_string(statut));
    pthread_mutex_unlock(&airport.mutex_vols);
    return 0;
}

/* ─────────────────────────────────────────────
   HELPERS PASSAGERS
───────────────────────────────────────────── */
Passager* find_passager(const char *cin) {
    for (int i = 0; i < airport.nb_passagers; i++)
        if (strcmp(airport.passagers[i].cin, cin) == 0)
            return &airport.passagers[i];
    return NULL;
}

int add_passager(Passager p) {
    pthread_mutex_lock(&airport.mutex_passagers);
    if (airport.nb_passagers >= MAX_PASSAGERS) {
        pthread_mutex_unlock(&airport.mutex_passagers);
        return -1;
    }
    airport.passagers[airport.nb_passagers++] = p;
    printf("[Passagers] Passager %s %s enregistré\n", p.prenom, p.nom);
    pthread_mutex_unlock(&airport.mutex_passagers);
    return 0;
}

int checkin_passager(const char *cin, const char *numero_vol) {
    /* Sémaphore : limite le nombre d'agents simultanés au check-in */
    sem_wait(&airport.sem_checkin);   /* P() — entre dans la zone check-in */

    pthread_mutex_lock(&airport.mutex_passagers);
    Passager *p = find_passager(cin);
    int result = -1;
    if (p && strcmp(p->numero_vol, numero_vol) == 0) {
        p->bagage_enregistre = 1;
        printf("[Check-in] Passager %s %s — bagages enregistrés\n", p->prenom, p->nom);
        result = 0;
    }
    pthread_mutex_unlock(&airport.mutex_passagers);

    sem_post(&airport.sem_checkin);   /* V() — libère une place */
    return result;
}

/* ─────────────────────────────────────────────
   HELPERS PISTES
───────────────────────────────────────────── */
int demander_piste(const char *numero_vol) {
    pthread_mutex_lock(&airport.mutex_pistes);

    /* Attente conditionnelle : bloque si toutes les pistes sont occupées */
    while (airport.pistes_libres == 0) {
        printf("[Pistes] Vol %s en attente d'une piste...\n", numero_vol);
        pthread_cond_wait(&airport.cond_piste_dispo, &airport.mutex_pistes);
    }

    /* Attribuer la première piste libre */
    for (int i = 0; i < NB_PISTES; i++) {
        if (airport.pistes[i].statut == PISTE_LIBRE) {
            airport.pistes[i].statut = PISTE_OCCUPEE;
            strncpy(airport.pistes[i].vol_en_cours, numero_vol, 15);
            airport.pistes_libres--;
            printf("[Pistes] Piste %d attribuée au vol %s (restantes: %d)\n",
                   airport.pistes[i].id, numero_vol, airport.pistes_libres);
            pthread_mutex_unlock(&airport.mutex_pistes);
            return airport.pistes[i].id;
        }
    }
    pthread_mutex_unlock(&airport.mutex_pistes);
    return -1;
}

void liberer_piste(int id_piste) {
    pthread_mutex_lock(&airport.mutex_pistes);
    int idx = id_piste - 1;
    if (idx >= 0 && idx < NB_PISTES) {
        airport.pistes[idx].statut = PISTE_LIBRE;
        strcpy(airport.pistes[idx].vol_en_cours, "---");
        airport.pistes_libres++;
        printf("[Pistes] Piste %d libérée (disponibles: %d)\n",
               id_piste, airport.pistes_libres);
        /* Réveille TOUS les vols en attente */
        pthread_cond_broadcast(&airport.cond_piste_dispo);
    }
    pthread_mutex_unlock(&airport.mutex_pistes);
}

/* ─────────────────────────────────────────────
   HELPERS ALERTES
───────────────────────────────────────────── */
int add_alerte(TypeAlerte type, const char *message) {
    pthread_mutex_lock(&airport.mutex_alertes);
    if (airport.nb_alertes >= MAX_ALERTES) {
        pthread_mutex_unlock(&airport.mutex_alertes);
        return -1;
    }
    Alerte *a  = &airport.alertes[airport.nb_alertes];
    a->id      = airport.nb_alertes + 1;
    a->type    = type;
    strncpy(a->message, message, 255);

    time_t now = time(NULL);
    strftime(a->timestamp, 32, "%Y-%m-%d %H:%M:%S", localtime(&now));
    airport.nb_alertes++;

    printf("[Alerte][%s] %s\n", alerte_type_to_string(type), message);
    pthread_cond_broadcast(&airport.cond_nouvelle_alerte);
    pthread_mutex_unlock(&airport.mutex_alertes);
    return 0;
}

/* ─────────────────────────────────────────────
   SÉRIALISATION
───────────────────────────────────────────── */
char* statut_to_string(StatutVol s) {
    switch (s) {
        case VOL_A_LHEURE:       return "A_LHEURE";
        case VOL_RETARDE:        return "RETARDE";
        case VOL_ANNULE:         return "ANNULE";
        case VOL_EN_VOL:         return "EN_VOL";
        case VOL_ATTERRI:        return "ATTERRI";
        case VOL_EN_EMBARQUEMENT:return "EN_EMBARQUEMENT";
        default:                 return "INCONNU";
    }
}

StatutVol string_to_statut(const char *s) {
    if (strcmp(s,"RETARDE")==0)         return VOL_RETARDE;
    if (strcmp(s,"ANNULE")==0)          return VOL_ANNULE;
    if (strcmp(s,"EN_VOL")==0)          return VOL_EN_VOL;
    if (strcmp(s,"ATTERRI")==0)         return VOL_ATTERRI;
    if (strcmp(s,"EN_EMBARQUEMENT")==0) return VOL_EN_EMBARQUEMENT;
    return VOL_A_LHEURE;
}

char* alerte_type_to_string(TypeAlerte t) {
    switch (t) {
        case ALERTE_INFO:      return "INFO";
        case ALERTE_URGENCE:   return "URGENCE";
        case ALERTE_METEO:     return "METEO";
        case ALERTE_TECHNIQUE: return "TECHNIQUE";
        default:               return "INCONNU";
    }
}

/* Retourne une ligne texte représentant un vol */
static char vol_buf[512];
char* vol_to_string(Vol *v) {
    snprintf(vol_buf, sizeof(vol_buf),
             "%-8s | %-20s | %-15s | dep:%s arr:%s | cap:%d libre:%d | %s",
             v->numero, v->destination, v->compagnie,
             v->heure_depart, v->heure_arrivee,
             v->capacite, v->places_libres,
             statut_to_string(v->statut));
    return vol_buf;
}
