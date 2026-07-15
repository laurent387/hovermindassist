#include "modules/emotion_engine.h"

namespace modules {

void EmotionEngine::Setup() { current_ = core::Expression::kNeutral; }

void EmotionEngine::SetExpression(core::Expression expression) { current_ = expression; }

core::Expression EmotionEngine::Expression() const { return current_; }

void EmotionEngine::ApplyRobotState(core::RobotState state) {
  switch (state) {
    case core::RobotState::kNavigation:
      current_ = core::Expression::kNavigation;
      break;
    case core::RobotState::kObstacle:
      current_ = core::Expression::kObstacle;
      break;
    case core::RobotState::kHumanTracking:
      current_ = core::Expression::kPersonTracking;
      break;
    case core::RobotState::kCriticalError:
      current_ = core::Expression::kError;
      break;
    case core::RobotState::kCharging:
    case core::RobotState::kCharge:
      current_ = core::Expression::kCharging;
      break;
    case core::RobotState::kAutonomous:
      current_ = core::Expression::kAutonomous;
      break;
    case core::RobotState::kManual:
      current_ = core::Expression::kManual;
      break;
    case core::RobotState::kWifiConnected:
      current_ = core::Expression::kWifi;
      break;
    case core::RobotState::kLowBattery:
      current_ = core::Expression::kLowBattery;
      break;
    case core::RobotState::kStandby:
      current_ = core::Expression::kSleep;
      break;
    case core::RobotState::kShutdown:
      current_ = core::Expression::kShutdown;
      break;
    default:
      current_ = core::Expression::kNeutral;
      break;
  }
}

void EmotionEngine::ApplyRobotContext(const core::RobotHealth& health, core::RobotState state, core::AudioState audio_state) {
  if (health.battery_percent > 0.0f && health.battery_percent < 15.0f) {
    current_ = core::Expression::kLowBattery;
    return;
  }

  if (state == core::RobotState::kCriticalError) {
    current_ = core::Expression::kError;
    return;
  }

  if (state == core::RobotState::kShutdown) {
    current_ = core::Expression::kShutdown;
    return;
  }

  switch (state) {
    case core::RobotState::kNavigation:
      current_ = core::Expression::kNavigation;
      break;
    case core::RobotState::kGpsSearch:
      current_ = core::Expression::kSearching;
      break;
    case core::RobotState::kObstacle:
      current_ = core::Expression::kObstacle;
      break;
    case core::RobotState::kHumanTracking:
      current_ = core::Expression::kPersonTracking;
      break;
    case core::RobotState::kCriticalError:
      current_ = core::Expression::kError;
      break;
    case core::RobotState::kCharging:
    case core::RobotState::kCharge:
      current_ = core::Expression::kCharging;
      break;
    case core::RobotState::kAutonomous:
      current_ = core::Expression::kAutonomous;
      break;
    case core::RobotState::kManual:
      current_ = core::Expression::kManual;
      break;
    case core::RobotState::kLowBattery:
      current_ = core::Expression::kLowBattery;
      break;
    case core::RobotState::kShutdown:
      current_ = core::Expression::kShutdown;
      break;
    case core::RobotState::kStandby:
      if (!health.wifi_connected) {
        current_ = core::Expression::kWifi;
      } else if (!health.ai_remote_available && !health.ai_local_available) {
        current_ = core::Expression::kSearching;
      } else {
        current_ = (audio_state == core::AudioState::kListening) ? core::Expression::kListening : core::Expression::kSleep;
      }
      break;
    default:
      if (!health.wifi_connected) {
        current_ = core::Expression::kWifi;
      } else if (!health.ai_remote_available && !health.ai_local_available) {
        current_ = core::Expression::kSearching;
      } else {
        current_ = (audio_state == core::AudioState::kSpeaking) ? core::Expression::kHappy : core::Expression::kNeutral;
      }
      break;
  }
}

String EmotionEngine::ExpressionName() const {
  switch (current_) {
    case core::Expression::kNeutral:
      return "neutral";
    case core::Expression::kHappy:
      return "happy";
    case core::Expression::kSad:
      return "sad";
    case core::Expression::kAngry:
      return "angry";
    case core::Expression::kSurprised:
      return "surprised";
    case core::Expression::kThinking:
      return "thinking";
    case core::Expression::kListening:
      return "listening";
    case core::Expression::kSleep:
      return "sleep";
    case core::Expression::kCharging:
      return "charging";
    case core::Expression::kLowBattery:
      return "low_battery";
    case core::Expression::kError:
      return "error";
    case core::Expression::kSearching:
      return "searching";
    case core::Expression::kNavigation:
      return "navigation";
    case core::Expression::kPersonTracking:
      return "person_tracking";
    case core::Expression::kObstacle:
      return "obstacle";
    case core::Expression::kWifi:
      return "wifi";
    case core::Expression::kAutonomous:
      return "autonomous";
    case core::Expression::kManual:
      return "manual";
    case core::Expression::kShutdown:
      return "shutdown";
    default:
      return "neutral";
  }
}

}  // namespace modules
