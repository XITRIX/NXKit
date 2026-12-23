#pragma once
#include <Geometry.h>
#include <functional>
#include <memory>

namespace NXKit::Internal {
struct SpringTarget {
  std::function<bool(NXPoint)> contains;
  std::function<void(bool)> highlight;
  std::function<void()> activate;
};
std::shared_ptr<void> observeSpringLoading(SpringTarget);
} // namespace NXKit::Internal
