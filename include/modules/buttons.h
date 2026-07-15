#pragma once

#include <Arduino.h>

namespace modules {

class ButtonsModule {
 public:
  void Setup();
  void Update();
  bool WakePressed();

 private:
  bool wake_pressed_edge_ = false;
  int last_wake_state_ = HIGH;
};

}  // namespace modules
