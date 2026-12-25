#include "RenderPerformance.hpp"
#include "FocusGeometry.hpp"
#include <UIScrollView.h>
#include <tuple>
#include <UIView.h>
#include <UIViewController.h>
#include "ViewControllerContentScrollAccess.hpp"
#include <UIWindow.h>
#include <DispatchQueue.h>
#include <CASpringAnimationPrototype.h>
#include <CATransaction.h>
#include <UIGestureRecognizer.h>
#include <UINib.h>
#include <tools/IBTools.h>

#include <utility>
#include <cmath>

using namespace NXKit;

std::shared_ptr<UIView> UIView::instantiateFromXib(tinyxml2::XMLElement* element, std::map<std::string, std::shared_ptr<UIView>>* idStorage) {
    auto name = element->Name();
    auto view = UINib::xibViewsRegister[name]();
    view->setAutolayoutEnabled(true);
    view->applyXMLAttributes(element, idStorage);

    for (tinyxml2::XMLElement* child = element->FirstChildElement(); child != nullptr; child = child->NextSiblingElement()) {
        auto subview = instantiateFromXib(child, idStorage);
        view->addSubview(subview);
    }

    return view;
}

void UIView::applyXMLAttributes(tinyxml2::XMLElement* element, std::map<std::string, std::shared_ptr<UIView>>* parsingIdStorage) {
    if (!element)
        return;

    for (const tinyxml2::XMLAttribute* attribute = element->FirstAttribute(); attribute != nullptr; attribute = attribute->Next())
    {
        std::string name  = attribute->Name();
        std::string value = std::string(attribute->Value());

        if (name == "id") {
            tag = value;
            if (!parsingIdStorage) continue;
            parsingIdStorage->insert(std::pair<std::string, std::shared_ptr<UIView>>(value, shared_from_this()));
            continue;
        }

        if (!this->applyXMLAttribute(name, value)) {
            printf("Error XML attribute parsing Name: %s with Value%s\n", name.c_str(), value.c_str());
            //            this->printXMLAttributeErrorMessage(element, name, value);
        }
    }
}

bool UIView::applyXMLAttribute(const std::string& name, const std::string& value) {
    if (name == "cornerConfiguration") {
        if (value == "containerConcentric") setCornerConfiguration(UICornerConfiguration::corners(UICornerRadius::containerConcentric()));
        else if (value == "capsule") setCornerConfiguration(UICornerConfiguration::capsule());
        else if (const auto radius=valueToFloat(value); radius && std::isfinite(*radius) && *radius>=0)
            setCornerConfiguration(UICornerConfiguration::corners(UICornerRadius::fixed(*radius)));
        else return false;
        return true;
    }
    if (name == "cornerCurve") {
        if (value == "continuous") _layer->setCornerCurve(CALayerCornerCurve::continuous);
        else if (value == "circular") _layer->setCornerCurve(CALayerCornerCurve::circular);
        else return false;
        return true;
    }
    REGISTER_XIB_ATTRIBUTE(contentMode, valueToContentMode, setContentMode)
    REGISTER_XIB_ATTRIBUTE(clipsToBounds, valueToBool, setClipsToBounds)
    REGISTER_XIB_ATTRIBUTE(positionType, valueToPositionType, _yoga->setPositionType)
//    REGISTER_XIB_ATTRIBUTE(isTransparentTouch, valueToBool, setTransparentTouch)
    REGISTER_XIB_ATTRIBUTE(preservesSuperviewLayoutMargins, valueToBool, setPreservesSuperviewLayoutMargins)

    REGISTER_XIB_ATTRIBUTE(cornerRadius, valueToFloat, layer()->setCornerRadius)
    REGISTER_XIB_ATTRIBUTE(backgroundColor, valueToColor, setBackgroundColor)
    REGISTER_XIB_ATTRIBUTE(tintColor, valueToColor, setTintColor)
    REGISTER_XIB_ATTRIBUTE(alpha, valueToFloat, setAlpha)

    REGISTER_XIB_ATTRIBUTE(left, valueToMetric, _yoga->setLeft)
    REGISTER_XIB_ATTRIBUTE(top, valueToMetric, _yoga->setTop)
    REGISTER_XIB_ATTRIBUTE(right, valueToMetric, _yoga->setRight)
    REGISTER_XIB_ATTRIBUTE(bottom, valueToMetric, _yoga->setBottom)
    REGISTER_XIB_ATTRIBUTE(width, valueToMetric, _yoga->setWidth)
    REGISTER_XIB_ATTRIBUTE(height, valueToMetric, _yoga->setHeight)
    REGISTER_XIB_ATTRIBUTE(direction, valueToDirection, _yoga->setDirection)
    REGISTER_XIB_ATTRIBUTE(flexDirection, valueToFlexDirection, _yoga->setFlexDirection)
    REGISTER_XIB_ATTRIBUTE(grow, valueToFloat, _yoga->setFlexGrow)
    REGISTER_XIB_ATTRIBUTE(shrink, valueToFloat, _yoga->setFlexShrink)
    REGISTER_XIB_ATTRIBUTE(wrap, valueToWrap, _yoga->setFlexWrap)
    REGISTER_XIB_ATTRIBUTE(justifyContent, valueToJustify, _yoga->setJustifyContent)
    REGISTER_XIB_ATTRIBUTE(alignItems, valueToAlign, _yoga->setAlignItems)
    REGISTER_XIB_ATTRIBUTE(alignSelf, valueToAlign, _yoga->setAlignSelf)
    REGISTER_XIB_ATTRIBUTE(alignContent, valueToAlign, _yoga->setAlignContent)
    REGISTER_XIB_ATTRIBUTE(aspectRatio, valueToFloat, _yoga->setAspectRatio)
    REGISTER_XIB_ATTRIBUTE(gap, valueToFloat, _yoga->setAllGap)

    REGISTER_XIB_EDGE_ATTRIBUTE(padding, valueToMetric, _yoga->setPadding)
    REGISTER_XIB_EDGE_ATTRIBUTE(margin, valueToMetric, _yoga->setMargin)

//    REGISTER_XIB_ATTRIBUTE(topEdgeRespects, valueToEdgeRespects, setTopEdgeRespects)
//    REGISTER_XIB_ATTRIBUTE(leftEdgeRespects, valueToEdgeRespects, setLeftEdgeRespects)
//    REGISTER_XIB_ATTRIBUTE(rightEdgeRespects, valueToEdgeRespects, setRightEdgeRespects)
//    REGISTER_XIB_ATTRIBUTE(bottomEdgeRespects, valueToEdgeRespects, setBottomEdgeRespects)

    return false;
}

