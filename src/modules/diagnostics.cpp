#include "modules/diagnostics.h"

namespace modules {

void Diagnostics::Setup() {
  Serial.begin(115200);
  delay(50);
  Serial.println("[diag] ready");
}

void Diagnostics::Info(const String& msg) { Serial.println("[info] " + msg); }

void Diagnostics::Warn(const String& msg) { Serial.println("[warn] " + msg); }

void Diagnostics::Error(const String& msg) { Serial.println("[error] " + msg); }

}  // namespace modules
