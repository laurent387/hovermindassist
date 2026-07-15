#pragma once

#include <Arduino.h>

namespace modules {

class Diagnostics {
 public:
  void Setup();
  void Info(const String& msg);
  void Warn(const String& msg);
  void Error(const String& msg);
};

}  // namespace modules
