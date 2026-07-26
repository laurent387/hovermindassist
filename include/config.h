#pragma once

#include <Arduino.h>

// Secrets (WiFi, token) : copier include/secrets.h.example vers
// include/secrets.h et le remplir. secrets.h est gitignoré.
#include "secrets.h"

namespace cfg {

struct Pins {
  // Spotpear vendor firmware for Toy-AI-Core-C3-1.28 uses a GC9A01 SPI panel.
  // These values are taken from the board definition shipped in xiaozhi-esp32-2.0.3.
  static constexpr uint8_t kWakeButton = 9;
  static constexpr uint8_t kRgbData = 2;
  static constexpr uint8_t kAudioI2cSda = 3;
  static constexpr uint8_t kAudioI2cScl = 4;
  static constexpr uint8_t kSpeakerPa = 11;
  static constexpr uint8_t kSpeakerMclk = 10;
  static constexpr uint8_t kSpeakerBclk = 8;
  static constexpr uint8_t kSpeakerLrclk = 6;
  static constexpr uint8_t kSpeakerData = 5;
  static constexpr uint8_t kMic1Data = 7;
  // ⚠️ kMic2Data partage GPIO10 avec kSpeakerMclk : mic2 inutilisable en
  // même temps que la sortie audio. Seul kMic1Data est câblé sur l'I2S RX.
  static constexpr uint8_t kMic2Data = 10;
  static constexpr uint8_t kDisplayMosi = 21;
  static constexpr uint8_t kDisplaySclk = 0;
  static constexpr uint8_t kDisplayCs = 20;
  static constexpr uint8_t kDisplayDc = 1;
  static constexpr uint8_t kDisplayRst = 255;
  static constexpr uint8_t kDisplayBl = 255;
  // ⚠️ kUartRx/kUartTx partagent GPIO21/GPIO20 avec kDisplayMosi/kDisplayCs.
  // OK tant que le lien série passe par l'USB natif (Serial CDC), mais un
  // UART matériel sur ces broches entrerait en conflit avec l'écran.
  static constexpr uint8_t kUartRx = 21;
  static constexpr uint8_t kUartTx = 20;
};

struct Timing {
  static constexpr uint32_t kMainLoopMs = 20;
  static constexpr uint32_t kNaturalBlinkMinMs = 1800;
  static constexpr uint32_t kNaturalBlinkMaxMs = 4200;
  static constexpr uint32_t kStatusPublishMs = 1000;
  static constexpr uint32_t kTransportRetryMs = 3000;
  static constexpr uint32_t kDiagnosticsPublishMs = 5000;
  static constexpr uint32_t kSpeechMinMs = 700;
  static constexpr uint32_t kSpeechMaxMs = 6000;
  static constexpr uint32_t kSpeechMsPerChar = 55;
  static constexpr uint32_t kWakeVadWindowMs = 280;
  static constexpr uint16_t kWakeVadThreshold = 900;
  // Au-dela de ce delai sans le moindre message recu du backend (WS ou UART),
  // on considere qu'il n'y a personne a l'autre bout du fil, meme si le
  // transport lui-meme (cable USB, WiFi associe) est toujours "actif".
  // Voir AppController::Update : ActiveTransport() ne verifie que le lien,
  // pas la presence d'un backend qui parle vraiment.
  static constexpr uint32_t kBackendSilenceMs = 8000;
};

struct Display {
  static constexpr uint16_t kWidth = 240;
  static constexpr uint16_t kHeight = 240;
  static constexpr uint8_t kFps = 30;
};

struct Audio {
  static constexpr uint32_t kSampleRate = 16000;
  static constexpr uint16_t kFrameMs = 20;
  static constexpr uint8_t kOutputVolume = 70;
  // Uplink micro -> backend pour le STT (push-to-talk : demarre sur bouton
  // Wake). Un "enonce" = mic_start, puis des mic_chunk (PCM 16-bit mono
  // base64), puis mic_end. Voir AppController::StreamMicUplink.
  static constexpr uint16_t kMicUplinkChunkSamples = 512;  // ~32 ms @16kHz
  static constexpr uint16_t kMicUplinkVadThreshold = 500;  // sous le bruit -> la fenetre tourne jusqu au max (push-to-talk a duree fixe, robuste au SNR faible)
  static constexpr uint32_t kMicUplinkSilenceMs = 1500;    // fin d'enonce apres ce silence (tolerant : pause apres l'appui)
  static constexpr uint32_t kMicUplinkMaxMs = 3500;      // fenetre push-to-talk ~3,5 s
  // Gain numerique applique au PCM micro desentrelace (en plus du PGA analogique
  // de l'ES8311). Reglable sans retoucher au codec.
  static constexpr uint8_t kMicDigitalGain = 1;
};

struct Network {
  static constexpr const char* kWifiSsid = secrets::kWifiSsid;
  static constexpr const char* kWifiPassword = secrets::kWifiPassword;
  static constexpr const char* kControlToken = secrets::kControlToken;
  static constexpr const char* kOtaPassword = secrets::kOtaPassword;  // MAJ WiFi (ArduinoOTA)
  // Hote du backend (IP ou nom mDNS, ex "192.168.1.4" ou "picar.local") :
  // defini dans secrets.h, pas ici, pour qu'un meme firmware compile
  // fonctionne tel quel sur HoverBot, sur PiCar, ou sur toute autre machine
  // hote sans modifier ce fichier versionne. Voir secrets.h.example.
  static constexpr const char* kWsHost = secrets::kBackendHost;
  static constexpr uint16_t kWsPort = 8000;
  static constexpr const char* kWsPath = "/ws/head";
  static constexpr const char* kMqttHost = secrets::kBackendHost;
  static constexpr uint16_t kMqttPort = 1883;
  static constexpr const char* kMqttTopicRx = "hoverbot/head/rx";
  static constexpr const char* kMqttTopicTx = "hoverbot/head/tx";
  static constexpr uint32_t kBaudRate = 921600;
  static constexpr bool kUseUsbSerialFallback = true;
};

struct Protocol {
  static constexpr uint16_t kJsonCapacity = 1024;
  static constexpr const char* kDeviceId = "toy-ai-core-head";
  static constexpr const char* kFirmwareVersion = "0.1.0";
};

}  // namespace cfg
