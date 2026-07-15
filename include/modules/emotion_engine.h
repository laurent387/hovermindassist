#pragma once

#include <Arduino.h>

#include "core/types.h"

namespace modules {

class EmotionEngine {
 public:
  void Setup();
  void SetExpression(core::Expression expression);
  core::Expression Expression() const;
  void ApplyRobotState(core::RobotState state);
  void ApplyRobotContext(const core::RobotHealth& health, core::RobotState state, core::AudioState audio_state);
  String ExpressionName() const;

 private:
  core::Expression current_ = core::Expression::kNeutral;
};

}  // namespace modules
