#pragma once
#include <Geometry.h>
#include <UIEdgeInsets.h>

namespace NXKit {
/** Directional UIKit insets. Conversion is explicit because a view's layout
    direction, rather than the process locale, determines leading/trailing. */
struct NSDirectionalEdgeInsets {
    NXFloat top=0, leading=0, bottom=0, trailing=0;
    bool operator==(const NSDirectionalEdgeInsets&) const = default;
    [[nodiscard]] UIEdgeInsets resolvedInsets(bool rightToLeft=false) const {
        return {top,rightToLeft?trailing:leading,bottom,rightToLeft?leading:trailing};
    }
    static const NSDirectionalEdgeInsets zero;
};
inline const NSDirectionalEdgeInsets NSDirectionalEdgeInsets::zero{};
}
