#pragma once

#include <Arduino.h>

#include <driver/i2c.h>

#include "core/types.h"

namespace modules {

class AudioModule {
 public:
  void Setup();
  void Update(unsigned long now_ms);
  void PlayTts(const String& text);
  void PlaySystemSound(const String& sound_id);
  void BeginPcmStream();
  bool PlayPcmChunk(const String& base64_pcm);
  void EndPcmStream();
  void StartListening();
  void StopListening();
  core::AudioState State() const;
  bool ConsumeSpeechFinished();
  bool ListeningEnabled() const;

  // Niveau micro instantané (moyenne des amplitudes absolues du dernier
  // buffer I2S RX). Non bloquant ; 0 si aucun échantillon disponible.
  // Alimente le VAD du wake word.
  uint16_t ReadMicLevel();

  // Lit jusqu'à max_samples échantillons PCM 16-bit mono du micro (I2S RX),
  // strictement non bloquant. Renvoie le nombre d'échantillons réellement
  // copiés dans out (0 si rien de disponible, ou pendant la lecture audio
  // pour éviter l'écho du haut-parleur). Utilisé par l'uplink micro -> STT.
  size_t ReadMicPcm(int16_t* out, size_t max_samples);

 private:
    bool EnsureOutputReady();
    bool InitI2c();
    bool InitI2s();
    bool InitCodec();
    bool WriteCodecReg(uint8_t reg, uint8_t value) const;
    bool PlayTone(float frequency_hz, uint32_t duration_ms, float amplitude = 0.18f);
  uint32_t EstimateSpeechDurationMs(const String& text) const;

  core::AudioState state_ = core::AudioState::kIdle;
  bool listening_enabled_ = false;
  bool speech_finished_ = false;
  bool pcm_streaming_ = false;
  unsigned long speech_ends_at_ms_ = 0;
    bool i2c_ready_ = false;
    bool i2s_ready_ = false;
    bool codec_ready_ = false;
    uint8_t codec_addr_ = 0x30;
};

}  // namespace modules
