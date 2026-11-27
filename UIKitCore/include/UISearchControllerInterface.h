#pragma once
#include <memory>
namespace NXKit {
class UIView;
/** Core metadata capability: permits UIKit search integration without making
    UIKitCore depend on the optional Apple-styled component module. */
class UISearchControllerInterface {
public:
  virtual ~UISearchControllerInterface() = default;
  virtual std::shared_ptr<UIView> searchBarView() const = 0;
};
} // namespace NXKit