UIView::UIView(NXRect frame, std::shared_ptr<CALayer> layer) {
    _yoga = new_shared<YGLayout>(shared_from_this());
//    _yoga->setEnabled(true);

    _layer = std::move(layer);
    _layer->delegate = weak_from_this();
    setFrame(frame);
}

std::shared_ptr<UIResponder> UIView::next() {
    if (!_parentController.expired()) return _parentController.lock();
    if (!_superview.expired()) return _superview.lock();
    return nullptr;
}

void UIView::setFrame(NXRect frame) {
    if (this->frame().size != frame.size) {
        setNeedsDisplay();
        setNeedsLayout();
        updateSafeAreaInsetsInChilds();
    }
    const auto previousFrame=this->frame();
    _layer->setFrame(frame);
    updateFocusOutline();
    if(previousFrame!=frame&&_preservesSuperviewLayoutMargins)setNeedsUpdateLayoutMargins();
    updateCornerConfigurationTree();
    setNeedsUpdateSafeAreaInsets();
}

void UIView::setBounds(NXRect bounds) {
    if (this->bounds().size != bounds.size) {
        setNeedsDisplay();
        setNeedsLayout();
        setNeedsUpdateSafeAreaInsets();
        updateSafeAreaInsetsInChilds();
    }
    const auto changedOrigin=this->bounds().origin!=bounds.origin;
    _layer->setBounds(bounds);
    updateFocusOutline();
    if (changedOrigin) {
        updateSafeAreaInsetsInChilds();
        for (const auto& child : _subviews)
            if (child->_preservesSuperviewLayoutMargins) child->setNeedsUpdateLayoutMargins();
    }
    updateCornerConfigurationTree();
}

void UIView::setHidden(bool hidden) {
    if (isHidden()==hidden) return;
    _layer->setHidden(hidden);
    if (auto parent = superview().lock()) parent->setNeedsLayout();
    _yoga->setIncludedInLayout(!hidden);
    if (hidden) interactionDidBecomeUnavailable();
}

void UIView::setAlpha(NXFloat value) {
    const auto previous=alpha();
    _layer->setOpacity(value);
    if (previous>=.01f && value<.01f) interactionDidBecomeUnavailable();
}

void UIView::setUserInteractionEnabled(bool enabled) {
    if (_isUserInteractionEnabled==enabled) return;
    _isUserInteractionEnabled=enabled;
    if (!enabled) interactionDidBecomeUnavailable();
}

void UIView::interactionDidBecomeUnavailable() {
    if (const auto owner = window()) owner->invalidateResponderTouchesForView(this);
    UIGestureRecognizer::beginEventDispatch();
    try {
        const auto recognizers = _gestureRecognizers;
        for (const auto& recognizer : recognizers)
            if (recognizer && recognizer->_view.lock().get() == this) recognizer->cancelForUnavailableView();
        const auto children=_subviews;
        for (const auto& child:children)
            if (child->_superview.lock().get()==this) child->interactionDidBecomeUnavailable();
    } catch (...) {
        UIGestureRecognizer::endEventDispatch();
        throw;
    }
    UIGestureRecognizer::endEventDispatch();
}

void UIView::setCenter(NXPoint position) {
    auto frame = this->frame();
    frame.setMidX(position.x);
    frame.setMidY(position.y);
    setFrame(frame);
}

NXPoint UIView::center() const {
    auto frame = this->frame();
    return { frame.midX(), frame.midY() };
}

void UIView::setInsetsLayoutMarginsFromSafeArea(bool insetsLayoutMarginsFromSafeArea) {
    if (_insetsLayoutMarginsFromSafeArea == insetsLayoutMarginsFromSafeArea) return;
    _insetsLayoutMarginsFromSafeArea = insetsLayoutMarginsFromSafeArea;
    setNeedsUpdateLayoutMargins();
    setNeedsLayout();
}

void UIView::setPreservesSuperviewLayoutMargins(bool preservesSuperviewLayoutMargins) {
    if (_preservesSuperviewLayoutMargins == preservesSuperviewLayoutMargins) return;
    _preservesSuperviewLayoutMargins = preservesSuperviewLayoutMargins;
    setNeedsUpdateLayoutMargins();
    setNeedsLayout();
}

UIEdgeInsets UIView::layoutMargins() {
    // A parent can resize a child and read its margins in the same layout
    // callback, before the traversal has reached that child.
    updateSafeAreaInsetsIfNeeded();
    updateLayoutMarginIfNeeded();
    return _calculatedLayoutMargins;
}

void UIView::setLayoutMargins(UIEdgeInsets layoutMargins) {
    if (_layoutMargins == layoutMargins) return;
    _layoutMargins = layoutMargins;
    setNeedsUpdateLayoutMargins();
    setNeedsLayout();
}

void UIView::setSafeAreaInsets(UIEdgeInsets safeAreaInsets) {
    if (_safeAreaInsets == safeAreaInsets) return;
    _safeAreaInsets = safeAreaInsets;
    setNeedsUpdateLayoutMargins();
    updateSafeAreaInsetsInChilds();
    safeAreaInsetsDidChange();
    if (auto parentController = _parentController.lock()) {
        parentController->viewSafeAreaInsetsDidChange();
    }
    setNeedsLayout();
}

void UIView::updateSafeAreaInsetsInChilds() {
    for (auto& subview: _subviews) {
        subview->setNeedsUpdateSafeAreaInsets();
    }
    if (_mask) {
        _mask->setNeedsUpdateSafeAreaInsets();
    }
}

