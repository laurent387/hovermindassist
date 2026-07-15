#pragma once

#include <Arduino.h>

namespace modules {

class PowerManager {
 public:
  void Setup();
  void Update();
  void EnterStandby();
};

}  // namespace modules
