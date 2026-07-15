#pragma once

#include <Arduino.h>

#include "core/updatable.h"

namespace modules {

class MouthModule : public core::IUpdatable {
 public:
  void Setup() override;
  void Update(unsigned long now_ms) override;

  void StartSpeaking(const String& text);
  void StopSpeaking();
  bool IsSpeaking() const;
  uint8_t Level() const;

 private:
  bool speaking_ = false;
  uint8_t level_ = 0;
  unsigned long last_anim_ms_ = 0;
};

}  // namespace modules
