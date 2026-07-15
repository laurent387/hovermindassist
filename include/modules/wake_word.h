#pragma once

#include <Arduino.h>

namespace modules {

class WakeWordModule {
 public:
  void Setup();
  void Update(unsigned long now_ms);
  void SetListening(bool enabled);
  void FeedMicLevels(uint16_t mic1_level, uint16_t mic2_level);
  bool Triggered();

 private:
  bool listening_enabled_ = false;
  uint16_t last_energy_ = 0;
  uint16_t last_peak_ = 0;
  unsigned long last_voice_ms_ = 0;
  unsigned long trigger_latch_until_ms_ = 0;
  bool triggered_ = false;
};

}  // namespace modules
