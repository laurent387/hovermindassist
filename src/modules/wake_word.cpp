#include "modules/wake_word.h"

#include "config.h"

namespace modules {

void WakeWordModule::Setup() {
  triggered_ = false;
  listening_enabled_ = false;
  last_energy_ = 0;
  last_peak_ = 0;
  last_voice_ms_ = 0;
  trigger_latch_until_ms_ = 0;
}

void WakeWordModule::Update(unsigned long now_ms) {
  if (triggered_ && now_ms > trigger_latch_until_ms_) {
    triggered_ = false;
  }
}

void WakeWordModule::SetListening(bool enabled) { listening_enabled_ = enabled; }

void WakeWordModule::FeedMicLevels(uint16_t mic1_level, uint16_t mic2_level) {
  const uint16_t energy = static_cast<uint16_t>((static_cast<uint32_t>(mic1_level) + mic2_level) / 2U);
  last_energy_ = energy;
  if (energy > last_peak_) {
    last_peak_ = energy;
  }

  if (!listening_enabled_) {
    return;
  }

  const unsigned long now_ms = millis();
  if (energy >= cfg::Timing::kWakeVadThreshold) {
    last_voice_ms_ = now_ms;
  }

  const bool sustained = (now_ms - last_voice_ms_) <= cfg::Timing::kWakeVadWindowMs;
  if (sustained && energy >= cfg::Timing::kWakeVadThreshold) {
    triggered_ = true;
    trigger_latch_until_ms_ = now_ms + 750;
  }
}

bool WakeWordModule::Triggered() {
  const bool value = triggered_;
  triggered_ = false;
  return value;
}

}  // namespace modules
