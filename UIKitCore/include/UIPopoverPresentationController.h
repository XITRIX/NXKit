#pragma once

#include <UIPresentationController.h>
#include <CALayerCornerCurve.h>
#include <UIColor.h>
#include <UIEdgeInsets.h>

namespace NXKit {

class UIBarButtonItem;
class CAShapeLayer;

enum class UIPopoverArrowDirection : unsigned {
    up = 1, down = 2, left = 4, right = 8, any = 15, unknown = 0
};

constexpr UIPopoverArrowDirection operator|(UIPopoverArrowDirection left,
                                         UIPopoverArrowDirection right) {
    return static_cast<UIPopoverArrowDirection>(static_cast<unsigned>(left) | static_cast<unsigned>(right));
}

class UIPopoverPresentationController;
class UISheetPresentationController;

class UIPopoverPresentationControllerDelegate : public UIAdaptivePresentationControllerDelegate {
public:
    virtual void prepareForPopoverPresentation(UIPopoverPresentationController&) {}
    virtual void willRepositionPopover(UIPopoverPresentationController&, NXRect&, std::shared_ptr<UIView>&) {}
};

class UIPopoverPresentationController : public UIPresentationController {
public:
    using UIPresentationController::UIPresentationController;
    using UIPresentationController::adaptivePresentationStyle;

    [[nodiscard]] std::shared_ptr<UIView> sourceView() const { return _sourceView; }
    void setSourceView(std::shared_ptr<UIView> view);
    [[nodiscard]] NXRect sourceRect() const { return _sourceRect; }
    void setSourceRect(NXRect rect);
    [[nodiscard]] std::shared_ptr<UIBarButtonItem> barButtonItem() const { return _barButtonItem; }
    void setBarButtonItem(std::shared_ptr<UIBarButtonItem> item);
    void setSourceItem(std::shared_ptr<UIView> view) { setSourceView(std::move(view)); }
    void setSourceItem(std::shared_ptr<UIBarButtonItem> item) { setBarButtonItem(std::move(item)); }
    [[nodiscard]] UIPopoverArrowDirection permittedArrowDirections() const { return _permittedDirections; }
    void setPermittedArrowDirections(UIPopoverArrowDirection directions);
    [[nodiscard]] UIPopoverArrowDirection arrowDirection() const { return _arrowDirection; }
    [[nodiscard]] bool canOverlapSourceViewRect() const { return _canOverlapSource; }
    void setCanOverlapSourceViewRect(bool value);
    [[nodiscard]] UIEdgeInsets popoverLayoutMargins() const { return _margins; }
    void setPopoverLayoutMargins(UIEdgeInsets margins);
    [[nodiscard]] std::optional<UIColor> backgroundColor() const { return _background; }
    void setBackgroundColor(std::optional<UIColor> color);
    [[nodiscard]] const std::vector<std::shared_ptr<UIView>>& passthroughViews() const { return _passthroughViews; }
    void setPassthroughViews(std::vector<std::shared_ptr<UIView>> views);
    [[nodiscard]] std::shared_ptr<UISheetPresentationController> adaptiveSheetPresentationController();

    [[nodiscard]] UIModalPresentationStyle adaptivePresentationStyle(
        const std::shared_ptr<UITraitCollection>& traits) override;
    [[nodiscard]] NXRect frameOfPresentedViewInContainerView() const override;
    void containerViewDidLayoutSubviews() override;
    void presentationTransitionWillBegin() override;
    void presentationTransitionDidEnd(bool completed) override;
    void dismissalTransitionDidEnd(bool completed) override;

protected:
    virtual void layoutPopoverBackground(UIView& root, UIColor color, bool hasGlassSource);

private:
    friend class Internal::PresentationViewAccess;
    void setNeedsLayout();
    void removeChrome();
    std::shared_ptr<UIView> _sourceView;
    std::shared_ptr<UIBarButtonItem> _barButtonItem;
    NXRect _sourceRect = NXRect::null;
    std::shared_ptr<UISheetPresentationController> _adaptiveSheet;
    std::vector<std::shared_ptr<UIView>> _passthroughViews;
    std::shared_ptr<UIView> _shield;
    std::shared_ptr<CAShapeLayer> _arrow;
    UIPopoverArrowDirection _permittedDirections = UIPopoverArrowDirection::any;
    mutable UIPopoverArrowDirection _arrowDirection = UIPopoverArrowDirection::unknown;
    mutable NXPoint _arrowTip;
    mutable std::optional<NXRect> _lastSourceFrame;
    mutable std::weak_ptr<UIView> _transitionSource;
    mutable NXRect _transitionAnchor = NXRect::null;
    bool _canOverlapSource = false;
    UIEdgeInsets _margins{10, 10, 10, 10};
    std::optional<UIColor> _background;
    std::optional<UIColor> _originalBackground;
    NXFloat _originalCorner = 0;
    CALayerCornerCurve _originalCurve = CALayerCornerCurve::circular;
    bool _originalClips = false;
};

} // namespace NXKit
