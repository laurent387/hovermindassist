#include "modules/ota_manager.h"

namespace modules {

void OtaManager::Setup() {
  // OTA updates are handled via the WiFi/backend API
  // For initial deployment, flash via serial or SSH+PlatformIO from the robot
}

void OtaManager::Update() {
  // Poll for OTA updates (currently no-op)
}

}  // namespace modules
