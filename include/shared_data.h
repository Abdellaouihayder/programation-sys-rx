#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include <pthread.h>
#include <semaphore.h>

#define MAX_VOLS        100
#define MAX_PASSAGERS   500
#define NB_PISTES       3
#define MAX_AGENTS      5
#define MAX_ALERTES     50
#define PORT            8080
#define BACKLOG         10
#define BUFFER_SIZE     1024

typedef enum { VOL_A_LHEURE, VOL_RETARDE, VOL_ANNULE,
               VOL_EN_VOL, VOL_ATTERRI, VOL_EN_EMBARQUEMENT } StatutVol;
typedef enum { PISTE_LIBRE, PISTE_OCCUPEE } StatutPiste;
typedef enum { ALERTE_INFO, ALERTE_URGENCE, ALERTE_METEO, ALERTE_TECHNIQUE } TypeAlerte;

typedef struct {
    char      numero[16];
    char      destination[64];
    char      compagnie[64];
    char      heure_depart[8];
    char      heure_arrivee[8];
    int       capacite;
    int       places_libres;
    StatutVol statut;
    int       piste_attribuee;
} Vol;

typedef struct {
    char nom[64];
    char prenom[64];
    char cin[16];
    char numero_vol[16];
    int  bagage_enregistre;
    int  embarque;
} Passager;

typedef struct {
    int         id;
    StatutPiste statut;
    char        vol_en_cours[16];
} Piste;

typedef struct {
    int        id;
    TypeAlerte type;
    char       message[256];
    char       timestamp[32];
} Alerte;

typedef struct {
    Vol             vols[MAX_VOLS];
    int             nb_vols;
    pthread_mutex_t mutex_vols;

    Passager        passagers[MAX_PASSAGERS];
    int             nb_passagers;
    pthread_mutex_t mutex_passagers;
    sem_t           sem_checkin;

    Piste           pistes[NB_PISTES];
    int             pistes_libres;
    pthread_mutex_t mutex_pistes;
    pthread_cond_t  cond_piste_dispo;

    Alerte          alertes[MAX_ALERTES];
    int             nb_alertes;
    pthread_mutex_t mutex_alertes;
    pthread_cond_t  cond_nouvelle_alerte;

    int             running;
    pthread_mutex_t mutex_running;
} SharedData;

extern SharedData airport;

void      shared_data_init(void);
void      shared_data_destroy(void);
void      shared_data_seed(void);
Vol*      find_vol(const char *numero);
int       add_vol(Vol v);
int       update_statut_vol(const char *numero, StatutVol statut);
Passager* find_passager(const char *cin);
int       add_passager(Passager p);
int       checkin_passager(const char *cin, const char *numero_vol);
int       demander_piste(const char *numero_vol);
void      liberer_piste(int id_piste);
int       add_alerte(TypeAlerte type, const char *message);
char*     vol_to_string(Vol *v);
char*     statut_to_string(StatutVol s);
char*     alerte_type_to_string(TypeAlerte t);
StatutVol string_to_statut(const char *s);

#endif
