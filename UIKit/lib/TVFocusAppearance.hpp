#pragma once

#include <UIView.h>

namespace NXKit::Internal {

inline bool usesTVFocusAppearance(const UIView& view) {
    const auto traits = view.traitCollection();
    return traits && traits->userInterfaceIdiom() == UIUserInterfaceIdiom::tv;
}

inline const UIColor tvFocusFill{235, 235, 235};
inline const UIColor tvFocusInk{18, 18, 18};

}
