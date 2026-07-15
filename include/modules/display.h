#pragma once

#include <Arduino.h>

#include "core/updatable.h"

class Arduino_DataBus;
class Arduino_GFX;

namespace modules {

class DisplayModule : public core::IUpdatable {
 public:
  void Setup() override;
  void Update(unsigned long now_ms) override;
  void DrawFace(const String& expression, uint8_t mouth_level, int8_t pupil_x, int8_t pupil_y, bool blink, bool is_recording = false, unsigned long now_ms = 0);

 private:
  void FillScreen(uint16_t color);
  void DrawFilledRect(int x, int y, int width, int height, uint16_t color);
  void DrawFilledCircle(int cx, int cy, int radius, uint16_t color);
  uint16_t BackgroundColorFor(const String& expression) const;

  Arduino_DataBus* bus_ = nullptr;
  Arduino_GFX* gfx_ = nullptr;
  bool initialized_ = false;
  String last_expression_;
  uint8_t last_mouth_level_ = 255;
  int8_t last_pupil_x_ = 127;
  int8_t last_pupil_y_ = 127;
  bool last_blink_ = false;
};

}  // namespace modules
