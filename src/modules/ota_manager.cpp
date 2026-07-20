#include "modules/ota_manager.h"

#include <ArduinoOTA.h>
#include <WiFi.h>

#include "config.h"

namespace modules {

namespace {
bool g_ota_started = false;
}

void OtaManager::Setup() {
  // Rien ici : ArduinoOTA.begin() exige un WiFi deja connecte, or Setup() est
  // appele au demarrage avant l'association. On demarre donc l'OTA de facon
  // paresseuse dans Update(), une fois le WiFi monte.
}

void OtaManager::Update() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }
  if (!g_ota_started) {
    // Mise a jour du firmware par WiFi (espota), protegee par mot de passe.
    // Une fois en place, plus besoin de rebrancher l'USB pour flasher la tete
    // -> aucun risque de re-griller la carte par boucle de masse.
    ArduinoOTA.setHostname("hovermind-c3");
    ArduinoOTA.setPassword(cfg::Network::kOtaPassword);
    ArduinoOTA.begin();
    g_ota_started = true;
  }
  ArduinoOTA.handle();
}

}  // namespace modules
