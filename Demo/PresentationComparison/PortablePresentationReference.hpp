#pragma once

#include <memory>

namespace NXKit {
class UIViewController;

std::shared_ptr<UIViewController> makePresentationDemo();
std::shared_ptr<UIViewController> makePresentationComparison();
}
