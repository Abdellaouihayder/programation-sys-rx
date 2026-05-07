#ifndef PROTOCOL_H
#define PROTOCOL_H

/* ── Commandes client → serveur ── */
#define CMD_LIST_VOLS       "LIST_VOLS"
#define CMD_ADD_VOL         "ADD_VOL"
#define CMD_UPDATE_STATUT   "UPDATE_STATUT"
#define CMD_GET_VOL         "GET_VOL"
#define CMD_ADD_PASSAGER    "ADD_PASSAGER"
#define CMD_CHECKIN         "CHECKIN"
#define CMD_LIST_PASSAGERS  "LIST_PASSAGERS"
#define CMD_DEMANDER_PISTE  "DEMANDER_PISTE"
#define CMD_LIBERER_PISTE   "LIBERER_PISTE"
#define CMD_LIST_PISTES     "LIST_PISTES"
#define CMD_ALERTE          "ALERTE"
#define CMD_LIST_ALERTES    "LIST_ALERTES"
#define CMD_QUIT            "QUIT"
#define CMD_HELP            "HELP"

/* ── Réponses serveur → client ── */
#define REP_OK              "OK"
#define REP_ERROR           "ERROR"
#define REP_NOT_FOUND       "NOT_FOUND"
#define REP_FULL            "FULL"
#define REP_WAIT            "WAIT_PISTE"

/*
 * FORMAT DES COMMANDES
 * --------------------
 * LIST_VOLS
 * ADD_VOL     <numero> <destination> <compagnie> <h_dep> <h_arr> <capacite>
 * UPDATE_STATUT <numero> <statut>   (A_LHEURE|RETARDE|ANNULE|EN_VOL|ATTERRI|EN_EMBARQUEMENT)
 * GET_VOL     <numero>
 * ADD_PASSAGER <nom> <prenom> <cin> <numero_vol>
 * CHECKIN     <cin> <numero_vol>
 * LIST_PASSAGERS <numero_vol>
 * DEMANDER_PISTE <numero_vol>
 * LIBERER_PISTE  <id_piste>
 * LIST_PISTES
 * ALERTE      <type> <message>      (INFO|URGENCE|METEO|TECHNIQUE)
 * LIST_ALERTES
 * QUIT
 * HELP
 */

char* traiter_commande(const char *cmd);

#endif
