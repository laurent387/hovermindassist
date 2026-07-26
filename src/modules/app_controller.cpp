#include <ArduinoJson.h>

#include <vector>

#include <mbedtls/base64.h>

#include "modules/app_controller.h"

#include "config.h"

namespace {

// Encode des échantillons PCM 16-bit en base64 (pour un mic_chunk). Renvoie une
// chaîne vide en cas d'erreur d'encodage.
String Base64EncodePcm(const int16_t* samples, size_t count) {
  if (samples == nullptr || count == 0) return String();
  const size_t src_len = count * sizeof(int16_t);
  const size_t dst_cap = ((src_len + 2) / 3) * 4 + 1;  // +1 pour le NUL final
  std::vector<unsigned char> dst(dst_cap, 0);
  size_t olen = 0;
  const int rc = mbedtls_base64_encode(dst.data(), dst.size(), &olen,
      reinterpret_cast<const unsigned char*>(samples), src_len);
  if (rc != 0) return String();
  return String(reinterpret_cast<char*>(dst.data()));
}

}  // namespace

namespace modules {

AppController::AppController() : face_(&display_, &emotion_, &eyes_, &mouth_, &audio_) {}

void AppController::Setup() {
  diagnostics_.Setup();
  configuration_.Setup();

  animations_.RegisterExpression("neutral", core::Expression::kNeutral);
  animations_.RegisterExpression("happy", core::Expression::kHappy);
  animations_.RegisterExpression("sad", core::Expression::kSad);
  animations_.RegisterExpression("angry", core::Expression::kAngry);
  animations_.RegisterExpression("surprised", core::Expression::kSurprised);
  animations_.RegisterExpression("thinking", core::Expression::kThinking);
  animations_.RegisterExpression("listening", core::Expression::kListening);
  animations_.RegisterExpression("sleep", core::Expression::kSleep);
  animations_.RegisterExpression("charging", core::Expression::kCharging);
  animations_.RegisterExpression("low_battery", core::Expression::kLowBattery);
  animations_.RegisterExpression("error", core::Expression::kError);
  animations_.RegisterExpression("searching", core::Expression::kSearching);
  animations_.RegisterExpression("navigation", core::Expression::kNavigation);
  animations_.RegisterExpression("person_tracking", core::Expression::kPersonTracking);
  animations_.RegisterExpression("obstacle", core::Expression::kObstacle);
  animations_.RegisterExpression("wifi", core::Expression::kWifi);
  animations_.RegisterExpression("autonomous", core::Expression::kAutonomous);
  animations_.RegisterExpression("manual", core::Expression::kManual);
  animations_.RegisterExpression("shutdown", core::Expression::kShutdown);

  emotion_.Setup();
  face_.Setup();
  audio_.Setup();
  buttons_.Setup();
  wake_word_.Setup();
  comms_.Setup();
  status_.Setup();
  ota_.Setup();
  power_.Setup();
  rgb_.Setup();
  sounds_.Setup();

  diagnostics_.Info("Toy-AI-Core head ready");
  audio_.PlaySystemSound(sounds_.Resolve("startup"));
  rgb_.SetColor(0, 16, 0);

  // Start voice communication automatically
  audio_.StartListening();
  wake_word_.SetListening(true);
  emotion_.SetExpression(core::Expression::kListening);
}

void AppController::Update(unsigned long now_ms) {
  buttons_.Update();
  comms_.Update(now_ms);
  status_.Update();
  ota_.Update();
  power_.Update();
  wake_word_.SetListening(audio_.State() == core::AudioState::kListening);
  // Alimente le VAD avec le niveau micro I2S (sans ça, le réveil vocal
  // ne peut jamais se déclencher — seul le bouton fonctionnait).
  // Pendant un uplink micro, on ne lit PAS le niveau ici : StreamMicUplink()
  // possède le flux I2S RX (sinon ReadMicLevel volerait des échantillons au
  // milieu de l'énoncé et fragmenterait l'audio envoyé au STT).
  if (!mic_uplink_active_) {
    const uint16_t mic_level = audio_.ReadMicLevel();
    wake_word_.FeedMicLevels(mic_level, mic_level);
  }
  wake_word_.Update(now_ms);

  // Push-to-talk strict : seul le bouton déclenche un énoncé. Le VAD libre
  // (wake_word_.Triggered()) s'auto-déclenchait sur les sons de la tête
  // elle-même (bips) une fois le micro réellement actif -> larsen. À
  // réactiver plus tard avec un seuil calibré pour le mains-libres.
  if (buttons_.WakePressed()) {
    audio_.StartListening();
    wake_word_.SetListening(true);
    // comms_.ActiveTransport() ne dit que si le cable/WiFi est branche, pas
    // si un backend repond vraiment dessus (voir kBackendSilenceMs). Sans
    // ce controle, la tete restait en "listening" indefiniment, sans aucun
    // retour perceptible, si le backend etait plante ou deconnecte.
    const bool backend_alive = (now_ms - last_backend_seen_ms_) < cfg::Timing::kBackendSilenceMs;
    if (backend_alive) {
      emotion_.SetExpression(core::Expression::kListening);
    } else {
      emotion_.SetExpression(core::Expression::kAutonomous);
      audio_.PlaySystemSound(sounds_.Resolve("disconnect"));
    }
    const String wake_json = "{\"type\":\"wake\"}";
    comms_.SendJson(wake_json);
    // Push-to-talk : on ouvre l'uplink micro pour cet énoncé.
    StartMicUplink(now_ms);
  }

  String incoming;
  if (comms_.PollIncoming(&incoming)) {
    last_backend_seen_ms_ = now_ms;
    HandleIncoming(incoming);
  }

  // Envoie les mic_chunk tant qu'un énoncé est en cours (avant audio_.Update,
  // qui pourrait passer l'état à kSpeaking sur une réponse et couper le micro).
  StreamMicUplink(now_ms);

  audio_.Update(now_ms);

  if (audio_.ConsumeSpeechFinished()) {
    mouth_.StopSpeaking();
    if (audio_.ListeningEnabled()) {
      audio_.StartListening();
      wake_word_.SetListening(true);
      emotion_.SetExpression(core::Expression::kListening);
    }
  }

  emotion_.ApplyRobotContext(status_.Health(), status_.RobotState(), audio_.State());
  face_.Update(now_ms);

  PublishStatus(now_ms);
}

void AppController::HandleIncoming(const String& json) {
  protocol::IncomingMessage msg;
  if (!json_.ParseIncoming(json, &msg)) {
    diagnostics_.Warn("Invalid JSON payload");
    return;
  }

  switch (msg.type) {
    case protocol::MessageType::kEmotion:
      emotion_.SetExpression(animations_.ResolveExpression(msg.value));
      break;
    case protocol::MessageType::kSpeak:
      StopMicUplink();  // une réponse arrive : on clôt l'énoncé en cours.
      audio_.PlayTts(msg.text.isEmpty() ? msg.value : msg.text);
      mouth_.StartSpeaking(msg.text.isEmpty() ? msg.value : msg.text);
      emotion_.SetExpression(core::Expression::kThinking);
      break;
    case protocol::MessageType::kListen:
      audio_.StartListening();
      wake_word_.SetListening(true);
      emotion_.SetExpression(core::Expression::kListening);
      break;
    case protocol::MessageType::kWake:
      audio_.PlaySystemSound(sounds_.Resolve("validation"));
      audio_.StartListening();
      wake_word_.SetListening(true);
      emotion_.SetExpression(core::Expression::kListening);
      break;
    case protocol::MessageType::kSystemSound:
      audio_.PlaySystemSound(sounds_.Resolve(msg.value));
      break;
    case protocol::MessageType::kAudioStart:
      StopMicUplink();  // lecture PCM (réponse vocale) : on clôt l'énoncé.
      audio_.BeginPcmStream();
      mouth_.StartSpeaking("pcm");
      break;
    case protocol::MessageType::kAudioChunk:
      if (!audio_.PlayPcmChunk(msg.data)) diagnostics_.Warn("Invalid PCM audio chunk");
      break;
    case protocol::MessageType::kAudioEnd:
      audio_.EndPcmStream();
      mouth_.StopSpeaking();
      break;
    case protocol::MessageType::kSelfTest:
      RunSelfTest();
      break;
    case protocol::MessageType::kRobotStatus:
      if (msg.has_health) {
        status_.SetHealth(msg.health);
      }
      if (msg.has_robot_state) {
        status_.SetRobotState(msg.robot_state);
      }
      emotion_.ApplyRobotContext(status_.Health(), status_.RobotState(), audio_.State());
      break;
    default:
      diagnostics_.Warn("Unhandled message type");
      break;
  }
}

void AppController::PublishStatus(unsigned long now_ms) {
  if (now_ms - last_status_publish_ms_ < cfg::Timing::kStatusPublishMs) {
    return;
  }
  last_status_publish_ms_ = now_ms;
  const String audio_state = audio_.State() == core::AudioState::kSpeaking ? "speaking" : (audio_.State() == core::AudioState::kListening ? "listening" : "idle");
  const String status_json = json_.BuildStatus(status_.Health(), comms_.ActiveTransport(), emotion_.ExpressionName(), protocol::RobotStateToString(status_.RobotState()), audio_state);
  comms_.SendJson(status_json);
}

void AppController::StartMicUplink(unsigned long now_ms) {
  static_assert(cfg::Audio::kMicUplinkChunkSamples <= kMicUplinkBufSamples,
                "kMicUplinkChunkSamples doit tenir dans mic_uplink_buf_");
  if (mic_uplink_active_) return;
  mic_uplink_active_ = true;
  mic_uplink_started_ms_ = now_ms;
  mic_uplink_last_voice_ms_ = now_ms;
  mic_uplink_fill_ = 0;
  comms_.SendJson("{\"type\":\"mic_start\",\"rate\":16000}");
}

void AppController::StreamMicUplink(unsigned long now_ms) {
  if (!mic_uplink_active_) return;

  // Vide ce que le DMA a accumulé (par blocs) jusqu'à remplir un chunk.
  while (mic_uplink_fill_ < cfg::Audio::kMicUplinkChunkSamples) {
    const size_t got = audio_.ReadMicPcm(mic_uplink_buf_ + mic_uplink_fill_,
                                         cfg::Audio::kMicUplinkChunkSamples - mic_uplink_fill_);
    if (got == 0) break;  // plus rien de disponible pour l'instant
    uint32_t total = 0;
    for (size_t i = 0; i < got; ++i) {
      total += static_cast<uint32_t>(abs(static_cast<int32_t>(mic_uplink_buf_[mic_uplink_fill_ + i])));
    }
    const uint16_t level = static_cast<uint16_t>(total / got);
    if (level >= cfg::Audio::kMicUplinkVadThreshold) {
      mic_uplink_last_voice_ms_ = now_ms;
    }
    mic_uplink_fill_ += got;
  }

  // Chunk plein -> on l'envoie.
  if (mic_uplink_fill_ >= cfg::Audio::kMicUplinkChunkSamples) {
    const String b64 = Base64EncodePcm(mic_uplink_buf_, mic_uplink_fill_);
    if (!b64.isEmpty()) {
      comms_.SendJson(String("{\"type\":\"mic_chunk\",\"data\":\"") + b64 + "\"}");
    }
    mic_uplink_fill_ = 0;
  }

  // Fin d'énoncé : silence prolongé ou durée max atteinte.
  const bool silence_timeout = (now_ms - mic_uplink_last_voice_ms_) >= cfg::Audio::kMicUplinkSilenceMs;
  const bool max_timeout = (now_ms - mic_uplink_started_ms_) >= cfg::Audio::kMicUplinkMaxMs;
  if (silence_timeout || max_timeout) {
    StopMicUplink();
  }
}

void AppController::StopMicUplink() {
  if (!mic_uplink_active_) return;
  // Envoie le reliquat du buffer avant de clôturer.
  if (mic_uplink_fill_ > 0) {
    const String b64 = Base64EncodePcm(mic_uplink_buf_, mic_uplink_fill_);
    if (!b64.isEmpty()) {
      comms_.SendJson(String("{\"type\":\"mic_chunk\",\"data\":\"") + b64 + "\"}");
    }
    mic_uplink_fill_ = 0;
  }
  mic_uplink_active_ = false;
  comms_.SendJson("{\"type\":\"mic_end\"}");
}

void AppController::RunSelfTest() {
  emotion_.SetExpression(core::Expression::kThinking);
  rgb_.SetColor(0, 0, 24);

  const bool protocol_ok = animations_.ResolveExpression("happy") == core::Expression::kHappy &&
      animations_.ResolveExpression("charging") == core::Expression::kCharging &&
      protocol::RobotStateFromString("navigation") == core::RobotState::kNavigation;
  const bool status_ok = status_.Health().battery_percent >= 0.0f && status_.RobotState() == core::RobotState::kStandby;
  const bool audio_ok = audio_.State() != core::AudioState::kSpeaking;
  const bool transport_ok = comms_.ActiveTransport() != core::TransportType::kNone;

  JsonDocument doc;
  doc["type"] = "self_test_result";
  doc["device_id"] = cfg::Protocol::kDeviceId;
  doc["firmware"] = cfg::Protocol::kFirmwareVersion;
  doc["passed"] = protocol_ok && status_ok && audio_ok && transport_ok;
  doc["transport"] = static_cast<int>(comms_.ActiveTransport());
  doc["expression"] = emotion_.ExpressionName();
  doc["state"] = protocol::RobotStateToString(status_.RobotState());
  doc["audio_state"] = audio_.State() == core::AudioState::kSpeaking ? "speaking" : (audio_.State() == core::AudioState::kListening ? "listening" : "idle");

  JsonArray checks = doc["checks"].to<JsonArray>();
  JsonObject check_protocol = checks.add<JsonObject>();
  check_protocol["name"] = "protocol_mapping";
  check_protocol["ok"] = protocol_ok;

  JsonObject check_status = checks.add<JsonObject>();
  check_status["name"] = "system_status";
  check_status["ok"] = status_ok;

  JsonObject check_audio = checks.add<JsonObject>();
  check_audio["name"] = "audio_idle_or_listening";
  check_audio["ok"] = audio_ok;

  JsonObject check_transport = checks.add<JsonObject>();
  check_transport["name"] = "transport_available";
  check_transport["ok"] = transport_ok;

  String out;
  serializeJson(doc, out);
  comms_.SendJson(out);

  emotion_.SetExpression(core::Expression::kNeutral);
  rgb_.SetColor(0, 16, 0);
}

}  // namespace modules