void UIView::updateAncestorSafeAreaInsetsIfNeeded() {
    if (const auto parent = _superview.lock()) {
        parent->updateAncestorSafeAreaInsetsIfNeeded();
        parent->updateSafeAreaInsetsIfNeeded();
    }
}

void UIView::updateSafeAreaInsetsIfNeeded() {
    if (_needsUpdateSafeAreaInsets) {
        _needsUpdateSafeAreaInsets = false;
        updateSafeAreaInsets();
    }
}

void UIView::updateSafeAreaInsets() {
    if (_presentationSafeAreaInsets) {
        auto insets = *_presentationSafeAreaInsets;
        if (auto controller = _parentController.lock()) {
            insets += controller->additionalSafeAreaInsets();
            insets += controller->_containerSafeAreaInsets;
        }
        setSafeAreaInsets(insets);
        return;
    }

    if (_superview.expired()) {
        if (shared_from_base<UIWindow>() != nullptr) return;
        else return setSafeAreaInsets(UIEdgeInsets::zero);
    }

    const auto parent = _superview.lock();
    const auto parentSafeArea = parent->_safeAreaInsets;
    const auto parentBounds = parent->bounds();
    const auto frame = this->frame();
    auto newSafeArea = UIEdgeInsets(
        fmaxf(0, parentSafeArea.top - fmaxf(0, frame.minY() - parentBounds.minY())),
        fmaxf(0, parentSafeArea.left - fmaxf(0, frame.minX() - parentBounds.minX())),
        fmaxf(0, parentSafeArea.bottom - fmaxf(0, parentBounds.maxY() - frame.maxY())),
        fmaxf(0, parentSafeArea.right - fmaxf(0, parentBounds.maxX() - frame.maxX())));

    if (!_parentController.expired()) {
        newSafeArea += _parentController.lock()->additionalSafeAreaInsets();
        newSafeArea += _parentController.lock()->_containerSafeAreaInsets;
    }

    setSafeAreaInsets(newSafeArea);
}

void UIView::updateLayoutMarginIfNeeded() {
    if (_needsUpdateLayoutMargins) {
        _needsUpdateLayoutMargins = false;
        updateLayoutMargin();
    }
}

void UIView::updateLayoutMargin() {
    auto margins = _layoutMargins;

    // Own margins are measured inward from the safe-area boundary. Inherited
    // margins are minimum edge distances in the parent's coordinate system.
    if (_insetsLayoutMarginsFromSafeArea) margins += _safeAreaInsets;
    if (_preservesSuperviewLayoutMargins) if (const auto parent=superview().lock()) {
        const auto inherited=parent->layoutMargins();const auto p=parent->bounds();const auto f=frame();
        margins.top=std::max(margins.top,inherited.top+p.minY()-f.minY());
        margins.left=std::max(margins.left,inherited.left+p.minX()-f.minX());
        margins.bottom=std::max(margins.bottom,f.maxY()-p.maxY()+inherited.bottom);
        margins.right=std::max(margins.right,f.maxX()-p.maxX()+inherited.right);
    }

    if (!_parentController.expired() && _parentController.lock()->viewRespectsSystemMinimumLayoutMargins()) {
        auto minMargins = _parentController.lock()->systemMinimumLayoutMargins();
        margins = UIEdgeInsets(fmaxf(margins.top, minMargins.top),
                               fmaxf(margins.left, minMargins.left),
                               fmaxf(margins.bottom, minMargins.bottom),
                               fmaxf(margins.right, minMargins.right));
    }

    if (_calculatedLayoutMargins != margins) {
        _calculatedLayoutMargins = margins;
        setNeedsLayout();
        for (const auto& child : _subviews) {
            if (child->_preservesSuperviewLayoutMargins) child->setNeedsUpdateLayoutMargins();
        }
        layoutMarginsDidChange();
        if (auto parentController = _parentController.lock()) {
            parentController->viewLayoutMarginsDidChange();
        }
    }
}

void UIView::addGestureRecognizer(const std::shared_ptr<UIGestureRecognizer>& gestureRecognizer) {
    if (!gestureRecognizer) throw std::invalid_argument("Gesture recognizer cannot be null");
    if (gestureRecognizer->_view.lock().get() == this) return;
    if (const auto previous = gestureRecognizer->_view.lock()) {
        previous->removeGestureRecognizer(gestureRecognizer);
        // Cancellation can call application code. Its later attachment wins
        // over the outer request, including reattachment to this same view.
        if (!gestureRecognizer->_view.expired()) return;
    }
    gestureRecognizer->_view = weak_from_this();
    _gestureRecognizers.push_back(gestureRecognizer);
}

void UIView::removeGestureRecognizer(const std::shared_ptr<UIGestureRecognizer>& gestureRecognizer) {
    if (!gestureRecognizer || gestureRecognizer->_view.lock().get() != this) return;
    std::erase(_gestureRecognizers, gestureRecognizer);
    gestureRecognizer->_view.reset();
    gestureRecognizer->cancelForUnavailableView();
}

void UIView::addSubview(const std::shared_ptr<UIView>& view) {
    setNeedsLayout();
    view->removeFromSuperview();

    _layer->addSublayer(view->_layer);
    _subviews.push_back(view);
    view->setSuperview(this->shared_from_this());

    view->setNeedsUpdateSafeAreaInsets();
}

std::shared_ptr<UIWindow> UIView::window() {
    if (!_superview.expired()) return _superview.lock()->window();
    return nullptr;
}

void UIView::setSuperview(const std::shared_ptr<UIView>& superview) {
    const auto previousTraitCollection = _traitCollection;
    if (!superview && !_superview.expired())
        if (const auto owner = window()) owner->invalidateResponderTouchesForView(this);
    _superview = superview;
    if (!superview) interactionDidBecomeUnavailable();
    updateCornerConfigurationTree();

    if (superview) {
        // Controller roots inherit through their controller, which may carry a
        // parent-owned child override. Attaching to a container's ordinary host
        // view must not erase that override before the next trait update.
        const auto controller = _parentController.lock();
        _traitCollection = controller && controller->traitCollection()
            ? controller->traitCollection() : superview->traitsForSubviews();
        traitCollectionDidChange(previousTraitCollection);
    }

    if (!_tintColor.has_value())
        tintColorDidChange();
    if (_superview.lock()==superview) didMoveToSuperview();
}

