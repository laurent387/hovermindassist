#include "modules/sound_library.h"

namespace modules {

void SoundLibrary::Setup() {
  count_ = 0;

  keys_[count_] = "startup";
  assets_[count_++] = "/sounds/startup.wav";

  keys_[count_] = "shutdown";
  assets_[count_++] = "/sounds/shutdown.wav";

  keys_[count_] = "error";
  assets_[count_++] = "/sounds/error.wav";

  keys_[count_] = "validation";
  assets_[count_++] = "/sounds/validation.wav";

  keys_[count_] = "recharge";
  assets_[count_++] = "/sounds/recharge.wav";

  keys_[count_] = "obstacle";
  assets_[count_++] = "/sounds/obstacle.wav";

  keys_[count_] = "new_mission";
  assets_[count_++] = "/sounds/new_mission.wav";

  keys_[count_] = "connect";
  assets_[count_++] = "/sounds/connect.wav";

  keys_[count_] = "disconnect";
  assets_[count_++] = "/sounds/disconnect.wav";
}

const String& SoundLibrary::Resolve(const String& sound_id) const {
  for (size_t i = 0; i < count_; ++i) {
    if (keys_[i] == sound_id) {
      return assets_[i];
    }
  }
  static const String kUnknown = "";
  return kUnknown;
}

}  // namespace modules
