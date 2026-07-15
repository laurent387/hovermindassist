#pragma once

namespace core {

class IUpdatable {
 public:
  virtual ~IUpdatable() = default;
  virtual void Setup() = 0;
  virtual void Update(unsigned long now_ms) = 0;
};

}  // namespace core
