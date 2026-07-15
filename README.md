# Toy-AI-Core ESP32-C3 Head Firmware

Firmware PlatformIO modulaire pour la tete intelligente du HoverBot.

## Objectifs

- Interaction homme-machine sur carte ESP32-C3 1.28".
- Aucun pilotage moteur sur cette carte.
- Communication bidirectionnelle JSON avec un hote backend.
- Strategie de transport par priorite: WebSocket, puis UART (le firmware
  n'implemente pas de client MQTT lui-meme ; seul le bridge cote hote en a un
  en repli — voir `hoverbot_bringup`/`head_usb_bridge.py` dans le depot
  `hovermind`).
- Meme firmware pour n'importe quel hote backend (HoverBot, PiCar, poste de
  dev...) : l'adresse se configure dans `include/secrets.h`, pas dans le
  code versionne — voir « Hote backend configurable » plus bas.
- Fonctionnement degrade si le backend est indisponible ou ne repond plus :
  voir « Comportement autonome (backend silencieux) ».
- Architecture extensible pour futures evolutions (bras, PTZ, IA embarquee).

## Structure

- include/config.h: broches, timing, reseau, audio, protocoles.
- include/modules: interfaces et modules metier.
- include/protocol: serialisation JSON et types de messages.
- src/modules: implementation modulaire.
- src/main.cpp: orchestration globale.

## Build

1. Installer PlatformIO dans VS Code.
2. Ouvrir ce dossier: hoverbot/firmware/toy_ai_core_head.
3. Build: `pio run`.
4. Flash: `pio run -t upload`.
5. Monitor: `pio device monitor`.

## Messages JSON (exemples)

{
  "type": "emotion",
  "value": "happy"
}

{
  "type": "speak",
  "text": "Bonjour Laurent."
}

{
  "type": "listen"
}

{
  "type": "wake"
}

## Notes integration

- L hote backend (HoverBot, PiCar, ou toute autre machine qui fait tourner
  le service `/ws/head`) reste l orchestrateur IA, vision et logique de
  decision.
- L ESP32-S3 reste le controleur capteurs/actuateurs robot (cote mobilite).
- Cette carte est une tete intelligente, non decisionnelle pour la navigation.

## Hote backend configurable

`cfg::Network::kWsHost` (utilise pour la connexion WebSocket) vient de
`secrets::kBackendHost`, defini dans `include/secrets.h` (gitignore, jamais
committe) — copier `include/secrets.h.example` et y mettre l IP ou le nom
mDNS de la machine cible :

```cpp
constexpr const char* kBackendHost = "192.168.1.4";   // HoverBot
// ou constexpr const char* kBackendHost = "picar.local";  // PiCar
```

Un seul champ a changer par deploiement ; le reste du firmware (protocole,
modules, GPIO) ne bouge pas. C est ce qui permet au meme binaire de tourner
sur HoverBot, sur PiCar, ou sur n importe quelle autre machine hote.

## Mode USB (fallback UART)

Si la carte est branchee en USB sur l hote backend, le fallback UART
utilise le port serie USB (CDC) automatiquement (`kUseUsbSerialFallback=true`).

La priorite reste:

1. WebSocket (WiFi, vers `kBackendHost`)
2. UART (USB CDC)

Ce mode permet de conserver un canal de commande/telemetrie JSON meme si le
WiFi est indisponible — mais voir la section suivante : un cable branche
n indique pas a lui seul qu un backend ecoute vraiment de l autre cote.

## Comportement autonome (backend silencieux)

`CommunicationManager::ActiveTransport()` ne verifie que le lien physique
(WebSocket connecte ou cable USB present) — pas qu un processus backend
reponde reellement dessus. Un backend plante ou deconnecte laissait donc la
tete en `listening` indefiniment, sans aucun retour perceptible pour la
personne qui la sollicite.

Depuis 2026-07-15, `AppController` retient l instant du dernier message
vraiment recu du backend (`last_backend_seen_ms_`). Si plus de
`cfg::Timing::kBackendSilenceMs` (8 s par defaut) s est ecoule sans message
au moment d une sollicitation (bouton Wake ou mot de reveil) :

- l expression passe a `autonomous` (deja enregistree, jusque-la jamais
  declenchee automatiquement) ;
- le son `disconnect` (`/sounds/disconnect.wav`, deja dans `SoundLibrary`)
  est joue immediatement, au lieu du silence.

La tete continue d envoyer le `{"type":"wake"}` normalement (au cas ou un
backend serait bien la mais silencieux depuis un moment), mais l utilisateur
a desormais un retour immediat quand personne ne repond.

## Audio et emotion

- Le bouton Wake active l ecoute.
- Le module Wake Word expose un VAD injectable par niveaux micro.
- Le module Audio estime la duree du TTS et relance automatiquement l ecoute apres la parole.
- Le moteur d emotion priorise: batterie faible, erreur critique, etat robot, puis connectivite, puis audio.
- Les nouveaux etats sont extensibles via `AnimationsRegistry` sans toucher au coeur.

## Test rapide

Tu peux verifier le lien complet backend -> bridge -> tete avec:

```bash
/home/laurent/Bureau/tristan/hoverbot/scripts/test_head_self_test.sh
```

Le test envoie `{"type":"self_test"}` sur `ws://127.0.0.1:8000/ws/head` et attend
un `self_test_result` JSON avec les checks de protocole, etat systeme, audio et transport.
Pour qu il reussisse, le backend, le bridge USB et la tete doivent etre en marche.
