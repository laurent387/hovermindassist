#pragma once

#include <Arduino.h>

#include <functional>

#include "core/types.h"

namespace modules {

using ExpressionCallback = std::function<void(core::Expression)>;

class AnimationsRegistry {
 public:
  void RegisterExpression(const String& key, core::Expression expression);
  core::Expression ResolveExpression(const String& key) const;

 private:
  static constexpr size_t kMaxExpressions = 32;
  String keys_[kMaxExpressions];
  core::Expression expressions_[kMaxExpressions]{};
  size_t count_ = 0;
};

}  // namespace modules
