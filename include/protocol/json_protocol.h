#pragma once

#include <Arduino.h>

#include "core/types.h"
#include "protocol/messages.h"

namespace protocol {

class JsonProtocol {
 public:
  bool ParseIncoming(const String& json, IncomingMessage* out) const;
  String BuildStatus(const core::RobotHealth& health, core::TransportType transport, const String& expression, const String& robot_state, const String& audio_state) const;
  String BuildDiagnostics(const String& details) const;
};

}  // namespace protocol
