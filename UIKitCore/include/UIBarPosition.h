#pragma once
#include <memory>
namespace NXKit {
class UIView;
enum class UIBarPosition { any = 0, bottom = 1, top = 2, topAttached = 3 };
class UIBarPositioningDelegate {
public:
  virtual ~UIBarPositioningDelegate() = default;
  virtual UIBarPosition positionForBar(const std::shared_ptr<UIView> &) {
    return UIBarPosition::any;
  }
};
} // namespace NXKit
