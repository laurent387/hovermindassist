#pragma once

#include <Arduino.h>

namespace modules {

class Configuration {
 public:
  void Setup();
  const String& DeviceName() const;

 private:
  String device_name_ = "toy-ai-core-head";
};

}  // namespace modules
