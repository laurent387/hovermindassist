#pragma once

#include <Arduino.h>
#include <WebSocketsClient.h>

#include "core/types.h"
#include "protocol/messages.h"

namespace modules {

// Transport preference: WebSocket (WiFi) first, UART (USB) as fallback.
// Everything is non-blocking: WiFi association and WS connection progress
// in the background across Update() calls, so face animations never freeze.
class CommunicationManager {
 public:
  void Setup();
  void Update(unsigned long now_ms);

  bool SendJson(const String& json);
  bool PollIncoming(String* out_json);
  core::TransportType ActiveTransport() const;

  // Called by WebSocket event handler (must be public)
  void OnWsEvent(WStype_t type, uint8_t* payload, size_t length);

 private:
  enum class WifiState : uint8_t { kIdle, kConnecting, kConnected, kDisabled };

  void UpdateWifi(unsigned long now_ms);

  WebSocketsClient ws_;
  bool ws_started_ = false;
  bool ws_connected_ = false;
  String ws_incoming_;
  bool ws_has_incoming_ = false;

  WifiState wifi_state_ = WifiState::kIdle;
  unsigned long wifi_attempt_started_ms_ = 0;
  unsigned long wifi_retry_at_ms_ = 0;

  String uart_buffer_;
};

}  // namespace modules