void UIView::insertSubviewAt(const std::shared_ptr<UIView>& view, int index) {
    setNeedsLayout();
    view->removeFromSuperview();

    _layer->insertSublayerAt(view->_layer, index);
    _subviews.insert(_subviews.begin() + index, view);
    view->setSuperview(this->shared_from_this());
    view->setNeedsUpdateSafeAreaInsets();
}

void UIView::insertSubviewBelow(const std::shared_ptr<UIView>& view, const std::shared_ptr<UIView>& belowSubview) {
    auto itr = std::find(subviews().cbegin(), subviews().cend(), belowSubview);
    if (itr == subviews().cend()) { return; }

    setNeedsLayout();
    view->removeFromSuperview();

    _layer->insertSublayerBelow(view->_layer, belowSubview->layer());
    _subviews.insert(itr, view);
    view->setSuperview(this->shared_from_this());
    view->setNeedsUpdateSafeAreaInsets();
}

void UIView::removeFromSuperview() {
    const auto self = shared_from_this();
    auto superview = this->_superview.lock();
    if (!superview) return;

    if (superview->_mask.get() != this) superview->willRemoveSubview(self);

    // Yoga retains its own parent/child tree between layout passes. Detach the
    // node immediately when the UIView hierarchy changes so that a view can be
    // reparented before the next layout without still belonging to its former
    // Yoga owner.
    if (const auto yogaOwner = YGNodeGetOwner(_yoga->_node)) {
        YGNodeRemoveChild(yogaOwner, _yoga->_node);
    }

    if (superview->_mask.get() == this) {
        superview->_layer->setMask(nullptr);
        superview->_mask = nullptr;
    } else {
        _layer->removeFromSuperlayer();
        superview->_subviews.erase(std::remove(superview->_subviews.begin(), superview->_subviews.end(), self), superview->_subviews.end());
    }
    this->setSuperview(nullptr);
    superview->setNeedsLayout();
}

void UIView::drawAndLayoutTreeIfNeeded() {
    layoutTreeIfNeeded(false);
    displayTreeIfNeeded();
}

void UIView::displayTreeIfNeeded() {
    if (Internal::RenderPerformance::current) ++Internal::RenderPerformance::current->views;
    auto visibleLayer = layer()->presentationOrSelf();

    if (visibleLayer->isHidden() || visibleLayer->opacity() < 0.01f) { return; }

    // Clean views still visit descendants (which may invalidate themselves),
    // but need no drawing environment. Copying dynamic UIColor functions and
    // resolving inherited tints here used to dominate clean-frame CPU work.
    const bool redrawContents = _contentMode == UIViewContentMode::redraw
        && visibleLayer->contents()
        && ((visibleLayer->contents()->size() / visibleLayer->contentsScale()) != visibleLayer->bounds().size
            || visibleLayer->scaleModifier() != layer()->scaleModifier());
    if (redrawContents) setNeedsDisplay();
    if (visibleLayer->_needsDisplay || _needsDisplay) {
        const auto previousTraits = UITraitCollection::current();
        const auto previousTint = UIColor::_currentTint;
        const auto traits = traitCollection();
        const auto tint = tintColor();
        struct Restore {
            std::shared_ptr<UITraitCollection> traits;
            UIColor tint;
            ~Restore() { UITraitCollection::setCurrent(traits); UIColor::_currentTint = tint; }
        } restore{previousTraits, previousTint};
        if (traits) UITraitCollection::setCurrent(traits);
        UIColor::_currentTint = tint;
        if (visibleLayer->_needsDisplay) {
            visibleLayer->_needsDisplay = false;
            visibleLayer->display();
        }
        // A layer delegate may change the current drawing environment.
        if (traits) UITraitCollection::setCurrent(traits);
        UIColor::_currentTint = tint;
        if (_needsDisplay) {
            _needsDisplay = false;
            draw();
        }
    }

    const auto subviews = _subviews;
    for (const auto& subview: subviews) {
        if (subview->_superview.lock().get() == this)
            subview->displayTreeIfNeeded();
    }
    if (_mask) {
        _mask->displayTreeIfNeeded();
    }

}

void UIView::setMask(const std::shared_ptr<UIView>& mask) {
    if (_mask == mask || mask.get() == this) return;

    // Reject an ancestor as a mask because that would create a view/layer cycle.
    if (mask && isDescendantOf(mask)) return;

    if (_mask) {
        _layer->setMask(nullptr);
        _mask->setSuperview(nullptr);
        _mask->setNeedsUpdateSafeAreaInsets();
        _mask = nullptr;
    }

    if (mask) {
        mask->removeFromSuperview();
        _mask = mask;
        _layer->setMask(_mask->_layer);
        mask->setSuperview(shared_from_this());
        mask->setNeedsUpdateSafeAreaInsets();
    }

    setNeedsLayout();
}

