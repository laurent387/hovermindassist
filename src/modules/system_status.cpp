#include "modules/system_status.h"

namespace modules {

void SystemStatusModule::Setup() {
  health_ = core::RobotHealth{};
  state_ = core::RobotState::kStandby;
}

void SystemStatusModule::Update() {
  // TODO: Feed with live telemetry from robot and Pi.
}

const core::RobotHealth& SystemStatusModule::Health() const { return health_; }

void SystemStatusModule::SetHealth(const core::RobotHealth& health) { health_ = health; }

core::RobotState SystemStatusModule::RobotState() const { return state_; }

void SystemStatusModule::SetRobotState(core::RobotState state) { state_ = state; }

}  // namespace modules
