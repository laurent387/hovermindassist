#include "modules/buttons.h"

#include "config.h"

namespace modules {

void ButtonsModule::Setup() {
  pinMode(cfg::Pins::kWakeButton, INPUT_PULLUP);
  last_wake_state_ = digitalRead(cfg::Pins::kWakeButton);
}

void ButtonsModule::Update() {
  const int current = digitalRead(cfg::Pins::kWakeButton);
  wake_pressed_edge_ = (last_wake_state_ == HIGH && current == LOW);
  last_wake_state_ = current;
}

bool ButtonsModule::WakePressed() {
  const bool value = wake_pressed_edge_;
  wake_pressed_edge_ = false;
  return value;
}

}  // namespace modules
