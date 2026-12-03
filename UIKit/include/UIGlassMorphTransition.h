#pragma once

#include <functional>
#include <memory>

namespace NXKit {
class UIView;

// Animate between attached Glass-backed views. A wrapper can supply either view
// when it contains the Glass surface and the foreground drawn on it.
class UIGlassMorphTransition {
public:
    // Returns false if either endpoint has no usable Glass surface or the
    // endpoints are in different windows. The caller owns mounting/removal.
    static bool animate(const std::shared_ptr<UIView>& source,
                        const std::shared_ptr<UIView>& destination,
                        bool presenting, std::function<void(bool)> completion = {});
};
}
