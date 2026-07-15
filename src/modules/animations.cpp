#include "modules/animations.h"

namespace modules {

void AnimationsRegistry::RegisterExpression(const String& key, core::Expression expression) {
  for (size_t i = 0; i < count_; ++i) {
    if (keys_[i] == key) {
      expressions_[i] = expression;
      return;
    }
  }
  if (count_ >= kMaxExpressions) {
    return;
  }
  keys_[count_] = key;
  expressions_[count_] = expression;
  ++count_;
}

core::Expression AnimationsRegistry::ResolveExpression(const String& key) const {
  for (size_t i = 0; i < count_; ++i) {
    if (keys_[i] == key) {
      return expressions_[i];
    }
  }
  return core::Expression::kNeutral;
}

}  // namespace modules
