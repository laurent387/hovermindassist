#include "modules/face.h"

namespace modules {

FaceModule::FaceModule(DisplayModule* display, EmotionEngine* emotion, EyesModule* eyes, MouthModule* mouth, AudioModule* audio)
    : display_(display), emotion_(emotion), eyes_(eyes), mouth_(mouth), audio_(audio) {}

void FaceModule::Setup() {
  if (display_ != nullptr) display_->Setup();
  if (eyes_ != nullptr) eyes_->Setup();
  if (mouth_ != nullptr) mouth_->Setup();
}

void FaceModule::Update(unsigned long now_ms) {
  if (eyes_ != nullptr) eyes_->Update(now_ms);
  if (mouth_ != nullptr) mouth_->Update(now_ms);
  if (display_ != nullptr && emotion_ != nullptr && eyes_ != nullptr && mouth_ != nullptr) {
    bool is_listening = audio_ != nullptr && audio_->State() == core::AudioState::kListening;
    display_->DrawFace(
        emotion_->ExpressionName(),
        mouth_->Level(),
        eyes_->PupilX(),
        eyes_->PupilY(),
        eyes_->IsBlinking(),
        is_listening,
        now_ms);
  }
}

void FaceModule::SetAudioModule(AudioModule* audio) {
  audio_ = audio;
}

}  // namespace modules