void UIView::setContentMode(UIViewContentMode mode) {
    if (_contentMode == mode) return;
    _contentMode = mode;
    switch (mode) {
        case UIViewContentMode::scaleToFill:
            _layer->setContentsGravity(CALayerContentsGravity::resize);
            break;
        case UIViewContentMode::scaleAspectFit:
            _layer->setContentsGravity(CALayerContentsGravity::resizeAspect);
            break;
        case UIViewContentMode::scaleAspectFill:
            _layer->setContentsGravity(CALayerContentsGravity::resizeAspectFill);
            break;
        case UIViewContentMode::redraw:
            _layer->setContentsGravity(CALayerContentsGravity::resize);
            break;
        case UIViewContentMode::center:
            _layer->setContentsGravity(CALayerContentsGravity::center);
            break;
        case UIViewContentMode::top:
            _layer->setContentsGravity(CALayerContentsGravity::top);
            break;
        case UIViewContentMode::bottom:
            _layer->setContentsGravity(CALayerContentsGravity::bottom);
            break;
        case UIViewContentMode::left:
            _layer->setContentsGravity(CALayerContentsGravity::left);
            break;
        case UIViewContentMode::right:
            _layer->setContentsGravity(CALayerContentsGravity::right);
            break;
        case UIViewContentMode::topLeft:
            _layer->setContentsGravity(CALayerContentsGravity::topLeft);
            break;
        case UIViewContentMode::topRight:
            _layer->setContentsGravity(CALayerContentsGravity::topRight);
            break;
        case UIViewContentMode::bottomLeft:
            _layer->setContentsGravity(CALayerContentsGravity::bottomLeft);
            break;
        case UIViewContentMode::bottomRight:
            _layer->setContentsGravity(CALayerContentsGravity::bottomRight);
            break;
    }
}

void UIView::setTintColor(std::optional<UIColor> tintColor) {
    // UIColor::tint means inherit. Store it like a cleared override so
    // reparenting and ancestor tint changes also refresh configured controls.
    if (tintColor == UIColor::tint) tintColor.reset();
    if (_tintColor == tintColor) return;
    _tintColor = std::move(tintColor);
    tintColorDidChange();
}

UIColor UIView::tintColor() const {
    if (_tintColor) return *_tintColor;
    if (const auto parent = _superview.lock()) return parent->tintColor();
    return UIColor::systemBlue;
}

void UIView::tintColorDidChange() {
    setNeedsDisplay();
    for (const auto& child : subviews()) {
        if (!child->_tintColor.has_value())
            child->tintColorDidChange();
    }
    if (_mask && !_mask->_tintColor.has_value()) {
        _mask->tintColorDidChange();
    }
}

// MARK: - Touch
NXPoint UIView::convertFromView(NXPoint point, const std::shared_ptr<UIView>& fromView) {
    if (!fromView) return point;
    return fromView->convertToView(point, shared_from_this());
}

NXPoint UIView::convertToView(NXPoint point, const std::shared_ptr<UIView>& toView) const {
    NXPoint selfAbsoluteOrigin;
    NXPoint otherAbsoluteOrigin;

    const UIView* current = this;
    while (current) {
        if (current == toView.get()) {
            return point + selfAbsoluteOrigin;
        }
        selfAbsoluteOrigin += current->frame().origin;
        selfAbsoluteOrigin -= current->bounds().origin;
        auto superview = current->_superview.lock();
        if (!superview) break;

        current = superview.get();
    }

    current = toView.get();
    while (current) {
        otherAbsoluteOrigin += current->frame().origin;
        otherAbsoluteOrigin -= current->bounds().origin;
        auto superview = current->_superview.lock();
        if (!superview) break;

        current = superview.get();
    }

    NXPoint originDifference = otherAbsoluteOrigin - selfAbsoluteOrigin;
    return point - originDifference;
}

std::shared_ptr<UIView> UIView::hitTest(NXPoint point, UIEvent* withEvent) {
    if (isHidden() || _layer->_presentationSourceUses || !_isUserInteractionEnabled ||
        alpha() < 0.01 || !anyCurrentlyRunningAnimationsAllowUserInteraction())
        return nullptr;

    if (!this->point(point, withEvent))
        return nullptr;

    auto subviews = _subviews;
    for (int i = (int) subviews.size() - 1; i >= 0; i--) {
        NXPoint convertedPoint = shared_from_this()->convertToView(point, subviews[i]);
        std::shared_ptr<UIView> test = subviews[i]->hitTest(convertedPoint, withEvent);
        if (test) return test;
    }

    return shared_from_this();
}

bool UIView::allowsActionDispatch() const {
    return !isHidden()
        && _isUserInteractionEnabled
        && alpha() >= 0.01
        && anyCurrentlyRunningAnimationsAllowUserInteraction();
}

bool UIView::point(NXPoint insidePoint, UIEvent* withEvent) {
    return bounds().contains(insidePoint);
}

// MARK: - Focus
void UIView::setFocusOutlineVisible(bool visible) {
    if (visible == bool(_focusOutline)) return;
    CATransaction::begin();
    CATransaction::setDisableActions(true);
    if (visible) {
        _focusOutline = new_shared<CALayer>();
        _focusOutline->setZPosition(1000);
        _focusOutline->setBorderWidth(2);
        _focusOutline->setBorderColor(tintColor());
        layer()->addSublayer(_focusOutline);
        updateFocusOutline();
    } else {
        _focusOutline->removeFromSuperlayer();
        _focusOutline.reset();
    }
    CATransaction::commit();
}

void UIView::updateFocusOutline() {
    if (!_focusOutline) return;
    _focusOutline->setFrame(bounds());
    _focusOutline->setCornerRadius(layer()->cornerRadius());
    _focusOutline->setCornerCurve(layer()->cornerCurve());
}

std::shared_ptr<UIFocusEnvironment> UIView::parentFocusEnvironment() {
    return std::dynamic_pointer_cast<UIFocusEnvironment>(next());
}

bool UIView::isFocused() {
    const auto containingWindow = window();
    if (!containingWindow) return false;

    const auto focusSystem = containingWindow->focusSystem();
    if (!focusSystem) return false;

    auto currentFocus = focusSystem->focusedItem();
    if (currentFocus.expired()) return false;

    return currentFocus.lock() == shared_from_base<UIFocusItem>();
}

std::shared_ptr<UIFocusItem> UIView::searchForFocus() {
    if (!Internal::isFocusVisible(*this)) return nullptr;
    for (const auto& preferred : preferredFocusEnvironments()) {
        const auto view = std::dynamic_pointer_cast<UIView>(preferred);
        if (view && view.get() != this && view->isDescendantOf(shared_from_this())) {
            if (auto result = view->searchForFocus()) return result;
        }
    }
    if (canBecomeFocused() && Internal::hasFocusArea(bounds())) return shared_from_this();

    auto children = subviews();
    std::stable_sort(children.begin(), children.end(), [](const auto& a, const auto& b) {
        const auto first = a->frame(), second = b->frame();
        return std::pair{first.minY(), first.minX()} < std::pair{second.minY(), second.minX()};
    });
    for (const auto& child : children) {
        if (auto result = child->searchForFocus()) return result;
    }
    return nullptr;
}

