#pragma once

#include <Arduino.h>

namespace modules {

class SoundLibrary {
 public:
  void Setup();
  const String& Resolve(const String& sound_id) const;

 private:
  static constexpr size_t kMaxSounds = 16;
  String keys_[kMaxSounds];
  String assets_[kMaxSounds];
  size_t count_ = 0;
};

}  // namespace modules
