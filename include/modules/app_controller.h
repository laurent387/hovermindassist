#pragma once

#include "modules/animations.h"
#include "modules/audio.h"
#include "modules/buttons.h"
#include "modules/communication.h"
#include "modules/configuration.h"
#include "modules/diagnostics.h"
#include "modules/display.h"
#include "modules/emotion_engine.h"
#include "modules/face.h"
#include "modules/mouth.h"
#include "modules/ota_manager.h"
#include "modules/power_manager.h"
#include "modules/rgb.h"
#include "modules/sound_library.h"
#include "modules/system_status.h"
#include "modules/wake_word.h"
#include "protocol/json_protocol.h"

namespace modules {

class AppController {
 public:
  AppController();
  void Setup();
  void Update(unsigned long now_ms);

 private:
  void HandleIncoming(const String& json);
  void PublishStatus(unsigned long now_ms);
  void RunSelfTest();

  // Uplink micro -> backend (STT). Push-to-talk : StartMicUplink() sur bouton
  // Wake, StreamMicUplink() envoie les mic_chunk à chaque boucle, StopMicUplink()
  // clôt l'énoncé (silence VAD ou durée max, ou début de lecture d'une réponse).
  void StartMicUplink(unsigned long now_ms);
  void StreamMicUplink(unsigned long now_ms);
  void StopMicUplink();

  // Taille du buffer d'accumulation d'un chunk mic (échantillons 16-bit mono).
  // Gardée en dur ici pour ne pas coupler ce header à config.h ; un static_assert
  // dans le .cpp vérifie l'alignement avec cfg::Audio::kMicUplinkChunkSamples.
  static constexpr size_t kMicUplinkBufSamples = 512;

  Diagnostics diagnostics_;
  Configuration configuration_;
  DisplayModule display_;
  EyesModule eyes_;
  MouthModule mouth_;
  EmotionEngine emotion_;
  FaceModule face_;
  AnimationsRegistry animations_;
  AudioModule audio_;
  ButtonsModule buttons_;
  WakeWordModule wake_word_;
  CommunicationManager comms_;
  SystemStatusModule status_;
  OtaManager ota_;
  PowerManager power_;
  RgbModule rgb_;
  SoundLibrary sounds_;
  protocol::JsonProtocol json_;

  // État de l'uplink micro (voir Start/Stream/StopMicUplink).
  bool mic_uplink_active_ = false;
  unsigned long mic_uplink_started_ms_ = 0;
  unsigned long mic_uplink_last_voice_ms_ = 0;
  size_t mic_uplink_fill_ = 0;
  int16_t mic_uplink_buf_[kMicUplinkBufSamples] = {};

  unsigned long last_status_publish_ms_ = 0;
  // Dernier instant ou un message est vraiment arrivé du backend (WS ou
  // UART). Distinct de comms_.ActiveTransport(), qui ne dit que si le lien
  // physique est ouvert — pas si quelqu'un parle dessus. Reste à 0 tant
  // qu'aucun message n'a jamais été reçu (équivaut à "backend absent").
  unsigned long last_backend_seen_ms_ = 0;
};

}  // namespace modules
