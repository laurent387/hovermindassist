#include "modules/configuration.h"

namespace modules {

void Configuration::Setup() {
  // Placeholder for Preferences/NVS loading.
  // Keeping module boundary allows runtime config without changing core logic.
}

const String& Configuration::DeviceName() const { return device_name_; }

}  // namespace modules
