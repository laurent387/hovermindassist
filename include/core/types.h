#pragma once

#include <Arduino.h>

namespace core {

enum class Expression : uint8_t {
  kNeutral,
  kHappy,
  kSad,
  kAngry,
  kSurprised,
  kThinking,
  kListening,
  kSleep,
  kCharging,
  kLowBattery,
  kError,
  kSearching,
  kNavigation,
  kPersonTracking,
  kObstacle,
  kWifi,
  kAutonomous,
  kManual,
  kShutdown,
};

enum class PupilDirection : uint8_t {
  kCenter,
  kLeft,
  kRight,
  kUp,
  kDown,
};

enum class RobotState : uint8_t {
  kNavigation,
  kCharging,
  kGpsSearch,
  kObstacle,
  kHumanTracking,
  kCriticalError,
  kWifiConnected,
  kAiConnected,
  kAutonomous,
  kManual,
  kLowBattery,
  kCharge,
  kStandby,
  kShutdown,
};

enum class AudioState : uint8_t {
  kIdle,
  kListening,
  kSpeaking,
};

enum class TransportType : uint8_t {
  kNone,
  kWebSocket,
  kMqtt,
  kUart,
};

struct RobotHealth {
  float battery_percent = 0.0f;
  bool wifi_connected = false;
  bool gps_ready = false;
  bool ai_remote_available = false;
  bool ai_local_available = false;
  bool home_assistant_connected = false;
  bool vesc_connected = false;
  bool lds_active = false;
  bool cameras_active = false;
};

}  // namespace core