std::shared_ptr<UIFocusItem> UIView::getNextFocusItem(std::shared_ptr<UIView> current, UIFocusHeading heading) {
    if (!current) return nullptr;
    if (heading == UIFocusHeading::next || heading == UIFocusHeading::previous) {
        auto item = std::find(subviews().cbegin(), subviews().cend(), current);
        if (item == subviews().cend()) return nullptr;
        if (heading == UIFocusHeading::next) {
            for (++item; item != subviews().cend(); ++item)
                if (auto result = (*item)->searchForFocus()) return result;
        } else {
            while (item != subviews().cbegin())
                if (auto result = (*--item)->searchForFocus()) return result;
        }
        return nullptr;
    }

    const bool horizontal = heading == UIFocusHeading::left || heading == UIFocusHeading::right;
    if (!horizontal && heading != UIFocusHeading::up && heading != UIFocusHeading::down) return nullptr;
    const bool forward = heading == UIFocusHeading::down || heading == UIFocusHeading::right;
    const auto scope = shared_from_this();
    const auto origin = Internal::focusRect(*current, scope);
    if (!Internal::hasFocusArea(origin)) return nullptr;
    const bool revealInScope = dynamic_cast<UIScrollView*>(this) != nullptr && current != scope;
    const auto primaryStart = [horizontal, forward](NXRect rect) {
        if (horizontal) return forward ? rect.minX() : -rect.maxX();
        return forward ? rect.minY() : -rect.maxY();
    };
    const auto primarySize = [horizontal](NXRect rect) { return horizontal ? rect.width() : rect.height(); };
    const auto crossStart = [horizontal](NXRect rect) { return horizontal ? rect.minY() : rect.minX(); };
    const auto crossSize = [horizontal](NXRect rect) { return horizontal ? rect.height() : rect.width(); };
    const auto originCenter = primaryStart(origin) + primarySize(origin) / 2;
    const auto originCrossCenter = crossStart(origin) + crossSize(origin) / 2;
    std::optional<std::tuple<NXFloat, NXFloat, NXFloat>> bestScore;
    std::shared_ptr<UIView> best;
    const auto consider = [&](const std::shared_ptr<UIView>& destination, bool groupEntry) {
        const auto rect = Internal::clippedFocusRect(*destination, scope, revealInScope);
        if (!Internal::hasFocusArea(rect)) return;
        const auto distance = primaryStart(rect) + primarySize(rect) / 2 - originCenter;
        const auto gap = std::max({crossStart(rect) - crossStart(origin) - crossSize(origin),
                                  crossStart(origin) - crossStart(rect) - crossSize(rect), 0.f});
        // A bar accepts entry across the viewport. Ordinary controls still
        // need to overlap the source's projected footprint.
        if (distance <= .5f || (!groupEntry && gap > .5f)) return;
        const auto crossDistance = groupEntry ? 0.f : std::abs(crossStart(rect) + crossSize(rect) / 2 - originCrossCenter);
        const auto edgeDistance = std::max(0.f, primaryStart(rect) - primaryStart(origin) - primarySize(origin));
        const auto score = std::tuple{std::hypot(edgeDistance, crossDistance), distance, crossDistance};
        if (!bestScore || score < *bestScore) {
            bestScore = score;
            best = destination;
        }
    };
    const auto visit = [&](auto&& recurse, const std::shared_ptr<UIView>& view) -> void {
        if (view->isHidden() || view->alpha() < .01f || !view->isUserInteractionEnabled()) return;
        const bool entering = view != current && !current->isDescendantOf(view);
        if (entering) {
            if (const auto destination = view->preferredFocusForEntry(*current, heading);
                destination && destination->isDescendantOf(view) && destination->canBecomeFocused()
                && Internal::isFocusVisible(*destination)) {
                consider(destination, !horizontal);
                return;
            }
        }
        const auto scroll = std::dynamic_pointer_cast<UIScrollView>(view);
        const bool representsContent = scroll && view->searchForFocus() != scroll;
        if (entering && !representsContent && view->canBecomeFocused()) consider(view, false);
        for (const auto& child : view->subviews()) recurse(recurse, child);
    };
    for (const auto& child : subviews()) visit(visit, child);
    return best;
}

// MARK: - Animations
std::set<std::shared_ptr<CALayer>> UIView::layersWithAnimations;
std::shared_ptr<CABasicAnimationPrototype> UIView::currentAnimationPrototype;

bool UIView::anyCurrentlyRunningAnimationsAllowUserInteraction() const {
    if (layer()->animations.empty()) return true;

    for (auto& animation: layer()->animations) {
        auto animationGroup = animation.second->animationGroup;
        if (animationGroup && (animationGroup->options & UIViewAnimationOptions::allowUserInteraction) == UIViewAnimationOptions::allowUserInteraction) {
            return true;
        }
    }

    return false;
}

namespace {
// An animation block can trigger another one synchronously, including
// when fading a control cancels its highlight. Resume the enclosing
// transaction before checking completion or unwinding a throwing block.
void runAnimationBlock(std::shared_ptr<CABasicAnimationPrototype> prototype,
                       const std::function<void()>& animations) {
    struct Restore {
        std::shared_ptr<CABasicAnimationPrototype> previous;
        ~Restore() { UIView::currentAnimationPrototype = std::move(previous); }
    } restore{std::exchange(UIView::currentAnimationPrototype, std::move(prototype))};
    animations();
}
}

