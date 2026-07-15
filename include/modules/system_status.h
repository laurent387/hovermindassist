#pragma once

#include "core/types.h"

namespace modules {

class SystemStatusModule {
 public:
  void Setup();
  void Update();
  const core::RobotHealth& Health() const;
  void SetHealth(const core::RobotHealth& health);
  core::RobotState RobotState() const;
  void SetRobotState(core::RobotState state);

 private:
  core::RobotHealth health_{};
  core::RobotState state_ = core::RobotState::kStandby;
};

}  // namespace modules
