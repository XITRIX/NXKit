#pragma once
#include <UIView.h>
namespace NXKit::Internal {
class ViewCornerAccess {
public:
    static std::optional<UICornerConfiguration> configuration(const UIView& view) { return view._cornerConfiguration; }
    static void clearConfiguration(UIView& view) { view.clearCornerConfiguration(); }
};
}
