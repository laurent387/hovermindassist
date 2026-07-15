# Toy-AI-Core ESP32-C3 Head Firmware

Firmware PlatformIO modulaire pour la tete intelligente du HoverBot.

## Objectifs

- Interaction homme-machine sur carte ESP32-C3 1.28".
- Aucun pilotage moteur sur cette carte.
- Communication bidirectionnelle JSON avec le robot.
- Strategie de transport par priorite: WebSocket, puis MQTT, puis UART.
- Fonctionnement degrade si IA distante indisponible.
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

- Le Raspberry Pi reste l orchestrateur IA, vision et logique de decision.
- L ESP32-S3 reste le controleur capteurs/actuateurs robot.
- Cette carte est une tete intelligente, non decisionnelle pour la navigation.

## Mode USB vers robot (192.168.1.4)

Si la carte est branchee en USB sur l hote robot (192.168.1.4), le fallback UART
utilise le port serie USB (CDC) automatiquement (`kUseUsbSerialFallback=true`).

La priorite reste:

1. WebSocket
2. MQTT
3. UART (USB CDC)

Ce mode permet de conserver un canal de commande/telemetrie JSON meme si reseau
ou IA distante sont indisponibles.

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
