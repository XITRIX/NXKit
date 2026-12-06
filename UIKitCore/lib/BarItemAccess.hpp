#pragma once
#include <UIBarItem.h>
#include <UIBarButtonItem.h>
#include <algorithm>

namespace NXKit::Internal {
class BarItemAccess {
public:
    static void setPresentationSource(UIBarButtonItem& item, const std::shared_ptr<UIView>& view) {
        item._presentationSourceView = view;
    }
    static std::shared_ptr<UIView> presentationSource(const UIBarButtonItem& item) {
        if (auto view = item._presentationSourceView.lock()) return view;
        return item.customView();
    }
    static std::optional<UIBarButtonSystemItem> systemItem(const UIBarButtonItem& item) { return item._systemItem; }
    static void observe(UIBarItem& item, const std::shared_ptr<void>& owner,
                        std::function<void()> changed) {
        std::erase_if(item._observers, [&](const auto& observer) {
            return observer.owner.expired() || observer.owner.lock() == owner;
        });
        item._observers.push_back({owner, std::move(changed)});
    }
    static void setDefaultTitle(UIBarItem& item, const std::string& title) {
        if (item._hasExplicitTitle || item._title == title) return;
        item._title = title;
        item.notifyChanged();
    }
};
}
