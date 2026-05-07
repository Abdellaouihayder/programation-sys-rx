# Mini ERP Aéroport — PSR Projet

## Architecture

```
mini_erp_airport/
├── include/
│   ├── shared_data.h     ← Types, structs, données partagées + prototypes
│   └── protocol.h        ← Commandes et format du protocole réseau
├── server/
│   ├── main_server.c     ← Point d'entrée, lance tous les threads
│   ├── shared_data.c     ← Implémentation accès thread-safe aux données
│   ├── protocol.c        ← Parseur de commandes réseau
│   └── socket_server.c   ← Serveur TCP multi-clients
├── modules/
│   ├── vols.c            ← Thread gestion des vols
│   ├── passagers.c       ← Thread gestion des passagers
│   ├── pistes.c          ← Thread surveillance des pistes
│   └── alertes.c         ← Thread alertes (attend sur pthread_cond)
├── client/
│   └── client.c          ← Terminal client interactif
├── Makefile
└── README.md
```

## Notions couvertes

| Notion | Où | Comment |
|---|---|---|
| **Threads** | `main_server.c` | `pthread_create` pour chaque module |
| **Mutex** | `shared_data.c` | `mutex_vols`, `mutex_passagers`, `mutex_pistes` |
| **Variable de condition** | `shared_data.c`, `alertes.c` | `cond_piste_dispo`, `cond_nouvelle_alerte` |
| **Sémaphore** | `shared_data.c` | `sem_checkin` — limite agents au check-in |
| **Sockets TCP** | `socket_server.c`, `client.c` | Serveur multi-clients, un thread par connexion |
| **pthread_join** | `main_server.c` | Attente fin des threads avant arrêt |
| **pthread_detach** | `socket_server.c` | Threads clients libèrent leurs ressources seuls |

## Compilation

```bash
make          # compile serveur et client
make clean    # supprime les binaires
make test     # test automatique (nécessite pkill)
```

## Exécution

Terminal 1 — serveur :
```bash
./serveur
```

Terminal 2, 3, N — clients :
```bash
./client              # connexion locale
./client 192.168.1.x  # connexion réseau
```

## Commandes disponibles

```
LIST_VOLS
ADD_VOL     <numero> <destination> <compagnie> <h_dep> <h_arr> <capacite>
UPDATE_STATUT <numero> <A_LHEURE|RETARDE|ANNULE|EN_VOL|ATTERRI|EN_EMBARQUEMENT>
GET_VOL     <numero>
ADD_PASSAGER <nom> <prenom> <cin> <numero_vol>
CHECKIN     <cin> <numero_vol>
LIST_PASSAGERS <numero_vol>
DEMANDER_PISTE <numero_vol>
LIBERER_PISTE  <id_piste>
LIST_PISTES
ALERTE      <INFO|URGENCE|METEO|TECHNIQUE> <message>
LIST_ALERTES
QUIT
HELP
```

## Scénarios de démonstration

### Scénario 1 — Threads
Lancer le serveur → observer les 5 threads actifs en console.

### Scénario 2 — Synchronisation (pistes)
```
DEMANDER_PISTE TU101   # terminal client 1
DEMANDER_PISTE AF202   # terminal client 2
DEMANDER_PISTE TK303   # terminal client 3  → bloqué si 3 pistes occupées
LIBERER_PISTE 1        # depuis un autre terminal → débloque TK303
```

### Scénario 3 — Sockets multi-clients
Ouvrir 3 terminaux clients simultanément, envoyer des commandes.