void UIView::animate(double duration, double delay, UIViewAnimationOptions options, const std::function<void()>& animations, std::function<void(bool)> completion) {
    auto group = new_shared<UIViewAnimationGroup>(options, completion);
    runAnimationBlock(new_shared<CABasicAnimationPrototype>(duration, delay, group), animations);
    if (group->completion && group->queuedAnimations == 0) {
        DispatchQueue::main()->async([completion]() { completion(true); });
    }
}

void UIView::animate(double duration, const std::function<void()>& animations, std::function<void(bool)> completion) {
    UIView::animate( duration, 0, UIViewAnimationOptions::none, animations, std::move(completion));
}

void UIView::animate(double duration, double delay, double damping, double initialSpringVelocity, UIViewAnimationOptions options, const std::function<void()>& animations, std::function<void(bool)> completion) {
    auto group = new_shared<UIViewAnimationGroup>(options, completion);
    runAnimationBlock(new_shared<CASpringAnimationPrototype>(duration, delay, damping, initialSpringVelocity, group), animations);
    if (group->completion && group->queuedAnimations == 0) {
        completion(true);
    }
}

int UIView::_performWithoutAnimationTick = 0;
bool UIView::_viewTreeNeedsUpdate = true;

void UIView::performWithoutAnimation(const std::function<void()>& actionsWithoutAnimation) {
    _performWithoutAnimationTick++;
    struct Scope {
        ~Scope() { --UIView::_performWithoutAnimationTick; }
    } scope;
    actionsWithoutAnimation();
}

void UIView::animateIfNeeded(Timer currentTime) {
    auto layersWithAnimationsCopy = layersWithAnimations;
    for (auto& layer: layersWithAnimationsCopy) {
        layer->animateAt(currentTime);
    }
}

int UIView::maximumAnimationFrameRate() {
    for (const auto& event : UIEvent::activeEvents) {
        if (!event->_allTouches.empty())
            return 120;
    }

    int targetFrameRate = 30;
    auto layersWithAnimationsCopy = layersWithAnimations;
    for (auto& layer: layersWithAnimationsCopy) {
        for (auto& animation: layer->animations) {
            auto animationGroup = animation.second->animationGroup;
            if (!animationGroup) continue;

            if ((animationGroup->options & UIViewAnimationOptions::preferredFramesPerSecond30) == UIViewAnimationOptions::preferredFramesPerSecond30) {
                targetFrameRate = std::max(targetFrameRate, 30);
            } else if ((animationGroup->options & UIViewAnimationOptions::preferredFramesPerSecond120) == UIViewAnimationOptions::preferredFramesPerSecond120) {
                targetFrameRate = std::max(targetFrameRate, 120);
            } else {
                targetFrameRate = std::max(targetFrameRate, 60);
            }
        }
    }

    targetFrameRate = std::max(targetFrameRate, CALayer::maxFramerateRequired);
    return targetFrameRate;
}

void UIView::completePendingAnimations() {
    // Completing an animation removes its layer from the live registry and may
    // run callbacks that add animations. Retain this invocation's membership.
    const auto layers = layersWithAnimations;
    for (const auto& layer : layers) {
        timeval now;
        gettimeofday(&now, nullptr);
        layer->animateAt(Timer(timevalInMilliseconds(now) + 1000000000));
    }
}

std::shared_ptr<CABasicAnimation> UIView::actionForKey(std::string event) {
    auto prototype = UIView::currentAnimationPrototype;
    if (!prototype || _performWithoutAnimationTick > 0) { return nullptr; }

    const auto& keyPath = event;
    auto beginFromCurrentState = (prototype->animationGroup->options & UIViewAnimationOptions::beginFromCurrentState) == UIViewAnimationOptions::beginFromCurrentState;

    auto state = beginFromCurrentState ? (_layer->presentationOrSelf()) : _layer;

    auto fromValue = state->value(keyPath);

    if (fromValue.has_value()) {
        return prototype->createAnimation(keyPath, fromValue.value());
    }

    return nullptr;
}

void UIView::updateCurrentEnvironment() {
    if (const auto currentTraitCollection = traitCollection()) {
        UITraitCollection::setCurrent(currentTraitCollection);
    }
    UIColor::_currentTint = tintColor();
}

void UIView::display(std::shared_ptr<CALayer> layer) { }

void UIView::setOverrideUserInterfaceStyle(UIUserInterfaceStyle style) {
    if (style == _overrideUserInterfaceStyle) return;
    if (style != UIUserInterfaceStyle::unspecified &&
        style != UIUserInterfaceStyle::light && style != UIUserInterfaceStyle::dark)
        throw std::invalid_argument("Unknown interface style");
    _overrideUserInterfaceStyle = style;
    if (auto window = shared_from_base<UIWindow>(); window && SkiaCtx::main()) {
        window->updateTraitsFromPlatform();
        return;
    }
    const auto previous = _traitCollection;
    if (auto parent = superview().lock()) _traitCollection = parent->traitsForSubviews();
    else if (auto controller = _parentController.lock()) _traitCollection = controller->traitCollection();
    else _traitCollection = UITraitCollection::current();
    traitCollectionDidChange(previous);
}
void UIView::traitCollectionDidChange(std::shared_ptr<UITraitCollection> previousTraitCollection) {
    if(_overrideUserInterfaceStyle!=UIUserInterfaceStyle::unspecified){auto inherited=_traitCollection?_traitCollection:std::make_shared<UITraitCollection>();_traitCollection=inherited->traitsByApplyingTraits(UITraitCollection::traitCollectionWithUserInterfaceStyle(_overrideUserInterfaceStyle));}
    const auto subviews = _subviews;
    const auto mask = _mask;
    UITraitEnvironment::traitCollectionDidChange(previousTraitCollection);
    setNeedsLayout();
    // Trait callbacks may add/remove/reparent views. Snapshot membership and
    // skip branches that have left this parent before their turn.
    for (const auto& subview : subviews) {
        if (subview->superview().lock().get() != this) continue;
        // Controller-owned roots receive traits through their controllers.
        if (!subview->_parentController.expired()) continue;
        const auto previous = subview->_traitCollection;
        subview->_traitCollection = traitsForSubviews();
        subview->traitCollectionDidChange(previous);
    }
    if (mask && _mask == mask && mask->_parentController.expired()) {
        const auto previous = mask->_traitCollection;
        mask->_traitCollection = _traitCollection;
        mask->traitCollectionDidChange(previous);
    }
}

