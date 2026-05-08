# Mini ERP Aéroport — Système de Gestion d'Aéroport Temps Réel

**Projet PSR (Programmation Système et Réseaux)** — Un système d'exploitation multi-threadsé et distribué pour la gestion complète d'opérations aéroportuaires.

---

## 📋 Vue d'ensemble

Ce projet implémente une **architecture client-serveur TCP multi-clients** avec **5 threads indépendants** gérant en temps réel :
- **Vols** (création, statuts, pistes de décollage/atterrissage)
- **Passagers** (enregistrement, check-in, embarquement)
- **Pistes** (allocation, libération, suivi disponibilité)
- **Alertes** (notifications urgence, météo, technique)
- **Serveur réseau** (accepte clients, traite commandes)

Tous les modules communiquent via **données partagées thread-safe** (mutexes, sémaphores, variables de condition).

---

## 🏗️ Architecture du Système

```
mini_erp_airport/
├── include/
│   ├── shared_data.h     ← Types, structs, données globales partagées
│   └── protocol.h        ← Définition du protocole texte
├── server/
│   ├── main_server.c     ← Point d'entrée, initialisation, gestion signaux
│   ├── shared_data.c     ← Implémentation accès thread-safe aux données
│   ├── protocol.c        ← Parseur de commandes réseau (>20 commandes)
│   └── socket_server.c   ← Serveur TCP multi-clients (1 thread/client)
├── modules/
│   ├── vols.c            ← Thread 1 : Gestion des vols (simulation, progression)
│   ├── passagers.c       ← Thread 2 : Monitoring passagers, taux embarquement
│   ├── pistes.c          ← Thread 3 : Surveillance pistes (affichage état)
│   └── alertes.c         ← Thread 4 : Gestion alertes (condition variables)
├── client/
│   └── client.c          ← Client TCP interactif (recv + main en parallèle)
├── Makefile              ← Compilation gcc avec pthread
└── README.md             ← Ce fichier
```

---

## 🧵 Threads et Synchronisation

## 🧵 Threads et Synchronisation

| Thread | Rôle | Primitives de Sync | Fréquence |
|--------|------|-------------------|-----------|
| **Alertes** | Écoute nouvelles alertes, diffuse urgences | `pthread_cond`, `pthread_mutex` | À la demande (broadcast) |
| **Vols** | Simule progression (EMBARQUEMENT → EN_VOL → ATTERRI), alloue pistes | `pthread_cond_wait` (pistes libres) | Vérifie toutes les 5s |
| **Passagers** | Affiche taux embarquement par vol, suivi check-in | `pthread_mutex` (lecture) | Affiche toutes les 8s |
| **Pistes** | Surveillance et affichage état des 3 pistes | `pthread_mutex` (lecture) | Affiche toutes les 6s |
| **Serveur TCP** | Accepte clients, crée thread handler par client | `pthread_mutex` (compteur clients) | À chaque nouvelle connexion |
| **Handlers clients** | Traite commandes, envoie réponses | `pthread_detach` (libération autonome) | Par client |

### Primitives de Synchronisation Utilisées

✅ **Mutexes** (6 au total) :
- `mutex_vols`, `mutex_passagers`, `mutex_pistes`, `mutex_alertes` — protègent données métier
- `mutex_running` — flag arrêt global
- `mutex_counter` — compteur IDs clients

✅ **Variables de Condition** (2 au total) :
- `cond_piste_dispo` — réveille vols en attente piste libre
- `cond_nouvelle_alerte` — réveille thread alertes

✅ **Sémaphore** (1 au total) :
- `sem_checkin` — limite à `MAX_AGENTS` (5) agents simultanés au check-in

---

## 📡 Protocole Réseau Texte

Communication TCP en texte plain, 1 commande par ligne, réponses immédiates :

### Commandes Vols
```
LIST_VOLS                                          → Liste tous les vols
ADD_VOL TU101 Paris Tunisair 08:00 10:30 180      → Crée un vol
GET_VOL TU101                                      → Détail d'un vol
UPDATE_STATUT TU101 EN_VOL                        → Change le statut
```

### Commandes Passagers
```
ADD_PASSAGER BenAli Mohamed 12345678 TU101        → Ajoute un passager
CHECKIN 12345678 TU101                            → Enregistre bagages (sémaphore)
LIST_PASSAGERS TU101                              → Liste passagers d'un vol
```

