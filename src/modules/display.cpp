#include "modules/display.h"

#include <algorithm>
#include <cmath>

#include <Arduino_GFX_Library.h>

#include "config.h"

namespace {

constexpr uint16_t Rgb565(uint8_t red, uint8_t green, uint8_t blue) {
  return static_cast<uint16_t>(((red & 0xF8) << 8) | ((green & 0xFC) << 3) | (blue >> 3));
}

constexpr uint16_t kBlack = Rgb565(0, 0, 0);
constexpr uint16_t kWhite = Rgb565(255, 255, 255);
constexpr uint16_t kYellow = Rgb565(255, 220, 0);
constexpr uint16_t kBlue = Rgb565(65, 145, 255);
constexpr uint16_t kRed = Rgb565(220, 60, 60);
constexpr uint16_t kPurple = Rgb565(138, 92, 246);
constexpr uint16_t kGreen = Rgb565(74, 188, 110);
constexpr uint16_t kGray = Rgb565(150, 150, 150);

}  // namespace

namespace modules {

void DisplayModule::Setup() {
  if (initialized_) {
    return;
  }

  // GC9A01 wiring on the Toy-AI-Core-C3-1.28 board:
  //   SCLK = GPIO 0, MOSI = GPIO 21, CS = GPIO 20, DC = GPIO 1, no RST/BL.
  bus_ = new Arduino_ESP32SPI(cfg::Pins::kDisplayDc,
                              cfg::Pins::kDisplayCs,
                              cfg::Pins::kDisplaySclk,
                              cfg::Pins::kDisplayMosi,
                              GFX_NOT_DEFINED,
                              FSPI);
  gfx_ = new Arduino_GC9A01(bus_, GFX_NOT_DEFINED, 0, true /* IPS */);

  if (!gfx_->begin(40000000)) {
    return;
  }

  gfx_->fillScreen(kBlack);
  initialized_ = true;
  DrawFace("neutral", 0, 0, 0, false);
}

void DisplayModule::Update(unsigned long /*now_ms*/) {}

void DisplayModule::DrawFace(const String& expression, uint8_t mouth_level, int8_t pupil_x, int8_t pupil_y, bool blink, bool is_recording, unsigned long now_ms) {
  if (!initialized_) return;
  if (expression == last_expression_ && mouth_level == last_mouth_level_ && pupil_x == last_pupil_x_ && pupil_y == last_pupil_y_ && blink == last_blink_) {
    return;
  }
  last_expression_ = expression;
  last_mouth_level_ = mouth_level;
  last_pupil_x_ = pupil_x;
  last_pupil_y_ = pupil_y;
  last_blink_ = blink;

  FillScreen(BackgroundColorFor(expression));
  DrawFilledCircle(cfg::Display::kWidth / 2, cfg::Display::kHeight / 2, 110, kBlack);

  const int left_eye_x = 78;
  const int right_eye_x = 162;
  const int eye_y = 88;
  const int eye_radius = 26;

  if (blink) {
    DrawFilledRect(left_eye_x - 24, eye_y - 2, 48, 4, kWhite);
    DrawFilledRect(right_eye_x - 24, eye_y - 2, 48, 4, kWhite);
  } else {
    DrawFilledCircle(left_eye_x, eye_y, eye_radius, kWhite);
    DrawFilledCircle(right_eye_x, eye_y, eye_radius, kWhite);
    int pupil_dx = std::max(-8, std::min(8, static_cast<int>(pupil_x) / 3));
    int pupil_dy = std::max(-8, std::min(8, static_cast<int>(pupil_y) / 3));
    DrawFilledCircle(left_eye_x + pupil_dx, eye_y + pupil_dy, 9, kBlack);
    DrawFilledCircle(right_eye_x + pupil_dx, eye_y + pupil_dy, 9, kBlack);
  }

  const int mouth_width = 40 + (mouth_level / 4);
  const int mouth_height = 8 + (mouth_level / 10);
  const int mouth_y = expression == "sad" ? 162 : 170;
  DrawFilledRect((cfg::Display::kWidth - mouth_width) / 2, mouth_y, mouth_width, mouth_height, expression == "angry" ? kRed : kWhite);

  uint16_t badge = kGreen;
  if (expression == "happy") badge = kYellow;
  else if (expression == "thinking") badge = kPurple;
  else if (expression == "listening") badge = kBlue;
  else if (expression == "low_battery" || expression == "error") badge = kRed;
  DrawFilledCircle(48, 46, 10, badge);

  // Draw recording indicator (microphone icon) when listening
  if (is_recording) {
    const bool blink_phase = (now_ms / 300) % 2;  // Blink every 300ms
    if (blink_phase) {
      // Draw microphone icon (pulsing red dot + simple mic symbol)
      DrawFilledCircle(192, 46, 10, kRed);
      DrawFilledRect(188, 52, 8, 8, kRed);  // Mic stem
    }
  }
}

void DisplayModule::FillScreen(uint16_t color) {
  if (gfx_ != nullptr) gfx_->fillScreen(color);
}

void DisplayModule::DrawFilledRect(int x, int y, int width, int height, uint16_t color) {
  if (gfx_ == nullptr || width <= 0 || height <= 0) return;
  gfx_->fillRect(x, y, width, height, color);
}

void DisplayModule::DrawFilledCircle(int cx, int cy, int radius, uint16_t color) {
  if (gfx_ == nullptr || radius <= 0) return;
  gfx_->fillCircle(cx, cy, radius, color);
}

uint16_t DisplayModule::BackgroundColorFor(const String& expression) const {
  if (expression == "happy") return Rgb565(255, 183, 77);
  if (expression == "sad") return Rgb565(84, 110, 122);
  if (expression == "angry") return Rgb565(183, 28, 28);
  if (expression == "thinking") return Rgb565(49, 27, 146);
  if (expression == "listening") return Rgb565(13, 71, 161);
  if (expression == "low_battery") return Rgb565(120, 20, 20);
  if (expression == "error") return Rgb565(96, 0, 0);
  if (expression == "sleep") return Rgb565(18, 18, 28);
  return kGray;
}

}  // namespace modules
