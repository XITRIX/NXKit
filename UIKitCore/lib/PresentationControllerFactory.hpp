#pragma once
#include <functional>
#include <memory>
#include <UIViewControllerTransitioning.h>
namespace NXKit {
class UIViewController;
class UIPresentationController;
namespace Internal {
// Component kits may supply presentation appearance while Core remains usable
// without either kit. An empty factory restores Core's full-window fallback.
using PresentationControllerFactory =
    std::function<std::shared_ptr<UIPresentationController>(
        const std::shared_ptr<UIViewController> &,
        const std::shared_ptr<UIViewController> &, UIModalPresentationStyle)>;
void setPresentationControllerFactory(PresentationControllerFactory);
std::shared_ptr<UIPresentationController>
makePresentationController(const std::shared_ptr<UIViewController> &,
                           const std::shared_ptr<UIViewController> &, UIModalPresentationStyle);
} // namespace Internal
} // namespace NXKit
