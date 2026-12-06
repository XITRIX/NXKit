#pragma once

#include <functional>
#include <memory>

namespace NXKit {
class UIView;
namespace Internal {
inline constexpr double modalCurlDuration = .72;
bool animateModalCurl(const std::shared_ptr<UIView>& container, const std::shared_ptr<UIView>& paper,
                      bool opening, std::function<void(bool)> completion);
}
}
