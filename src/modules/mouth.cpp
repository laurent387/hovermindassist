#include "modules/mouth.h"

namespace modules {

void MouthModule::Setup() {
  speaking_ = false;
  level_ = 0;
  last_anim_ms_ = millis();
}

void MouthModule::Update(unsigned long now_ms) {
  if (!speaking_) {
    level_ = 0;
    return;
  }

  if (now_ms - last_anim_ms_ >= 80) {
    last_anim_ms_ = now_ms;
    level_ = static_cast<uint8_t>(random(20, 90));
  }
}

void MouthModule::StartSpeaking(const String& text) {
  (void)text;
  speaking_ = true;
}

void MouthModule::StopSpeaking() {
  speaking_ = false;
  level_ = 0;
}

bool MouthModule::IsSpeaking() const { return speaking_; }

uint8_t MouthModule::Level() const { return level_; }

}  // namespace modules