### Commandes Pistes (Ressource Critique)
```
DEMANDER_PISTE TU101         → Réserve une piste libre (bloque si 0 dispo)
LIBERER_PISTE 1              → Libère la piste 1
LIST_PISTES                  → État des 3 pistes
```

### Commandes Alertes
```
ALERTE INFO "Message informatif"                  → Crée une alerte INFO
ALERTE URGENCE "Problème détecté!"                → Diffuse URGENCE (broadcast)
ALERTE METEO "Vent fort prévu"
ALERTE TECHNIQUE "Panne détectée"
LIST_ALERTES                                      → Historique alertes + timestamps
```

### Commandes Globales
```
HELP     → Liste des commandes
QUIT     → Déconnexion propre
```

---

## 🔄 Scénarios de Démonstration

### Scénario 1 — Multithread Monitoring
**Objectif** : Démontrer 5 threads actifs affichant en parallèle

1. Terminal 1 : `./serveur`  
   → Affiche : "[Main] 5 threads démarrés"

2. Attendre 5-10 secondes
   → Threads affichent état toutes les 5-8 secondes (vols, passagers, pistes)

**Résultat** : Affichage intercalé montrant exécution concurrente.

---

### Scénario 2 — Synchronisation Pistes (Resource Critical)
**Objectif** : Montrer l'allocation/libération de ressources avec attente

Terminal 2 (Client 1) :
```
DEMANDER_PISTE AF202     → ✓ Piste 1 attribuée
DEMANDER_PISTE AF303     → ✓ Piste 2 attribuée
DEMANDER_PISTE AF404     → ✓ Piste 3 attribuée
DEMANDER_PISTE AF505     → [BLOQUE] En attente d'une piste...
```

Terminal 3 (Client 2) :
```
LIST_PISTES
  Piste 1 — OCCUPEE — vol: AF202
  Piste 2 — OCCUPEE — vol: AF303
  Piste 3 — OCCUPEE — vol: AF404
```

Terminal 4 (Client 3) :
```
LIBERER_PISTE 1          → Piste 1 libérée
[Terminal 2 reprend]     → ✓ Piste 1 attribuée à AF505 (débloqué!)
```

**Concepts démontrés** :
- `pthread_cond_wait()` — bloque jusqu'à piste libre
- `pthread_cond_broadcast()` — réveille tous les vols en attente
- Mutex pour accès exclusif à la liste pistes

---

### Scénario 3 — Sémaphore Check-in
**Objectif** : Montrer limite d'agents simultanés (`MAX_AGENTS = 5`)

Terminal 2-7 (6 clients) lancent en parallèle :
```
CHECKIN 12345678 TU101   → Tous tentent check-in simultanément
```

**Résultat** :
- Clients 1-5 : ✓ Check-in effectué immédiatement (sém. P())
- Client 6 : [BLOQUE] En attente (sém. = 0)
- Après que Client 1 quitte : Client 6 passe (sém. V())

**Code impacté** : `sem_wait()` / `sem_post()` dans `checkin_passager()`

---

### Scénario 4 — Gestion des Signaux et Arrêt Propre
**Objectif** : Vérifier arrêt thread-safe du serveur

```bash
# Terminal 1 : Serveur actif
./serveur
[Main] 5 threads démarrés

# Terminal 2 : Client connecté
./client_erp
LIST_VOLS    → [interaction normale]

# Terminal 1 : Ctrl+C
[Main] Signal reçu — arrêt en cours...
[Thread Vols] Arrêt
[Thread Alertes] Arrêt
[Thread Pistes] Arrêt
[Thread Passagers] Arrêt
[Serveur] Arrêt du serveur TCP
[Main] Serveur arrêté proprement
```

**Mécanismes** :
- `signal(SIGINT, signal_handler)` — capture Ctrl+C
- `airport.running = 0` → tous les threads voient le flag
- `pthread_cond_broadcast()` — réveille threads bloqués
- `pthread_join()` → attend fin tous les threads avant exit

---

## 🐛 Bugs Corrigés

✅ **Deadlock dans vols.c** (Fixé)
- **Problème** : Thread vols tenait `mutex_vols` et appelait `update_statut_vol()` qui retentait de verrouiller le même mutex
- **Solution** : Accès direct au champ `v->statut` sans ré-acquisition du mutex

✅ **Buffer overflow en client.c** (Fixé)
- **Problème** : `strcat(input, "\n")` pouvait dépasser `BUFFER_SIZE`
- **Solution** : Remplacé par `strncat()` avec bounds check

