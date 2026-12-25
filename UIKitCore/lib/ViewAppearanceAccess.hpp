#pragma once
#include <UIView.h>
namespace NXKit::Internal {
class ViewAppearanceAccess {
public:
    static bool hasExplicitTint(const UIView& view) {
        if(view._tintColor)return true;
        for(auto parent=view.superview().lock();parent;parent=parent->superview().lock())
            if(parent->_tintColor)return true;
        return false;
    }
};
}
