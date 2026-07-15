#pragma once

#include <Arduino.h>

#include "core/types.h"

namespace protocol {

enum class MessageType : uint8_t {
  kUnknown,
  kEmotion,
  kSpeak,
  kListen,
  kWake,
  kSelfTest,
  kRobotStatus,
  kSystemSound,
  kAudioStart,
  kAudioChunk,
  kAudioEnd,
  kDiagnostics,
};

struct IncomingMessage {
  MessageType type = MessageType::kUnknown;
  String value;
  String text;
  String state;
  String mode;
  String data;
  core::RobotState robot_state = core::RobotState::kStandby;
  core::RobotHealth health{};
  bool has_robot_state = false;
  bool has_health = false;
};

struct OutgoingMessage {
  MessageType type = MessageType::kUnknown;
  String payload;
};

const char* MessageTypeToString(MessageType type);
MessageType MessageTypeFromString(const String& type);
const char* RobotStateToString(core::RobotState state);
core::RobotState RobotStateFromString(const String& state);

}  // namespace protocol
