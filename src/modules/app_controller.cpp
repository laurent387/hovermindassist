#include <ArduinoJson.h>

#include "modules/app_controller.h"

#include "config.h"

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
  const uint16_t mic_level = audio_.ReadMicLevel();
  wake_word_.FeedMicLevels(mic_level, mic_level);
  wake_word_.Update(now_ms);

  if (buttons_.WakePressed() || wake_word_.Triggered()) {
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
  }

  String incoming;
  if (comms_.PollIncoming(&incoming)) {
    last_backend_seen_ms_ = now_ms;
    HandleIncoming(incoming);
  }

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
