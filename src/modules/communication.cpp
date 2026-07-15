#include "modules/communication.h"

#include <WiFi.h>

#include "config.h"

namespace {
constexpr unsigned long kWifiAttemptTimeoutMs = 15000;  // give up and retry later
constexpr unsigned long kWifiRetryDelayMs = 10000;
}  // namespace

namespace modules {

void CommunicationManager::Setup() {
  Serial.begin(cfg::Network::kBaudRate);

  if (cfg::Network::kWifiSsid == nullptr || cfg::Network::kWifiSsid[0] == '\0') {
    wifi_state_ = WifiState::kDisabled;
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(cfg::Network::kWifiSsid, cfg::Network::kWifiPassword);
  wifi_state_ = WifiState::kConnecting;
  wifi_attempt_started_ms_ = millis();
}

void CommunicationManager::OnWsEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      ws_connected_ = true;
      break;
    case WStype_DISCONNECTED:
      ws_connected_ = false;
      break;
    case WStype_TEXT:
      ws_incoming_ = String(reinterpret_cast<char*>(payload), length);
      ws_has_incoming_ = true;
      break;
    default:
      break;
  }
}

void CommunicationManager::UpdateWifi(unsigned long now_ms) {
  switch (wifi_state_) {
    case WifiState::kDisabled:
      return;
    case WifiState::kConnecting:
      if (WiFi.status() == WL_CONNECTED) {
        wifi_state_ = WifiState::kConnected;
        return;
      }
      if (now_ms - wifi_attempt_started_ms_ >= kWifiAttemptTimeoutMs) {
        WiFi.disconnect();
        wifi_state_ = WifiState::kIdle;
        wifi_retry_at_ms_ = now_ms + kWifiRetryDelayMs;
      }
      return;
    case WifiState::kConnected:
      if (WiFi.status() != WL_CONNECTED) {
        wifi_state_ = WifiState::kIdle;
        wifi_retry_at_ms_ = now_ms + kWifiRetryDelayMs;
        ws_connected_ = false;
      }
      return;
    case WifiState::kIdle:
      if (now_ms >= wifi_retry_at_ms_) {
        WiFi.begin(cfg::Network::kWifiSsid, cfg::Network::kWifiPassword);
        wifi_state_ = WifiState::kConnecting;
        wifi_attempt_started_ms_ = now_ms;
      }
      return;
  }
}

void CommunicationManager::Update(unsigned long now_ms) {
  UpdateWifi(now_ms);

  if (wifi_state_ == WifiState::kConnected) {
    if (!ws_started_) {
      CommunicationManager* self = this;
      ws_.onEvent([self](WStype_t t, uint8_t* p, size_t l) { self->OnWsEvent(t, p, l); });
      if (cfg::Network::kControlToken != nullptr && cfg::Network::kControlToken[0] != '\0') {
        // Same policy as the backend's HOVERBOT_CONTROL_TOKEN.
        String header = String("Authorization: Bearer ") + cfg::Network::kControlToken;
        ws_.setExtraHeaders(header.c_str());
      }
      ws_.begin(cfg::Network::kWsHost, cfg::Network::kWsPort, cfg::Network::kWsPath);
      ws_.setReconnectInterval(cfg::Timing::kTransportRetryMs);
      ws_started_ = true;
    }
    ws_.loop();  // non-blocking: handles connect/reconnect internally
  }
}

bool CommunicationManager::SendJson(const String& json) {
  // WebSocket preferred; UART is the fallback (kUseUsbSerialFallback).
  if (ws_connected_) {
    return ws_.sendTXT(json.c_str());
  }
  if (cfg::Network::kUseUsbSerialFallback) {
    Serial.println(json);
    return true;
  }
  return false;
}

bool CommunicationManager::PollIncoming(String* out_json) {
  if (out_json == nullptr) return false;
  if (ws_has_incoming_) {
    *out_json = ws_incoming_;
    ws_incoming_ = "";
    ws_has_incoming_ = false;
    return !out_json->isEmpty();
  }
  // Non-blocking UART line accumulator (readStringUntil could block up to
  // the serial timeout on a partial line and freeze the animation loop).
  while (cfg::Network::kUseUsbSerialFallback && Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n') {
      uart_buffer_.trim();
      if (!uart_buffer_.isEmpty()) {
        *out_json = uart_buffer_;
        uart_buffer_ = "";
        return true;
      }
      uart_buffer_ = "";
      continue;
    }
    if (uart_buffer_.length() < cfg::Protocol::kJsonCapacity * 4) {
      uart_buffer_ += c;
    }
  }
  return false;
}

core::TransportType CommunicationManager::ActiveTransport() const {
  if (ws_connected_) return core::TransportType::kWebSocket;
  if (cfg::Network::kUseUsbSerialFallback) return core::TransportType::kUart;
  return core::TransportType::kNone;
}

}  // namespace modules
