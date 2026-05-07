/*
 * server/protocol.c
 * Parseur de commandes réseau et construction des réponses
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/shared_data.h"
#include "../include/protocol.h"

static char response[BUFFER_SIZE * 4];

char* traiter_commande(const char *cmd) {
    memset(response, 0, sizeof(response));

    char buf[BUFFER_SIZE];
    strncpy(buf, cmd, BUFFER_SIZE - 1);

    /* Extraire le premier mot (la commande) */
    char *token = strtok(buf, " \n\r");
    if (!token) {
        snprintf(response, sizeof(response), "%s Commande vide", REP_ERROR);
        return response;
    }

    /* ── LIST_VOLS ── */
    if (strcmp(token, CMD_LIST_VOLS) == 0) {
        pthread_mutex_lock(&airport.mutex_vols);
        if (airport.nb_vols == 0) {
            snprintf(response, sizeof(response), "%s Aucun vol enregistré", REP_OK);
        } else {
            char line[256];
            snprintf(response, sizeof(response), "%s %d vol(s):\n", REP_OK, airport.nb_vols);
            for (int i = 0; i < airport.nb_vols; i++) {
                snprintf(line, sizeof(line), "  %s\n", vol_to_string(&airport.vols[i]));
                strncat(response, line, sizeof(response) - strlen(response) - 1);
            }
        }
        pthread_mutex_unlock(&airport.mutex_vols);
        return response;
    }

    /* ── GET_VOL <numero> ── */
    if (strcmp(token, CMD_GET_VOL) == 0) {
        char *num = strtok(NULL, " \n\r");
        if (!num) { snprintf(response, sizeof(response), "%s Usage: GET_VOL <numero>", REP_ERROR); return response; }
        pthread_mutex_lock(&airport.mutex_vols);
        Vol *v = find_vol(num);
        if (!v) snprintf(response, sizeof(response), "%s Vol %s introuvable", REP_NOT_FOUND, num);
        else    snprintf(response, sizeof(response), "%s %s", REP_OK, vol_to_string(v));
        pthread_mutex_unlock(&airport.mutex_vols);
        return response;
    }

    /* ── ADD_VOL <numero> <destination> <compagnie> <h_dep> <h_arr> <capacite> ── */
    if (strcmp(token, CMD_ADD_VOL) == 0) {
        Vol v; memset(&v, 0, sizeof(v));
        char *num   = strtok(NULL, " "); if (!num)   goto bad_add_vol;
        char *dest  = strtok(NULL, " "); if (!dest)  goto bad_add_vol;
        char *comp  = strtok(NULL, " "); if (!comp)  goto bad_add_vol;
        char *hdep  = strtok(NULL, " "); if (!hdep)  goto bad_add_vol;
        char *harr  = strtok(NULL, " "); if (!harr)  goto bad_add_vol;
        char *cap   = strtok(NULL, " "); if (!cap)   goto bad_add_vol;
        strncpy(v.numero,       num,  15);
        strncpy(v.destination,  dest, 63);
        strncpy(v.compagnie,    comp, 63);
        strncpy(v.heure_depart, hdep, 7);
        strncpy(v.heure_arrivee,harr, 7);
        v.capacite     = atoi(cap);
        v.places_libres= v.capacite;
        v.statut       = VOL_A_LHEURE;
        v.piste_attribuee = -1;
        if (add_vol(v) == 0)
            snprintf(response, sizeof(response), "%s Vol %s créé", REP_OK, v.numero);
        else
            snprintf(response, sizeof(response), "%s Liste des vols pleine", REP_FULL);
        return response;
        bad_add_vol:
        snprintf(response, sizeof(response),
                 "%s Usage: ADD_VOL <numero> <destination> <compagnie> <h_dep> <h_arr> <capacite>", REP_ERROR);
        return response;
    }

    /* ── UPDATE_STATUT <numero> <statut> ── */
    if (strcmp(token, CMD_UPDATE_STATUT) == 0) {
        char *num = strtok(NULL, " "); char *st = strtok(NULL, " \n\r");
        if (!num || !st) { snprintf(response, sizeof(response), "%s Usage: UPDATE_STATUT <numero> <statut>", REP_ERROR); return response; }
        if (update_statut_vol(num, string_to_statut(st)) == 0)
            snprintf(response, sizeof(response), "%s Vol %s mis à jour → %s", REP_OK, num, st);
        else
            snprintf(response, sizeof(response), "%s Vol %s introuvable", REP_NOT_FOUND, num);
        return response;
    }

    /* ── ADD_PASSAGER <nom> <prenom> <cin> <numero_vol> ── */
    if (strcmp(token, CMD_ADD_PASSAGER) == 0) {
        Passager p; memset(&p, 0, sizeof(p));
        char *nom  = strtok(NULL, " "); if (!nom)  goto bad_pass;
        char *pre  = strtok(NULL, " "); if (!pre)  goto bad_pass;
        char *cin  = strtok(NULL, " "); if (!cin)  goto bad_pass;
        char *vol  = strtok(NULL, " \n\r"); if (!vol) goto bad_pass;
        strncpy(p.nom,        nom, 63);
        strncpy(p.prenom,     pre, 63);
        strncpy(p.cin,        cin, 15);
        strncpy(p.numero_vol, vol, 15);
        if (add_passager(p) == 0)
            snprintf(response, sizeof(response), "%s Passager %s %s ajouté", REP_OK, p.prenom, p.nom);
        else
            snprintf(response, sizeof(response), "%s Liste des passagers pleine", REP_FULL);
        return response;
        bad_pass:
        snprintf(response, sizeof(response),
                 "%s Usage: ADD_PASSAGER <nom> <prenom> <cin> <numero_vol>", REP_ERROR);
        return response;
    }

    /* ── CHECKIN <cin> <numero_vol> ── */
    if (strcmp(token, CMD_CHECKIN) == 0) {
        char *cin = strtok(NULL, " "); char *vol = strtok(NULL, " \n\r");
        if (!cin || !vol) { snprintf(response, sizeof(response), "%s Usage: CHECKIN <cin> <numero_vol>", REP_ERROR); return response; }
        if (checkin_passager(cin, vol) == 0)
            snprintf(response, sizeof(response), "%s Check-in effectué pour %s", REP_OK, cin);
        else
            snprintf(response, sizeof(response), "%s Passager ou vol introuvable", REP_NOT_FOUND);
        return response;
    }

    /* ── LIST_PASSAGERS <numero_vol> ── */
    if (strcmp(token, CMD_LIST_PASSAGERS) == 0) {
        char *vol = strtok(NULL, " \n\r");
        if (!vol) { snprintf(response, sizeof(response), "%s Usage: LIST_PASSAGERS <numero_vol>", REP_ERROR); return response; }
        pthread_mutex_lock(&airport.mutex_passagers);
        int count = 0;
        char line[256];
        snprintf(response, sizeof(response), "%s Passagers vol %s:\n", REP_OK, vol);
        for (int i = 0; i < airport.nb_passagers; i++) {
            if (strcmp(airport.passagers[i].numero_vol, vol) == 0) {
                snprintf(line, sizeof(line), "  %s %s (CIN:%s) bagage:%s embarqué:%s\n",
                         airport.passagers[i].prenom, airport.passagers[i].nom,
                         airport.passagers[i].cin,
                         airport.passagers[i].bagage_enregistre ? "OUI" : "NON",
                         airport.passagers[i].embarque ? "OUI" : "NON");
                strncat(response, line, sizeof(response) - strlen(response) - 1);
                count++;
            }
        }
        if (count == 0) snprintf(response, sizeof(response), "%s Aucun passager pour ce vol", REP_OK);
        pthread_mutex_unlock(&airport.mutex_passagers);
        return response;
    }

    /* ── DEMANDER_PISTE <numero_vol> ── */
    if (strcmp(token, CMD_DEMANDER_PISTE) == 0) {
        char *vol = strtok(NULL, " \n\r");
        if (!vol) { snprintf(response, sizeof(response), "%s Usage: DEMANDER_PISTE <numero_vol>", REP_ERROR); return response; }
        int piste = demander_piste(vol);
        if (piste > 0)
            snprintf(response, sizeof(response), "%s Piste %d attribuée au vol %s", REP_OK, piste, vol);
        else
            snprintf(response, sizeof(response), "%s Erreur attribution piste", REP_ERROR);
        return response;
    }

    /* ── LIBERER_PISTE <id_piste> ── */
    if (strcmp(token, CMD_LIBERER_PISTE) == 0) {
        char *id = strtok(NULL, " \n\r");
        if (!id) { snprintf(response, sizeof(response), "%s Usage: LIBERER_PISTE <id_piste>", REP_ERROR); return response; }
        liberer_piste(atoi(id));
        snprintf(response, sizeof(response), "%s Piste %s libérée", REP_OK, id);
        return response;
    }

    /* ── LIST_PISTES ── */
    if (strcmp(token, CMD_LIST_PISTES) == 0) {
        pthread_mutex_lock(&airport.mutex_pistes);
        char line[128];
        snprintf(response, sizeof(response), "%s Pistes (%d libres/%d):\n",
                 REP_OK, airport.pistes_libres, NB_PISTES);
        for (int i = 0; i < NB_PISTES; i++) {
            snprintf(line, sizeof(line), "  Piste %d — %s — vol: %s\n",
                     airport.pistes[i].id,
                     airport.pistes[i].statut == PISTE_LIBRE ? "LIBRE" : "OCCUPEE",
                     airport.pistes[i].vol_en_cours);
            strncat(response, line, sizeof(response) - strlen(response) - 1);
        }
        pthread_mutex_unlock(&airport.mutex_pistes);
        return response;
    }

    /* ── ALERTE <type> <message...> ── */
    if (strcmp(token, CMD_ALERTE) == 0) {
        char *type_str = strtok(NULL, " ");
        char *msg      = strtok(NULL, "\n\r");
        if (!type_str || !msg) { snprintf(response, sizeof(response), "%s Usage: ALERTE <type> <message>", REP_ERROR); return response; }
        TypeAlerte t = ALERTE_INFO;
        if (strcmp(type_str,"URGENCE")==0)   t = ALERTE_URGENCE;
        else if (strcmp(type_str,"METEO")==0) t = ALERTE_METEO;
        else if (strcmp(type_str,"TECHNIQUE")==0) t = ALERTE_TECHNIQUE;
        add_alerte(t, msg);
        snprintf(response, sizeof(response), "%s Alerte [%s] enregistrée", REP_OK, type_str);
        return response;
    }

    /* ── LIST_ALERTES ── */
    if (strcmp(token, CMD_LIST_ALERTES) == 0) {
        pthread_mutex_lock(&airport.mutex_alertes);
        char line[384];
        snprintf(response, sizeof(response), "%s %d alerte(s):\n", REP_OK, airport.nb_alertes);
        for (int i = 0; i < airport.nb_alertes; i++) {
            snprintf(line, sizeof(line), "  [%s][%s] %s\n",
                     airport.alertes[i].timestamp,
                     alerte_type_to_string(airport.alertes[i].type),
                     airport.alertes[i].message);
            strncat(response, line, sizeof(response) - strlen(response) - 1);
        }
        pthread_mutex_unlock(&airport.mutex_alertes);
        return response;
    }

    /* ── HELP ── */
    if (strcmp(token, CMD_HELP) == 0) {
        snprintf(response, sizeof(response),
            "%s Commandes disponibles:\n"
            "  LIST_VOLS\n"
            "  ADD_VOL <numero> <destination> <compagnie> <h_dep> <h_arr> <capacite>\n"
            "  UPDATE_STATUT <numero> <A_LHEURE|RETARDE|ANNULE|EN_VOL|ATTERRI|EN_EMBARQUEMENT>\n"
            "  GET_VOL <numero>\n"
            "  ADD_PASSAGER <nom> <prenom> <cin> <numero_vol>\n"
            "  CHECKIN <cin> <numero_vol>\n"
            "  LIST_PASSAGERS <numero_vol>\n"
            "  DEMANDER_PISTE <numero_vol>\n"
            "  LIBERER_PISTE <id_piste>\n"
            "  LIST_PISTES\n"
            "  ALERTE <INFO|URGENCE|METEO|TECHNIQUE> <message>\n"
            "  LIST_ALERTES\n"
            "  QUIT\n", REP_OK);
        return response;
    }

    snprintf(response, sizeof(response), "%s Commande inconnue: %s (tapez HELP)", REP_ERROR, token);
    return response;
}
