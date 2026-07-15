# Architecture Toy-AI-Core Head

## Roles

- ESP32-C3 Toy-AI-Core: interface homme-machine (visage, audio, wake, feedback).
- Raspberry Pi 4B: vision, fusion de donnees, orchestration IA, Home Assistant.
- ESP32-S3: controle capteurs et actionneurs robot, surete et autonomie.

## Priorite transports

1. WebSocket
2. MQTT
3. UART

Les modules sont decouples et la communication est en JSON.

## Modules

- Display
- Eyes
- Face
- Mouth
- Emotion Engine
- Audio
- Sound Library
- Wake Word
- Communication
- JSON Protocol
- System Status
- OTA
- Configuration
- Diagnostics
- Animations
- Power Manager
- RGB
- Buttons

## Evolution

L API interne est orientee registre (animations, expressions, commandes).
Pour ajouter une expression:

1. Ajouter la valeur dans core/types.h.
2. L enregistrer dans modules/app_controller.cpp via AnimationsRegistry.
3. Ajouter le rendu dans DisplayModule si necessaire.

Pour ajouter une commande JSON:

1. Etendre protocol/messages.h.
2. Parser dans protocol/json_protocol.cpp.
3. Gerer le case dans AppController::HandleIncoming.

## Robustesse degradee

- Si IA distante indisponible, la tete reste operationnelle pour:
  - feedback visuel
  - sons systeme
  - wake/listen
  - telemetry et diagnostics
- Le transport UART reste le dernier fallback.
