#include <ArduinoJson.h>

#include "protocol/messages.h"

namespace protocol {

namespace {
core::RobotHealth ParseHealth(const JsonVariantConst& doc) {
  core::RobotHealth health{};
  health.battery_percent = doc["battery_percent"].as<float>();
  health.wifi_connected = doc["wifi"].as<bool>();
  health.gps_ready = doc["gps"].as<bool>();
  health.ai_remote_available = doc["ai_remote"].as<bool>();
  health.ai_local_available = doc["ai_local"].as<bool>();
  health.home_assistant_connected = doc["home_assistant"].as<bool>();
  health.vesc_connected = doc["vesc"].as<bool>();
  health.lds_active = doc["lds"].as<bool>();
  health.cameras_active = doc["cameras"].as<bool>();
  return health;
}
}  // namespace

const char* MessageTypeToString(MessageType type) {
  switch (type) {
    case MessageType::kEmotion:
      return "emotion";
    case MessageType::kSpeak:
      return "speak";
    case MessageType::kListen:
      return "listen";
    case MessageType::kWake:
      return "wake";
    case MessageType::kSelfTest:
      return "self_test";
    case MessageType::kRobotStatus:
      return "robot_status";
    case MessageType::kSystemSound:
      return "system_sound";
    case MessageType::kAudioStart:
      return "audio_start";
    case MessageType::kAudioChunk:
      return "audio_chunk";
    case MessageType::kAudioEnd:
      return "audio_end";
    case MessageType::kDiagnostics:
      return "diagnostics";
    default:
      return "unknown";
  }
}

MessageType MessageTypeFromString(const String& type) {
  if (type == "emotion") return MessageType::kEmotion;
  if (type == "speak") return MessageType::kSpeak;
  if (type == "listen") return MessageType::kListen;
  if (type == "wake") return MessageType::kWake;
  if (type == "self_test") return MessageType::kSelfTest;
  if (type == "robot_status") return MessageType::kRobotStatus;
  if (type == "system_sound") return MessageType::kSystemSound;
  if (type == "audio_start") return MessageType::kAudioStart;
  if (type == "audio_chunk") return MessageType::kAudioChunk;
  if (type == "audio_end") return MessageType::kAudioEnd;
  if (type == "diagnostics") return MessageType::kDiagnostics;
  return MessageType::kUnknown;
}

const char* RobotStateToString(core::RobotState state) {
  switch (state) {
    case core::RobotState::kNavigation:
      return "navigation";
    case core::RobotState::kCharging:
      return "charging";
    case core::RobotState::kGpsSearch:
      return "gps_search";
    case core::RobotState::kObstacle:
      return "obstacle";
    case core::RobotState::kHumanTracking:
      return "human_tracking";
    case core::RobotState::kCriticalError:
      return "critical_error";
    case core::RobotState::kWifiConnected:
      return "wifi_connected";
    case core::RobotState::kAiConnected:
      return "ai_connected";
    case core::RobotState::kAutonomous:
      return "autonomous";
    case core::RobotState::kManual:
      return "manual";
    case core::RobotState::kLowBattery:
      return "low_battery";
    case core::RobotState::kCharge:
      return "charge";
    case core::RobotState::kStandby:
      return "standby";
    case core::RobotState::kShutdown:
      return "shutdown";
    default:
      return "standby";
  }
}

core::RobotState RobotStateFromString(const String& state) {
  if (state == "navigation") return core::RobotState::kNavigation;
  if (state == "charging") return core::RobotState::kCharging;
  if (state == "gps_search") return core::RobotState::kGpsSearch;
  if (state == "obstacle") return core::RobotState::kObstacle;
  if (state == "human_tracking") return core::RobotState::kHumanTracking;
  if (state == "critical_error") return core::RobotState::kCriticalError;
  if (state == "wifi_connected") return core::RobotState::kWifiConnected;
  if (state == "ai_connected") return core::RobotState::kAiConnected;
  if (state == "autonomous") return core::RobotState::kAutonomous;
  if (state == "manual") return core::RobotState::kManual;
  if (state == "low_battery") return core::RobotState::kLowBattery;
  if (state == "charge") return core::RobotState::kCharge;
  if (state == "shutdown") return core::RobotState::kShutdown;
  return core::RobotState::kStandby;
}

}  // namespace protocol
