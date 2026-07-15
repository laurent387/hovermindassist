#pragma once

#include <Arduino.h>

namespace modules {

class RgbModule {
 public:
  void Setup();
  void SetColor(uint8_t r, uint8_t g, uint8_t b);

 private:
  uint8_t r_ = 0;
  uint8_t g_ = 0;
  uint8_t b_ = 0;
};

}  // namespace modules