✅ **Race condition sur flag `running`** (Fixé)
- **Problème** : Main thread et receive_thread accédaient `running` sans synchronisation
- **Solution** : Protégé par `pthread_mutex_t lock_state`

✅ **Partial sends en socket_server.c** (Fixé)
- **Problème** : `send()` pouvait envoyer moins de bytes que demandé, réponses tronquées
- **Solution** : Boucle de retry avec `send()` jusqu'à tous les bytes envoyés

✅ **Incorrect flight status après atterrissage** (Fixé)
- **Problème** : Vol restait EN_VOL après libération piste
- **Solution** : Status devient ATTERRI après libération piste

---

## 🔧 Compilation et Exécution

### Prérequis
- **Système** : Linux (WSL sur Windows)
- **Compilateur** : `gcc` avec support C99
- **Bibliothèques** : `pthread` (libpthread), `socket` (libc)
- **Outils** : `make`

### Compilation

```bash
cd mini_erp_airport
make clean    # Nettoie les anciens binaires
make          # Compile serveur ET client
```

**Sortie** :
```
gcc -Wall -Wextra -g -I./include -lpthread ...
Compilation OK  =>  ./serveur  |  ./client_erp [ip] [port]
```

### Exécution

**Terminal 1 — Démarrer le serveur** :
```bash
./serveur
╔══════════════════════════════════════╗
║     Mini ERP Aéroport - Serveur      ║
╚══════════════════════════════════════╝

[SharedData] Initialisation OK — 3 pistes, 5 agents max au check-in
[SharedData] Données de test chargées.
[Main] 5 threads démarrés (alertes, vols, passagers, pistes, serveur)
[Main] Appuyez sur Ctrl+C pour arrêter.
[Serveur] En écoute sur le port 8080...
```

**Terminaux 2, 3, N — Démarrer des clients** :
```bash
./client_erp                    # Connexion locale (127.0.0.1:8080)
./client_erp 192.168.1.100      # Connexion réseau spécifique
./client_erp 192.168.1.100 9000 # Connexion avec port custom
```

---

## 📊 Configuration (Constantes Principales)

| Constant | Valeur | Fichier |
|----------|--------|---------|
| `NB_PISTES` | 3 | `include/shared_data.h` |
| `MAX_AGENTS` (check-in) | 5 | `include/shared_data.h` |
| `MAX_VOLS` | 100 | `include/shared_data.h` |
| `MAX_PASSAGERS` | 500 | `include/shared_data.h` |
| `MAX_ALERTES` | 50 | `include/shared_data.h` |
| `PORT` TCP | 8080 | `include/shared_data.h` |
| `BUFFER_SIZE` | 1024 | `include/shared_data.h` |
| `BACKLOG` | 10 | `include/shared_data.h` |

Modifier ces valeurs pour adapter capacité, nombre pistes, limite clients, etc.

---

## 🎓 Concepts Pédagogiques Illustrés

| Concept | Implémentation | Fichier | Ligne(s) |
|---------|-----------------|---------|---------|
| **pthread_create()** | Lancement 5 threads métier | `main_server.c` | 56-60 |
| **pthread_join()** | Attente fin threads | `main_server.c` | 64-68 |
| **pthread_detach()** | Libération autonome threads clients | `socket_server.c` | 53 |
| **pthread_mutex_init/lock/unlock** | Protection données partagées | `shared_data.c` | 18-28, 100+ |
| **pthread_cond_init/wait/broadcast** | Signalisation entre threads | `shared_data.c`, `alertes.c` | 157-158, 187 |
| **sem_init/wait/post** | Sémaphore counting (max 5 agents) | `shared_data.c` | 29, 142, 147 |
| **accept()** multiples clients | Serveur TCP concurrent | `socket_server.c` | 128-145 |
| **signal() / SIGINT** | Gestion Ctrl+C propre | `main_server.c` | 30-37 |
| **inet_pton/inet_ntop** | Parsing/affichage adresses IP | `socket_server.c`, `client.c` | 46, 66 |
| **Race conditions** (fixes) | Mutex sur `running` flag | `client.c` | 11, 25-32 |
| **Partial sends** (fixes) | Boucle `send()` jusqu'à complet | `socket_server.c` | 24-31 |

---

## 📈 Exemple de Sortie Console

