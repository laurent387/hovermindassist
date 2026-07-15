#include "protocol/json_protocol.h"

#include <ArduinoJson.h>

#include "config.h"

namespace protocol {

namespace {
core::RobotHealth ParseHealth(const JsonVariantConst& doc) {
  core::RobotHealth health{};
  health.battery_percent = doc["battery_percent"].as<float>();
  health.wifi_connected = doc["wifi"].is<bool>() ? doc["wifi"].as<bool>() : health.wifi_connected;
  health.gps_ready = doc["gps"].is<bool>() ? doc["gps"].as<bool>() : health.gps_ready;
  health.ai_remote_available = doc["ai_remote"].is<bool>() ? doc["ai_remote"].as<bool>() : health.ai_remote_available;
  health.ai_local_available = doc["ai_local"].is<bool>() ? doc["ai_local"].as<bool>() : health.ai_local_available;
  health.home_assistant_connected = doc["home_assistant"].is<bool>() ? doc["home_assistant"].as<bool>() : health.home_assistant_connected;
  health.vesc_connected = doc["vesc"].is<bool>() ? doc["vesc"].as<bool>() : health.vesc_connected;
  health.lds_active = doc["lds"].is<bool>() ? doc["lds"].as<bool>() : health.lds_active;
  health.cameras_active = doc["cameras"].is<bool>() ? doc["cameras"].as<bool>() : health.cameras_active;
  return health;
}
}  // namespace

bool JsonProtocol::ParseIncoming(const String& json, IncomingMessage* out) const {
  if (out == nullptr) {
    return false;
  }

  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, json);
  if (err) {
    return false;
  }

  out->type = MessageTypeFromString(doc["type"].as<String>());
  out->value = doc["value"].as<String>();
  out->text = doc["text"].as<String>();
  out->state = doc["state"].as<String>();
  out->mode = doc["mode"].as<String>();
  out->data = doc["data"].as<String>();
  const String robot_state = out->state.isEmpty() ? out->mode : out->state;
  if (!robot_state.isEmpty()) {
    out->robot_state = RobotStateFromString(robot_state);
    out->has_robot_state = true;
  }

  if (doc["battery_percent"].is<float>() || doc["wifi"].is<bool>() || doc["gps"].is<bool>() ||
      doc["ai_remote"].is<bool>() || doc["ai_local"].is<bool>() || doc["home_assistant"].is<bool>() ||
      doc["vesc"].is<bool>() || doc["lds"].is<bool>() || doc["cameras"].is<bool>()) {
    out->health = ParseHealth(doc.as<JsonVariantConst>());
    out->has_health = true;
  }
  return true;
}

String JsonProtocol::BuildStatus(const core::RobotHealth& health, core::TransportType transport, const String& expression, const String& robot_state, const String& audio_state) const {
  JsonDocument doc;
  doc["type"] = MessageTypeToString(MessageType::kRobotStatus);
  doc["device_id"] = cfg::Protocol::kDeviceId;
  doc["firmware"] = cfg::Protocol::kFirmwareVersion;
  doc["transport"] = static_cast<int>(transport);
  doc["expression"] = expression;
  doc["state"] = robot_state;
  doc["audio_state"] = audio_state;
  doc["battery_percent"] = health.battery_percent;
  doc["wifi"] = health.wifi_connected;
  doc["gps"] = health.gps_ready;
  doc["ai_remote"] = health.ai_remote_available;
  doc["ai_local"] = health.ai_local_available;
  doc["home_assistant"] = health.home_assistant_connected;
  doc["vesc"] = health.vesc_connected;
  doc["lds"] = health.lds_active;
  doc["cameras"] = health.cameras_active;

  String out;
  serializeJson(doc, out);
  return out;
}

String JsonProtocol::BuildDiagnostics(const String& details) const {
  JsonDocument doc;
  doc["type"] = MessageTypeToString(MessageType::kDiagnostics);
  doc["device_id"] = cfg::Protocol::kDeviceId;
  doc["details"] = details;

  String out;
  serializeJson(doc, out);
  return out;
}

}  // namespace protocol
