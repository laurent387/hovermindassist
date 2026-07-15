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

  unsigned long last_status_publish_ms_ = 0;
  // Dernier instant ou un message est vraiment arrivé du backend (WS ou
  // UART). Distinct de comms_.ActiveTransport(), qui ne dit que si le lien
  // physique est ouvert — pas si quelqu'un parle dessus. Reste à 0 tant
  // qu'aucun message n'a jamais été reçu (équivaut à "backend absent").
  unsigned long last_backend_seen_ms_ = 0;
};

}  // namespace modules