```
[SharedData] Initialisation OK — 3 pistes, 5 agents max au check-in
[SharedData] Données de test chargées.
[Thread Alertes] Démarré — en attente de nouvelles alertes
[Thread Vols] Démarré
[Thread Passagers] Démarré (sémaphore: 5 agents max)
[Thread Pistes] Démarré (3 pistes disponibles)
[Main] 5 threads démarrés (alertes, vols, passagers, pistes, serveur)
[Main] Appuyez sur Ctrl+C pour arrêter.
[Serveur] En écoute sur le port 8080...

[Thread Pistes] État — 3/3 pistes libres
  Piste 1 : LIBRE    (vol: ---)
  Piste 2 : LIBRE    (vol: ---)
  Piste 3 : LIBRE    (vol: ---)

[Thread Passagers] Vol TU101 — passagers: 2 | check-in: 1 | embarqués: 0
[Thread Passagers] Vol AF202 — passagers: 1 | check-in: 0 | embarqués: 0

[Serveur] Client #1 connecté depuis 127.0.0.1
[Client #1] → LIST_VOLS
[Client #1] → DEMANDER_PISTE TU101
[Pistes] Piste 1 attribuée au vol TU101 (restantes: 2)
[Thread Vols] Vol TU101 prêt pour le décollage
[Thread Vols] Vol TU101 passe en EN_VOL sur la piste 1
[Thread Vols] Vol TU101 a atterri
[Pistes] Piste 1 libérée (disponibles: 3)

[Main] Signal reçu — arrêt en cours...
[Thread Alertes] Arrêt
[Thread Vols] Arrêt
[Thread Passagers] Arrêt
[Thread Pistes] Arrêt
[Serveur] Arrêt du serveur TCP
[Main] Serveur arrêté proprement. Au revoir!
```

---

## 🔐 Garanties Thread-Safe

✅ **Accès aux données métier** — Tous protégés par mutex :
- Opérations CRUD vols/passagers/pistes/alertes
- Vérification et modification atomique (acquisition → lecture/écriture → libération)

✅ **Synchronisation inter-threads** — Variables de condition :
- Vols attendent piste libre via `pthread_cond_wait()`
- Libération piste signale via `pthread_cond_broadcast()`

✅ **Limite ressource critique** — Sémaphore :
- Max 5 agents simultanés au check-in
- `sem_wait()` bloque si limite atteinte

✅ **Arrêt gracieux** — Signal handling :
- Flag `airport.running` protégé par mutex
- `pthread_cond_broadcast()` réveille threads bloqués
- `pthread_join()` attend fin tous les threads

---

## 📝 Notes de Conception

### Pourquoi des threads séparés ?

| Thread | Raison |
|--------|--------|
| **Alertes** | Doit réagir instantanément aux urgences sans bloquer autres opérations |
| **Vols** | Simule progression naturelle (embarquement → décollage → atterrissage) |
| **Passagers** | Monitoring continu de taux, indépendant des opérations vols |
| **Pistes** | Affiche état toutes les 6s, ne doit pas bloquer allocations |
| **Serveur TCP** | Accepte clients en continu, handlers traitem commandes parallèlement |

### Choix de synchronisation

- **Mutexes** plutôt que `volatile` : Atomicité garantie, pas de busy-wait
- **Condition variables** plutôt que polling : Réveille efficace, pas de CPU waste
- **Sémaphore** pour check-in : Limite clean et scalable (vs. flag booléen)
- **SIGPIPE ignoré** : Client déconnecté ne tue pas le serveur

---

## ⚙️ Limitations Connues & Améliorations Possibles

**Limitations** :
- Pas de persistance (données réinitialisées à chaque redémarrage)
- Pas de logging dans fichier
- Limite fixe de clients (gérée de facto par OS)
- Pas de timeout socket (connexion zombie possible)
- Messages statut non cohérents en cas de crash client

**Améliorations possibles** :
```c
// Base de données SQLite pour persistance
// Logging rotatif (fichier jour/semaine)
// Timeout socket + keep-alive
// Protocole binaire (plus efficace que texte)
// Autorisation/authentification clients
// Métriques temps réel (latence, débit)
// État machine pour pistes (maintenance, indisponibilité)
```

---

## 👥 Auteur & Attribution

**Projet PSR — École/Université**
Programmation Système & Réseaux - Programmation Multi-threadée & Distributed

---

## 📄 Licence

Projet éducatif — Usage libre pour études/démonstration.
