#include "modules/rgb.h"

#include "config.h"

namespace modules {

void RgbModule::Setup() {
  pinMode(cfg::Pins::kRgbData, OUTPUT);
  digitalWrite(cfg::Pins::kRgbData, LOW);
}

void RgbModule::SetColor(uint8_t r, uint8_t g, uint8_t b) {
  r_ = r;
  g_ = g;
  b_ = b;
  // TODO: Replace with actual RGB LED driver for this board.
  digitalWrite(cfg::Pins::kRgbData, (r_ || g_ || b_) ? HIGH : LOW);
}

}  // namespace modules
