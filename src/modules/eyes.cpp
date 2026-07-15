#include "modules/eyes.h"

#include "config.h"

namespace modules {

void EyesModule::Setup() {
  next_blink_ms_ = millis() + cfg::Timing::kNaturalBlinkMinMs;
}

void EyesModule::Update(unsigned long now_ms) {
  if (now_ms >= next_blink_ms_) {
    blinking_ = !blinking_;
    if (blinking_) {
      next_blink_ms_ = now_ms + 120;
    } else {
      const uint32_t span = cfg::Timing::kNaturalBlinkMaxMs - cfg::Timing::kNaturalBlinkMinMs;
      next_blink_ms_ = now_ms + cfg::Timing::kNaturalBlinkMinMs + (random(span));
    }
  }
}

void EyesModule::SetExpression(core::Expression expression) { expression_ = expression; }

void EyesModule::Look(core::PupilDirection direction) { direction_ = direction; }

bool EyesModule::IsBlinking() const { return blinking_; }

int8_t EyesModule::PupilX() const {
  if (direction_ == core::PupilDirection::kLeft) return -1;
  if (direction_ == core::PupilDirection::kRight) return 1;
  return 0;
}

int8_t EyesModule::PupilY() const {
  if (direction_ == core::PupilDirection::kUp) return -1;
  if (direction_ == core::PupilDirection::kDown) return 1;
  return 0;
}

}  // namespace modules