// MARK: - Layout
bool UIView::isDescendantOf(const std::shared_ptr<UIView>& view) {
    if (view == nullptr) return false;
    auto current = shared_from_this();
    while (current) {
        if (current == view) return true;
        current = current->_superview.lock();
    }
    return false;
}

std::shared_ptr<UIView> UIView::layoutRoot() {
    auto view = shared_from_this();
    while (true) {
        if (view->_yoga->isRoot() || view->superview().expired()) return view;
        view = view->superview().lock();
    }
//    while (view && !view->_yoga->isRoot()) {
//        view = view->superview().lock();
//    }
//    return view;
}

void UIView::setNeedsLayout() {
    _viewTreeNeedsUpdate = true;
//    setNeedsDisplay();

    // Needs to recalculate Yoga from root
    auto layoutRoot = this->layoutRoot();
    if (layoutRoot) layoutRoot->_needsLayout = true;
    _needsLayout = true;
}

void UIView::layoutIfNeeded() {
    if (_isLayingOut) return;
    // Container layout can explicitly visit a descendant before the main
    // layout walk reaches its intermediary views. Resolve their safe areas
    // in hierarchy order before measuring with the new bounds.
    updateAncestorSafeAreaInsetsIfNeeded();
    layoutTreeIfNeeded(true);
}

void UIView::layoutTreeIfNeeded(bool includeHidden, bool resolveRoot) {
    if (_isLayingOut) return;
    if (!includeHidden) {
        const auto visible = layer()->presentationOrSelf();
        if (visible->isHidden() || visible->opacity() < .01f) return;
    }
    if (resolveRoot) {
        const auto root = layoutRoot();
        if (root.get() != this && root->_needsLayout && !root->_isLayingOut) {
            root->layoutTreeIfNeeded(includeHidden);
            return;
        }
    }
    // Geometry setters eagerly update descendants. The layout walk visits
    // those descendants itself, so refresh only this view here; recursively
    // walking the subtree at every node repeats the same work at every depth.
    if (_cornerConfiguration) {
        const auto radii = resolvedCornerRadii();
        if (_layer->_configuredCornerRadii != radii) {
            _layer->setConfiguredCornerRadii(radii);
            setNeedsLayout();
        }
    }
    _isLayingOut = true;
    struct Restore {
        UIView* view;
        ~Restore() { view->_isLayingOut = false; }
    } restore{this};
    // A callback may change Yoga styles, safe areas or already visited views.
    // Finish those changes before drawing. Bound pathological callbacks that
    // unconditionally invalidate themselves; retain their dirty state.
    for (int pass = 0; pass < 8; ++pass) {
        if (_needsLayout || _needsUpdateSafeAreaInsets || _needsUpdateLayoutMargins) {
            const auto previousTraits = UITraitCollection::current();
            const auto previousTint = UIColor::_currentTint;
            struct RestoreEnvironment {
                std::shared_ptr<UITraitCollection> traits;
                UIColor tint;
                ~RestoreEnvironment() { UITraitCollection::setCurrent(traits); UIColor::_currentTint = tint; }
            } environment{previousTraits, previousTint};
            if (const auto traits = traitCollection()) UITraitCollection::setCurrent(traits);
            UIColor::_currentTint = tintColor();
            updateSafeAreaInsetsIfNeeded();
            updateLayoutMarginIfNeeded();
            if (_needsLayout) {
                _needsLayout = false;
                layoutSubviews();
            }
        }
        const auto subviews = _subviews;
        for (const auto& subview : subviews) {
            if (subview->_superview.lock().get() == this)
                subview->layoutTreeIfNeeded(includeHidden, false);
        }
        const auto mask = _mask;
        if (mask && _mask == mask) mask->layoutTreeIfNeeded(includeHidden, false);
        if (!_needsLayout && !_needsUpdateSafeAreaInsets && !_needsUpdateLayoutMargins) break;
    }
}

void UIView::layoutSubviews() {
    if (!_isLayingOut) _needsLayout = false;
    if (!_parentController.expired()) {
        _parentController.lock()->viewWillLayoutSubviews();
    }

//    updateEdgeInsets();
    _yoga->layoutIfNeeded();
//    yoga->applyLayoutPreservingOrigin(true);
    updateSafeAreaInsets();

    if (!_parentController.expired()) {
        const auto controller=_parentController.lock();
        controller->viewDidLayoutSubviews();
        Internal::ViewControllerContentScrollAccess::changed(*controller);
    }
}

NXSize UIView::sizeThatFits(NXSize size) {
    // Apple's implementation returns current view's bounds().size
    // But in case we use Yoga's autolayout it will be better to replace it
    // with zero Size value, to allow Yoga to work properly
    return NXSize();
//    return bounds().size;
}

void UIView::sizeToFit() {
    NXRect bounds;
    if (!superview().expired()) {
        bounds = this->superview().lock()->bounds();
    } else {
        bounds = this->bounds();
    }
    
    bounds.size = sizeThatFits(bounds.size);
    setBounds(bounds);
}

void UIView::invalidateIntrinsicContentSize() {
    if (_yoga && YGNodeHasMeasureFunc(_yoga->_node)) {
        YGNodeMarkDirty(_yoga->_node);
    }
    setNeedsLayout();
}

// MARK: - Yoga layout
void UIView::configureLayout(const std::function<void(std::shared_ptr<YGLayout>)>& block) {
    _yoga->setEnabled(true);
    block(_yoga);
}

namespace NXKit {
bool UIView::endEditing(bool force){
    auto responder=UIResponder::currentFirstResponder();auto field=std::dynamic_pointer_cast<UIView>(responder);
    if(!field||(field.get()!=this&&!field->isDescendantOf(shared_from_this())))return false;
    return field->resignFirstResponder();
}
}
