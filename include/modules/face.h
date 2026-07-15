#pragma once

#include "core/updatable.h"
#include "modules/audio.h"
#include "modules/display.h"
#include "modules/emotion_engine.h"
#include "modules/eyes.h"
#include "modules/mouth.h"

namespace modules {

class FaceModule : public core::IUpdatable {
 public:
  FaceModule(DisplayModule* display, EmotionEngine* emotion, EyesModule* eyes, MouthModule* mouth, AudioModule* audio = nullptr);

  void Setup() override;
  void Update(unsigned long now_ms) override;
  void SetAudioModule(AudioModule* audio);

 private:
  DisplayModule* display_ = nullptr;
  EmotionEngine* emotion_ = nullptr;
  EyesModule* eyes_ = nullptr;
  MouthModule* mouth_ = nullptr;
  AudioModule* audio_ = nullptr;
};

}  // namespace modules
