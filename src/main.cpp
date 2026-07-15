#include <Arduino.h>

#include "config.h"
#include "modules/app_controller.h"

modules::AppController g_app;

void setup() {
  delay(200);
  g_app.Setup();
}

void loop() {
  static unsigned long last_tick = 0;
  const unsigned long now = millis();
  if (now - last_tick >= cfg::Timing::kMainLoopMs) {
    last_tick = now;
    g_app.Update(now);
  }
}
