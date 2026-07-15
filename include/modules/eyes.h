#pragma once

#include <Arduino.h>

#include "core/types.h"
#include "core/updatable.h"

namespace modules {

class EyesModule : public core::IUpdatable {
 public:
  void Setup() override;
  void Update(unsigned long now_ms) override;

  void SetExpression(core::Expression expression);
  void Look(core::PupilDirection direction);

  bool IsBlinking() const;
  int8_t PupilX() const;
  int8_t PupilY() const;

 private:
  core::Expression expression_ = core::Expression::kNeutral;
  core::PupilDirection direction_ = core::PupilDirection::kCenter;
  unsigned long next_blink_ms_ = 0;
  bool blinking_ = false;
};

}  // namespace modules
