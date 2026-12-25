#include "MenuPresentation.hpp"
#include <UISelectionFeedbackGenerator.h>

#include "GlassMorphAnimation.hpp"
#include "BackdropInteractionAccess.hpp"
#include "CABackdropEffectLayer.hpp"
#include "CAGlassContainerLayer.hpp"
#include "ForegroundBlurView.hpp"
#include "LayerCornerGeometry.hpp"
#include "LayerForegroundPortal.hpp"
#include "PreferredZoomTransition.hpp"
#include "PresentationViewAccess.hpp"
#include "TVFocusAppearance.hpp"
#include <BackdropEffectView.h>
#include <GlassContainerView.h>
#include <CADisplayLink.h>
#include <DispatchQueue.h>
#include <UIActivityIndicatorView.h>
#include <UIButton.h>
#include <UIEvent.h>
#include <UIImageView.h>
#include <UIMenu.h>
#include <UIPress.h>
#include <UIScrollView.h>
#include <UITouch.h>
#include <UIToolbar.h>
#include <UIWindow.h>
#include "include/core/SkCanvas.h"
#include "include/effects/SkImageFilters.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace NXKit::Internal {
namespace {

template <typename Options>
bool has(Options value, Options flag) {
    return static_cast<std::uint32_t>(value & flag) != 0;
}

constexpr NXFloat menuWidth = 250;
constexpr NXFloat maximumMenuHeight = 520;
constexpr NXFloat rowHeight = 42;
constexpr NXFloat menuPadding = 10;
constexpr NXFloat menuRadius = 32;
constexpr NXFloat screenMargin = 10;
constexpr NXFloat rowIconCenter = 40;
constexpr NXFloat rowIconLimit = 25;
constexpr NXFloat rowIconTitleInset = 64;
constexpr NXFloat rowTextInset = 28;
constexpr NXFloat rowStateColumnWidth = 15;
constexpr NXFloat groupSpacing = 21;
constexpr NXFloat submenuStackOffset = 7;

NXFloat panelRadius(NXSize size) {
    return std::min({menuRadius, size.width * .5f, size.height * .5f});
}

std::shared_ptr<BackdropEffectView> makeMenuMaterial(bool trailing) {
    UIGlassEffect effect;
    effect.setInteractive(true);
    auto material = new_shared<BackdropEffectView>(effect);
    material->setUserInteractionEnabled(false);
    BackdropInteractionAccess::setControlManaged(*material, true);
    BackdropInteractionAccess::useMenuPanelInteraction(*material, trailing);
    return material;
}

class MenuMaterialContainer final : public GlassContainerView {
public:
    using GlassContainerView::GlassContainerView;
    std::shared_ptr<UIView> hitTest(NXPoint, UIEvent*) override { return nullptr; }
};

class MenuGlassOverlayLayer final : public CALayer {
public:
    MenuGlassOverlayLayer() = default;
    explicit MenuGlassOverlayLayer(MenuGlassOverlayLayer* other)
        : CALayer(other), _container(other->_container), _origin(other->_origin), _buttonInk(other->_buttonInk),
          _buttonInkClip(other->_buttonInkClip), _buttonInkBlur(other->_buttonInkBlur),
          _buttonInkOpacity(other->_buttonInkOpacity) {}
    std::shared_ptr<CALayer> copy() override { return new_shared<MenuGlassOverlayLayer>(this); }

    void setContainer(const std::shared_ptr<CAGlassContainerLayer>& container, NXPoint origin = {}) {
        _container = container;
        _origin = origin;
        if (const auto active = std::static_pointer_cast<MenuGlassOverlayLayer>(presentation())) {
            active->_container = container;
            active->_origin = origin;
        }
        setNeedsDisplay();
    }

    void setButtonInk(const std::shared_ptr<CALayer>& source) {
        _buttonInk = source ? LayerForegroundPortal::attach(source, shared_from_this()) : nullptr;
        if (const auto active = std::static_pointer_cast<MenuGlassOverlayLayer>(presentation()))
            active->_buttonInk = _buttonInk;
        setNeedsDisplay();
    }

    void setButtonInkShape(const SkPath& clip, NXFloat blur, NXFloat opacity) {
        _buttonInkClip = clip;
        _buttonInkBlur = blur;
        _buttonInkOpacity = opacity;
        if (const auto active = std::static_pointer_cast<MenuGlassOverlayLayer>(presentation())) {
            active->_buttonInkClip = clip;
            active->_buttonInkBlur = blur;
            active->_buttonInkOpacity = opacity;
        }
        setNeedsDisplay();
    }

    void draw(SkCanvas* canvas) override {
        if (const auto container = _container.lock()) drawGlassPresentationPair(canvas, *container, _origin);
        if (_buttonInk && _buttonInkOpacity > 0) {
            SkAutoCanvasRestore restore(canvas, true);
            if (!_buttonInkClip.isEmpty()) canvas->clipPath(_buttonInkClip, true);
            if (_buttonInkBlur > .01f || _buttonInkOpacity < 1.f) {
                SkPaint paint;
                paint.setAlphaf(_buttonInkOpacity);
                if (_buttonInkBlur > .01f)
                    paint.setImageFilter(SkImageFilters::Blur(_buttonInkBlur, _buttonInkBlur, nullptr));
                const auto bounds = _buttonInkClip.getBounds();
                canvas->saveLayer(&bounds, &paint);
            }
            _buttonInk->draw(canvas);
        }
    }

private:
    std::weak_ptr<CAGlassContainerLayer> _container;
    NXPoint _origin;
    std::shared_ptr<LayerForegroundPortal> _buttonInk;
    SkPath _buttonInkClip;
    NXFloat _buttonInkBlur = 0;
    NXFloat _buttonInkOpacity = 1;
};

struct MenuSourceGeometry {
    NXRect platter;
    NXRect bubble;
};

MenuSourceGeometry menuSourceGeometry(const UIView& anchor, const std::shared_ptr<UIView>& carrier,
                                      const std::shared_ptr<UIView>& menu,
                                      const std::shared_ptr<UIView>& presenter = nullptr) {
    const auto anchorFrame = boundsInView(anchor, menu);
    const auto presenterFrame = presenter && presenter.get() != &anchor ? boundsInView(*presenter, menu) : anchorFrame;
    return {carrier ? boundsInView(*carrier, menu) : anchorFrame,
            glassPresentationSeed(anchorFrame, presenterFrame)};
}

NXFloat ease(NXFloat fraction) {
    const auto t = std::clamp(fraction, 0.f, 1.f);
    return t * t * (3 - 2 * t);
}

bool sourceFitsClip(const UIView& source, NXRect frame, const std::shared_ptr<UIView>& container) {
    if (source.layer()->mask()) return false;
    for (auto ancestor = source.superview().lock(); ancestor; ancestor = ancestor->superview().lock()) {
        if (ancestor->layer()->mask()) return false;
        if (ancestor->clipsToBounds()) {
            const auto clip = boundsInView(*ancestor, container);
            if (frame.minX() < clip.minX() || frame.maxX() > clip.maxX() ||
                frame.minY() < clip.minY() || frame.maxY() > clip.maxY()) return false;
        }
    }
    return true;
}

NXFloat openingMenuTime(NXFloat elapsed) {
    // Ramp from rest into the measured travel curve, then make up the
    // initial delay before the final overshoot and settling.
    constexpr NXFloat ramp = .024f;
    constexpr NXFloat delay = ramp * .5f;
    if (elapsed < ramp) return elapsed * elapsed / (2 * ramp);
    return elapsed - delay * (1 - ease((elapsed - .082f) / .138f));
}

struct MenuOpticsKey {
    NXFloat seconds;
    NXFloat displacementFraction;
    NXFloat excessHeightFraction;
    NXFloat blur;
};

// UIKit's live displacement and effect height are separate channels. The
// displacement is normalized against the menu/source dimension, and the
// initial opening height contributes a separate 20-point decaying offset.
constexpr std::array openingOptics{
    MenuOpticsKey{0,         0,     1,      0},
    MenuOpticsKey{.024f, .132f, .868f,  1.05f},
    MenuOpticsKey{.058f, .385f, .615f,  2.37f},
    MenuOpticsKey{.093f, .595f, .378f,  3.03f},
    MenuOpticsKey{.108f, .616f, .294f,  2.88f},
    MenuOpticsKey{.142f, .559f, .178f,  2.13f},
    MenuOpticsKey{.177f, .452f, .107f,  1.32f},
    MenuOpticsKey{.210f, .343f, .065f,   .69f},
    MenuOpticsKey{.259f, .211f, .030f,   .17f},
    MenuOpticsKey{.310f, .123f, .014f,      0},
    MenuOpticsKey{.376f, .057f, .005f,      0},
    MenuOpticsKey{.459f, .020f, .003f,      0},
    MenuOpticsKey{glassPresentationSettleDuration, 0, 0, 0},
};
constexpr std::array closingOptics{
    MenuOpticsKey{0,         0, 0,     0},
    MenuOpticsKey{.031f, .092f, 0, 1.26f},
    MenuOpticsKey{.065f, .256f, 0, 2.52f},
    MenuOpticsKey{.097f, .303f, 0, 2.79f},
    MenuOpticsKey{.130f, .264f, 0, 2.43f},
    MenuOpticsKey{.181f, .145f, 0, 1.30f},
    MenuOpticsKey{.231f, .067f, 0,  .47f},
    MenuOpticsKey{.297f, .020f, 0,     0},
    MenuOpticsKey{.414f, .002f, 0,     0},
    MenuOpticsKey{.431f,     0, 0,     0},
};

template <std::size_t N>
MenuOpticsKey menuOpticsAt(const std::array<MenuOpticsKey, N>& keys, NXFloat seconds) {
    const auto next = std::lower_bound(keys.begin(), keys.end(), seconds,
        [](const auto& key, NXFloat time) { return key.seconds < time; });
    if (next == keys.begin()) return keys.front();
    if (next == keys.end()) return keys.back();
    const auto& from = *(next - 1);
    const auto t = (seconds - from.seconds) / (next->seconds - from.seconds);
    return {seconds, std::lerp(from.displacementFraction, next->displacementFraction, t),
            std::lerp(from.excessHeightFraction, next->excessHeightFraction, t),
            std::lerp(from.blur, next->blur, t)};
}

class MenuRowButton final : public UIButton {
public:
    explicit MenuRowButton(const UIButtonConfiguration& configuration) : UIButton(configuration) {}
    std::function<void(bool)> onHighlight;

    void setAccessoryInk(const std::shared_ptr<UIImageView>& accessory,
                         const std::shared_ptr<UIImageView>& stateImage, UIColor color) {
        _accessory = accessory;
        _stateImage = stateImage;
        _restingInk = std::move(color);
        updateFocusAppearance();
    }

    void setHighlighted(bool value) override {
        const auto previous = isHighlighted();
        UIButton::setHighlighted(value);
        if (previous != isHighlighted() && _focusFill) updateFocusAppearance();
        if (previous != isHighlighted() && onHighlight) {
            const auto update = onHighlight;
            update(isHighlighted());
        }
    }

    void layoutSubviews() override {
        UIButton::layoutSubviews();
        if (_focusFill) {
            const auto inset = std::min(8.f, bounds().width() * .1f);
            const auto face = bounds().insetBy({0, inset, 0, inset});
            _focusFill->setFrame(face);
            _focusFill->layer()->setCornerRadius(std::min(face.width(), face.height()) * .5f);
        }
    }

    void willGainFocus() override { UIButton::willGainFocus(); updateFocusAppearance(); }
    void willLoseFocus() override { UIButton::willLoseFocus(); updateFocusAppearance(); }

protected:
    bool usesDefaultTVFocusAppearance() const override { return false; }

private:
    void updateFocusAppearance() {
        const bool focused = isEnabled() && isFocused() && usesTVFocusAppearance(*this);
        if (focused && !_focusFill) {
            _focusFill = new_shared<UIView>();
            _focusFill->setUserInteractionEnabled(false);
            insertSubviewAt(_focusFill, 0);
            setNeedsLayout();
        }
        if (_focusFill) {
            _focusFill->setHidden(!focused);
            _focusFill->setBackgroundColor(isHighlighted() ? tvFocusFill : UIColor::white);
        }
        const auto color = focused && _restingInk != UIColor::systemRed ? tvFocusInk : _restingInk;
        if (const auto accessory = _accessory.lock()) accessory->setTintColor(color);
        if (const auto stateImage = _stateImage.lock()) stateImage->setTintColor(color);
    }

    std::shared_ptr<UIView> _focusFill;
    std::weak_ptr<UIImageView> _accessory, _stateImage;
    UIColor _restingInk = UIColor::label;
};

bool isVisible(const std::shared_ptr<UIMenuElement>& element) {
    if (const auto action = std::dynamic_pointer_cast<UIAction>(element))
        return !has(action->attributes(), UIMenuElementAttributes::hidden);
    return std::dynamic_pointer_cast<UIMenu>(element) || std::dynamic_pointer_cast<UIDeferredMenuElement>(element);
}

void setSelectedAction(const UIMenu& menu, const std::shared_ptr<UIAction>& selected) {
    for (const auto& element : menu.children()) {
        if (const auto action = std::dynamic_pointer_cast<UIAction>(element))
            action->setState(action == selected ? UIMenuElementState::on : UIMenuElementState::off);
        else if (const auto submenu = std::dynamic_pointer_cast<UIMenu>(element))
            setSelectedAction(*submenu, selected);
    }
}

std::shared_ptr<UIView> separator() {
    auto line = new_shared<UIView>();
    line->setBackgroundColor(UIColor::separator);
    line->setUserInteractionEnabled(false);
    return line;
}

}

class MenuScroll final : public UIScrollView {
public:
    std::weak_ptr<UIButton> initialSelection;
    std::vector<std::shared_ptr<UIFocusEnvironment>> preferredFocusEnvironments() override {
        if (const auto row = initialSelection.lock(); row && row->isEnabled())
            return {row};
        return UIScrollView::preferredFocusEnvironments();
    }

    MenuScroll() : _rowHighlight(new_shared<UIView>()) {
        _rowHighlight->setUserInteractionEnabled(false);
        _rowHighlight->setBackgroundColor(UIColorThemed(UIColor::black.withAlphaComponent(.11f),
                                                       UIColor::white.withAlphaComponent(.12f), "_menuHighlight"));
        _rowHighlight->setAlpha(0);
        addSubview(_rowHighlight);
    }

    bool touchesShouldCancelInContentView(std::shared_ptr<UIView>) override { return true; }
    std::shared_ptr<UIView> hitTest(NXPoint point, UIEvent* event) override {
        const auto hit = UIScrollView::hitTest(point, event);
        return hit && !dynamic_cast<UIHoverEvent*>(event) ? shared_from_this() : hit;
    }

    [[nodiscard]] std::shared_ptr<UIView> rowHighlight() const { return _rowHighlight; }

    void showHighlight(const std::shared_ptr<UIControl>& row) {
        if (!row) {
            _rowHighlight->layer()->removeAllAnimations();
            _rowHighlight->setAlpha(0);
            return;
        }
        auto frame = row->frame();
        const auto inset = std::min(10.f, frame.width() * .1f);
        frame.origin.x += inset;
        frame.size.width -= inset * 2;
        const auto place = [highlight = _rowHighlight, frame] {
            highlight->setFrame(frame);
            highlight->layer()->setCornerRadius(std::min(frame.width(), frame.height()) * .5f);
        };
        if (_rowHighlight->alpha() == 0) {
            place();
            UIView::animate(.28, .04, UIViewAnimationOptions(curveEaseOut | allowUserInteraction),
                            [highlight = _rowHighlight] { highlight->setAlpha(1); });
        } else {
            UIView::animate(.10, 0,
                            UIViewAnimationOptions(curveEaseOut | beginFromCurrentState | allowUserInteraction), place);
        }
    }

private:
    std::shared_ptr<UIView> _rowHighlight;
};

struct MenuPresentation::Row {
    std::shared_ptr<UIMenuElement> element;
    std::shared_ptr<UIMenu> parent;
    std::shared_ptr<UIMenu> selectionScope;
    std::shared_ptr<MenuRowButton> button;
    std::shared_ptr<UIImageView> accessory;
    std::shared_ptr<UIImageView> stateImage;
    std::shared_ptr<UIActivityIndicatorView> spinner;
    int column = 0;
    int columns = 1;
    bool iconOnly = false;
    bool back = false;
};

struct MenuPresentation::SubmenuLevel {
    std::shared_ptr<ForegroundBlurView> foreground;
    std::shared_ptr<MenuScroll> scroll;
    std::shared_ptr<BackdropEffectView> material;
    NXRect source;
    std::shared_ptr<UIMenuElement> sourceElement;
};

MenuPresentation::MenuPresentation(
    std::shared_ptr<UIMenu> menu, const std::shared_ptr<UIView>& anchor,
    const std::shared_ptr<UIView>& sourceVisual, const std::shared_ptr<UIView>& sharedGlass,
    const std::shared_ptr<GlassContainerView>& glassContainer, const std::shared_ptr<UIView>& buttonInk,
    bool trailing, bool glassSource, bool buttonSelection,
    UIContextMenuConfigurationElementOrder order, Selection selection, Dismissal dismiss)
    : _path{std::move(menu)}, _anchor(anchor), _sourceVisual(sourceVisual), _buttonInk(buttonInk), _sharedGlass(sharedGlass),
      _glassContainer(glassContainer), _trailing(trailing), _glassSource(glassSource), _buttonSelection(buttonSelection), _selection(std::move(selection)),
      _dismiss(std::move(dismiss)), _order(order), _material(makeMenuMaterial(trailing)),
      _glassOverlay(new_shared<UIView>(NXRect{}, new_shared<MenuGlassOverlayLayer>())) {
    addSubview(_material);
    _glassOverlay->setUserInteractionEnabled(false);
    addSubview(_glassOverlay);
    makeContent();
    const auto weak = weak_from_base<MenuPresentation>();
    registerAction(UIResponderAction{
        .identifier = "UIKit.menu.dismiss",
        .inputIdentifier = UIResponderActionInputMenu,
        .action = UIAction("Dismiss menu", [weak] {
            if (const auto self = weak.lock()) self->goBack();
        }),
        .matches = [](const std::shared_ptr<UIPress>& press) {
            return press && press->type() == UIPressType::menu;
        },
    });
}

void MenuPresentation::makeContent() {
    _foreground = new_shared<ForegroundBlurView>();
    const auto& material = activeMaterial();
    _foreground->setInteractionSource(material);
    _scroll = new_shared<MenuScroll>();
    // The pan may cancel the row's responder stream. The material observes
    // the actual contact until it lifts, alongside the scroll recognizer.
    _scroll->addGestureRecognizer(BackdropInteractionAccess::makeTouchObserver(
        [menu = weak_from_base<MenuPresentation>(), glass = std::weak_ptr<BackdropEffectView>(material)](
            UITouchPhase phase, const auto& touch) {
            const auto self = menu.lock();
            const auto surface = glass.lock();
            if (!self || !surface || self->_closing || self->activeMaterial() != surface) return;
            if (phase == UITouchPhase::began) {
                const auto contact = self->_contact.lock();
                if (contact && contact != touch) return;
            }
            BackdropInteractionAccess::handleTouch(*surface, phase, touch);
        }));
    _scroll->setDelaysContentTouches(false);
    _scroll->setShowsVerticalScrollIndicator(false);
    _scroll->setShowsHorizontalScrollIndicator(false);
    _scroll->setVerticalScrollIndicatorInsets({31, 0, 31, 1});
    _foreground->setClipsToBounds(true);
    addSubview(_foreground);
    _foreground->addSubview(_scroll);
}

const std::shared_ptr<BackdropEffectView>& MenuPresentation::activeMaterial() const {
    return _parents.empty() ? _material : _parents.back().material;
}

MenuPresentation::~MenuPresentation() {
    detachGroupedMaterial();
    restoreSource();
}

bool MenuPresentation::hasVisibleElements(const UIMenu& menu) const {
    return std::ranges::any_of(menu.children(), [this](const auto& child) {
        const auto submenu = std::dynamic_pointer_cast<UIMenu>(child);
        return submenu ? hasVisibleElements(*submenu) : isVisible(child);
    });
}

bool MenuPresentation::open() {
    const auto anchor = _anchor.lock();
    const auto owner = anchor ? anchor->window() : nullptr;
    if (!owner || !hasVisibleElements(*_path.front())) return false;
    // Menus are exclusive in a window, including any outgoing surface.
    const auto siblings = owner->subviews();
    for (const auto& child : siblings) {
        if (const auto previous = std::dynamic_pointer_cast<MenuPresentation>(child)) {
            previous->_dismiss(*previous, false);
            previous->close(false);
        }
    }
    if (anchor->window() != owner) return false;
    _priorFocus = owner->focusSystem()->focusedItem();
    setFrame(owner->bounds());
    if (const auto traits = anchor->traitCollection()) setOverrideUserInterfaceStyle(traits->userInterfaceStyle());
    owner->addSubview(shared_from_this());
    if (const auto ink = _buttonInk.lock()) {
        _glassOverlay->setFrame(bounds());
        std::static_pointer_cast<MenuGlassOverlayLayer>(_glassOverlay->layer())->setButtonInk(ink->layer());
    }
    PresentationViewAccess::setTransientFocusRoot(*owner, shared_from_this());
    _selectionFeedback = UISelectionFeedbackGenerator::feedbackGeneratorForView(shared_from_this());
    rebuild();
    _opened = true;
    _selectionFeedback->prepare();
    animate(true);
    owner->focusSystem()->requestFocusUpdate(shared_from_this());
    return true;
}

void MenuPresentation::rebuild(bool resetScroll) {
    highlightRow(nullptr);
    const auto offset = _scroll->contentOffset();
    const auto children = _scroll->subviews();
    for (const auto& child : children) {
        if (child != _scroll->rowHighlight()) child->removeFromSuperview();
    }
    _rows.clear();
    auto addRow = [&](std::shared_ptr<UIMenuElement> element, const std::shared_ptr<UIMenu>& parent,
                      const std::shared_ptr<UIMenu>& selectionScope, int column, int columns, bool iconOnly, bool back) {
        const auto index = _rows.size();
        auto button = new_shared<MenuRowButton>(UIButtonConfiguration::plainButtonConfiguration());
        const auto weak = weak_from_base<MenuPresentation>();
        button->onHighlight = [element](bool highlighted) {
            if (const auto handler = element->highlightStateUpdateHandler()) {
                DispatchQueue::main()->async([handler, element, highlighted] { handler(*element, highlighted); });
            }
        };
        button->addAction(UIAction(element->title(), [weak, index] {
            if (const auto self = weak.lock(); self && !self->_closing && index < self->_rows.size()) {
                const auto row = self->_rows[index];
                self->select(row);
            }
        }), UIControlEvent::primaryActionTriggered);
        const auto addImage = [&] {
            auto image = new_shared<UIImageView>();
            image->setUserInteractionEnabled(false);
            image->setContentMode(UIViewContentMode::scaleAspectFit);
            button->addSubview(image);
            return image;
        };
        auto accessory = addImage();
        auto stateImage = addImage();
        std::shared_ptr<UIActivityIndicatorView> spinner;
        if (std::dynamic_pointer_cast<UIDeferredMenuElement>(element)) {
            spinner = new_shared<UIActivityIndicatorView>(UIActivityIndicatorViewStyle::medium);
            spinner->setUserInteractionEnabled(false);
            button->addSubview(spinner);
            spinner->startAnimating();
        }
        _scroll->addSubview(button);
        _rows.push_back({std::move(element), parent, selectionScope, std::move(button), std::move(accessory), std::move(stateImage),
                         std::move(spinner), column, columns, iconOnly, back});
    };

    const auto menu = _path.back();
    if (_path.size() > 1) {
        addRow(menu, menu, nullptr, 0, 1, false, true);
    }
    std::set<const UIDeferredMenuElement*> resolving;
    const auto appendVisible = [&](auto&& recurse, UIMenu::Children& elements,
                                   const std::shared_ptr<UIMenuElement>& child) -> void {
        if (const auto deferred = std::dynamic_pointer_cast<UIDeferredMenuElement>(child)) {
            if (!resolving.insert(deferred.get()).second) return;
            const auto [entry, isNew] = _deferred.try_emplace(deferred);
            if (isNew) {
                deferred->resolve([weak = weak_from_base<MenuPresentation>(), deferred = std::weak_ptr(deferred)](auto result) {
                    if (const auto self = weak.lock()) {
                        if (const auto element = deferred.lock()) self->deferredDidResolve(*element, std::move(result));
                    }
                });
            }
            if (entry->second) {
                for (const auto& item : *entry->second) recurse(recurse, elements, item);
            } else {
                elements.push_back(child);
            }
            resolving.erase(deferred.get());
        } else if (const auto submenu = std::dynamic_pointer_cast<UIMenu>(child)) {
            if (hasVisibleElements(*submenu)) elements.push_back(child);
        } else if (isVisible(child)) {
            elements.push_back(child);
        }
    };
    const auto collect = [&](auto&& recurse, const std::shared_ptr<UIMenu>& group,
                             std::shared_ptr<UIMenu> selectionScope) -> void {
        if (!selectionScope && has(group->options(), UIMenuOptions::singleSelection)) selectionScope = group;
        UIMenu::Children elements;
        for (const auto& child : group->children()) appendVisible(appendVisible, elements, child);

        const auto size = group->preferredElementSize();
        const bool palette = has(group->options(), UIMenuOptions::displayAsPalette);
        const int limit = palette || size == UIMenuElementSize::small ? 4 :
                          size == UIMenuElementSize::medium ? 3 : 1;
        int compactCount = 0;
        while (compactCount < limit && compactCount < static_cast<int>(elements.size()) &&
               std::dynamic_pointer_cast<UIAction>(elements[compactCount]) &&
               ((size == UIMenuElementSize::medium && !palette) ||
                (elements[compactCount]->image() &&
                 elements[compactCount]->preferredImageVisibility() != UIMenuElementImageVisibility::hidden))) {
            ++compactCount;
        }
        for (int i = 0; i < static_cast<int>(elements.size()); ++i) {
            const auto& child = elements[i];
            const auto submenu = std::dynamic_pointer_cast<UIMenu>(child);
            if (submenu && has(submenu->options(), UIMenuOptions::displayInline)) {
                recurse(recurse, submenu, selectionScope);
                continue;
            }
            const auto columns = i < compactCount ? compactCount : 1;
            const auto column = columns > 1 ? i : 0;
            addRow(child, group, selectionScope, column, columns,
                   columns > 1 && (palette || size == UIMenuElementSize::small), false);
        }
    };
    collect(collect, menu, nullptr);
    updateRows();
    _lastLayoutSize.reset();
    layoutSubviews();
    // Row positions include headers, inline groups and reversed priority order.
    // Use the finished geometry once, never recenter during normal scrolling.
    _scroll->initialSelection.reset();
    NXPoint openingOffset{};
    if (resetScroll && _scroll->isScrollEnabled()) {
        for (const auto& row : _rows) {
            const auto action = std::dynamic_pointer_cast<UIAction>(row.element);
            if (!action || action->state() != UIMenuElementState::on) continue;
            const auto height = _scroll->bounds().height();
            const auto limit = std::max(0.f, _scroll->contentSize().height - height);
            openingOffset.y = std::clamp(row.button->frame().midY() - height * .5f, 0.f, limit);
            _scroll->initialSelection = row.button;
            break;
        }
    }
    _scroll->setContentOffset(resetScroll ? openingOffset : offset, false);
}

void MenuPresentation::deferredDidResolve(const UIDeferredMenuElement& element, UIDeferredMenuElement::Elements elements) {
    const auto entry = std::ranges::find_if(_deferred, [&](const auto& item) { return item.first.get() == &element; });
    if (entry == _deferred.end() || _closing) return;
    entry->second = std::move(elements);
    if (std::exchange(_refreshPending, true)) return;
    DispatchQueue::main()->async([weak = weak_from_base<MenuPresentation>()] {
        if (const auto self = weak.lock(); self && !self->_closing && self->window()) {
            self->_refreshPending = false;
            // A deferred list may become scrollable for the first time here.
            self->rebuild(!self->_scroll->isScrollEnabled());
            if (self->_rows.empty()) self->_dismiss(*self, true);
            else if (const auto owner = self->window()) owner->focusSystem()->requestFocusUpdate(self->_scroll);
        }
    });
}

void MenuPresentation::updateRows() {
    const auto traits = traitCollection();
    const auto displayScale = traits ? std::max(1.f, traits->displayScale()) : 1.f;
    const auto disabledColor = UIColorThemed(UIColor::black.withAlphaComponent(.31f),
                                            UIColor::white.withAlphaComponent(.23f), "_menuDisabled");
    const auto symbolDefaults = UIImageSymbolConfiguration::configurationWithPointSize(
        17, UIImageSymbolWeight::regular, UIImageSymbolScale::medium);
    const auto hasStateColumn = std::ranges::any_of(_rows, [](const auto& row) {
        const auto action = std::dynamic_pointer_cast<UIAction>(row.element);
        return row.columns == 1 && action && action->state() != UIMenuElementState::off;
    });
    const auto hasActionIcon = std::ranges::any_of(_rows, [](const auto& row) {
        return !row.back && row.columns == 1 && row.element->image() &&
               row.element->preferredImageVisibility() != UIMenuElementImageVisibility::hidden;
    });
    for (const auto& row : _rows) {
        const auto action = std::dynamic_pointer_cast<UIAction>(row.element);
        const auto submenu = std::dynamic_pointer_cast<UIMenu>(row.element);
        const auto loading = bool(row.spinner);
        const auto disabled = loading || (action && has(action->attributes(), UIMenuElementAttributes::disabled));
        const auto destructive = (action && has(action->attributes(), UIMenuElementAttributes::destructive)) ||
                                 (submenu && has(submenu->options(), UIMenuOptions::destructive)) ||
                                 has(row.parent->options(), UIMenuOptions::destructive);
        const auto imageVisible = row.element->preferredImageVisibility() != UIMenuElementImageVisibility::hidden;
        auto image = imageVisible ? row.element->image() : nullptr;
        const auto state = action ? action->state() : UIMenuElementState::off;
        auto stateImage = state != UIMenuElementState::off
            ? UIImage::systemImageNamed(state == UIMenuElementState::on ? "checkmark" : "minus",
                                        state == UIMenuElementState::on ? 11 : 10, 600, displayScale)
            : nullptr;
        auto accessory = submenu ? UIImage::systemImageNamed(row.back ? "chevron.down" : "chevron.forward",
                                                               12, 500, displayScale) : nullptr;

        const bool fullRow = row.columns == 1;
        const auto stateInset = hasStateColumn && !row.back ? rowStateColumnWidth : 0;
        const auto iconLeading = rowIconCenter - rowIconLimit * .5f + stateInset;
        const auto titleLeading = rowTextInset + stateInset + (stateImage && hasActionIcon ? rowIconTitleInset - rowTextInset : 0);
        auto configuration = UIButtonConfiguration::plainButtonConfiguration();
        configuration.setIndicator(UIButtonConfigurationIndicator::none);
        configuration.setCornerStyle(UIButtonConfigurationCornerStyle::small);
        configuration.setTitle(loading ? "Loading…" : row.iconOnly ? "" : row.element->title());
        if (fullRow && !row.back) configuration.setSubtitle(row.element->subtitle());
        configuration.setImage(image);
        configuration.setPreferredSymbolConfigurationForImage(symbolDefaults);
        configuration.setBaseForegroundColor(destructive ? UIColor::systemRed : UIColor::label);
        configuration.setContentInsets(fullRow ? NSDirectionalEdgeInsets{4, loading ? rowIconTitleInset + stateInset :
                                                                          image ? iconLeading : titleLeading, 4,
                                                                          accessory ? 44.f : 24.f}
                                               : NSDirectionalEdgeInsets{4, 4, 4, 4});
        configuration.setImagePlacement(fullRow ? NSDirectionalRectEdge::leading : NSDirectionalRectEdge::top);
        configuration.setImagePadding(fullRow ? rowIconTitleInset + stateInset - iconLeading - rowIconLimit : 5);
        if (!fullRow || row.back || disabled) {
            configuration.setTitleTextAttributesTransformer([fullRow, disabled, disabledColor, back = row.back](UITextAttributes attributes) {
                if (!fullRow) attributes.fontSize = 12;
                if (!fullRow || back) attributes.fontWeight = fullRow ? 600 : 500;
                if (disabled) attributes.foregroundColor = disabledColor;
                return attributes;
            });
        }
        configuration.setTitlePadding(9);
        configuration.setSubtitleTextAttributesTransformer([disabled, disabledColor](UITextAttributes attributes) {
            attributes.fontSize = 13;
            attributes.foregroundColor = disabled ? disabledColor : UIColor::secondaryLabel;
            return attributes;
        });
        if (disabled) configuration.setImageColorTransformer([disabledColor](const UIColor&) { return disabledColor; });
        configuration.setTitleAlignment(fullRow ? UIButtonConfigurationTitleAlignment::leading
                                                : UIButtonConfigurationTitleAlignment::center);
        row.button->setConfiguration(configuration);
        row.button->setMenuImageColumnWidth(fullRow ? std::optional<NXFloat>{rowIconLimit} : std::nullopt);
        row.button->setContentHorizontalAlignment(row.columns > 1 ? UIControlContentHorizontalAlignment::center
                                                                   : UIControlContentHorizontalAlignment::leading);
        row.button->setEnabled(!disabled);
        const auto iconColor = disabled ? disabledColor : destructive ? UIColor::systemRed : UIColor::label;
        row.accessory->setImage(accessory);
        row.stateImage->setImage(stateImage);
        row.button->setAccessoryInk(row.accessory, row.stateImage, iconColor);
        const auto preferences = row.parent->displayPreferences();
        row.button->setMenuTitleLineLimit(row.columns == 1 && preferences
            ? preferences->maximumNumberOfTitleLines() : std::nullopt);
    }
}

void MenuPresentation::layoutSubviews() {
    UIControl::layoutSubviews();
    const auto owner = window();
    const auto anchor = _anchor.lock();
    if (!owner || !anchor || _closing) return;
    if (frame().size != owner->bounds().size) {
        setFrame(owner->bounds());
        if (!_buttonInk.expired()) _glassOverlay->setFrame(bounds());
        if (_standaloneGlass) _standaloneGlass->setFrame(bounds());
    }
    const auto safe = owner->safeAreaInsets();
    const auto source = _parents.empty() ? boundsInView(*anchor, shared_from_this()) : _parents.back().source;
    if (_lastLayoutSize == bounds().size && _lastSafeArea == safe && (_clock || _lastAnchorFrame == source)) return;
    _lastLayoutSize = bounds().size;
    _lastSafeArea = safe;
    _lastAnchorFrame = source;
    const auto viewport = bounds();
    const auto toolbar = _parents.empty() && _glassSource
        ? std::dynamic_pointer_cast<UIToolbar>(anchor->superview().lock()) : nullptr;
    const auto margins = toolbar ? toolbar->layoutMargins() : UIEdgeInsets{};
    const auto minX = viewport.minX() + std::max(safe.left + screenMargin, margins.left);
    const auto maxX = viewport.maxX() - std::max(safe.right + screenMargin, margins.right);
    const auto minY = viewport.minY() + safe.top;
    // A bottom toolbar already respects the safe area. Let the menu cover
    // its source all the way to the bottom of the glass.
    const auto maxY = viewport.maxY() - safe.bottom - (toolbar ? 0 : screenMargin);
    const auto width = std::clamp(maxX - minX, 1.f, menuWidth);

    const auto previousSubviews = _scroll->subviews();
    for (const auto& child : previousSubviews) {
        if (child != _scroll->rowHighlight() && !std::dynamic_pointer_cast<MenuRowButton>(child)) child->removeFromSuperview();
    }
    const auto menu = _path.back();
    const bool compactFirst = !_rows.empty() && _rows.front().columns > 1 && menu->title().empty();
    NXFloat y = compactFirst ? 0 : menuPadding;
    std::shared_ptr<UIMenu> currentGroup;
    const auto addHeading = [&](const UIMenu& group, bool root) {
        if (group.title().empty()) return;
        auto header = new_shared<UILabel>();
        header->setText(group.title());
        header->setFontSize(13);
        header->setFontWeight(500);
        header->setTextColor(UIColor::secondaryLabel);
        header->setUserInteractionEnabled(false);
        header->setFrame({rowTextInset, y + (root ? 10.f : 2.f), std::max(1.f, width - 2 * rowTextInset), 19});
        _scroll->addSubview(header);
        y += root ? rowHeight : 30;
    };
    if (_path.size() == 1) addHeading(*menu, true);
    const auto bodyTop = y;
    const auto traits = traitCollection();
    const auto scale = traits ? std::max(1.f, traits->displayScale()) : 1.f;
    NXFloat rowY = y;
    for (const auto& row : _rows) {
        if (currentGroup && currentGroup != row.parent) {
            auto divider = separator();
            divider->setFrame({24, y + 10, std::max(0.f, width - 48), 1 / scale});
            _scroll->addSubview(divider);
            y += groupSpacing;
        }
        if (currentGroup != row.parent && row.parent != menu) addHeading(*row.parent, false);
        currentGroup = row.parent;
        if (row.column == 0) rowY = y;
        const auto edge = row.columns == 1 ? 0.f : 8.f;
        const auto rowWidth = std::max(1.f, width - 2 * edge) / static_cast<NXFloat>(row.columns);
        auto height = row.columns > 1 ? (row.iconOnly ? 52.f - 1 / scale : 77.f)
            : row.element->subtitle() && !row.back ? rowHeight + 24 - 1 / scale : rowHeight;
        if (row.columns == 1 && row.parent->displayPreferences()) {
            height = std::max(height, std::ceil(row.button->sizeThatFits({rowWidth, 100000.f}).height));
        }
        row.button->setFrame({edge + rowWidth * row.column, rowY, rowWidth, height});
        row.accessory->setFrame({std::max(0.f, rowWidth - 39), (height - 14) * .5f, 16, 14});
        row.stateImage->setFrame(row.columns == 1 ? NXRect{21, (height - 13) * .5f, 13, 13}
                                                : NXRect{rowWidth * .5f + 10, 10, 13, 13});
        if (row.spinner) {
            const auto size = row.spinner->intrinsicContentSize();
            const auto inset = row.button->configuration()->contentInsets().leading;
            row.spinner->setFrame({inset - rowIconTitleInset + rowIconCenter - size.width * .5f,
                                   (height - size.height) * .5f, size.width, size.height});
        }
        if (row.column == row.columns - 1) y = rowY + height;
        if (row.back) {
            auto divider = separator();
            divider->setFrame({24, y + 10, std::max(0.f, width - 48), 1 / scale});
            _scroll->addSubview(divider);
            y += 20;
        }
    }
    y += menuPadding;
    const auto height = std::max(1.f, std::min({maxY - minY, maximumMenuHeight, y}));
    const auto carrier = _sharedGlass.lock();
    auto x = source.midX() - width * .5f;
    if (!_parents.empty()) x = source.minX();
    else if (_trailing || !_glassContainer.expired()) {
        // Mirror the trailing bar-item anchor for leading glass, including Back.
        if (carrier) {
            const auto group = boundsInView(*carrier, shared_from_this());
            x = _trailing ? group.maxX() + 2 - width : group.minX() - 2;
        } else {
            x = _trailing ? source.midX() + 11 - width : source.midX() - 11;
        }
    }
    NXFloat top = !_parents.empty() ? source.minY() - menuPadding - 8
        : _glassSource ? source.minY() : source.maxY() + 6;
    if (top + height > maxY) {
        if (_parents.empty() && source.minY() - height >= minY) top = source.minY() - height + (_glassSource ? source.height() : -6);
        else top = maxY - height;
    }
    if (top < source.minY() && _order == UIContextMenuConfigurationElementOrder::priority && _path.size() == 1) {
        for (const auto& row : _rows) {
            auto frame = row.button->frame();
            frame.origin.y = bodyTop + y - menuPadding - frame.maxY();
            row.button->setFrame(frame);
        }
    }
    _restFrame = {std::clamp(x, minX, std::max(minX, maxX - width)),
                  std::clamp(top, minY, std::max(minY, maxY - height)), width, height};
    _scroll->setFrame({0, 0, width, height});
    _scroll->setContentSize({width, y});
    _scroll->setScrollEnabled(y > height);
    _scroll->setShowsVerticalScrollIndicator(y > height);
    const auto radius = panelRadius(_restFrame.size);
    if (!_clock) {
        _foreground->setFrame(_restFrame);
        _foreground->layer()->setCornerRadius(radius);
        placeMaterial(_restFrame, radius);
    }
}

void MenuPresentation::select(const Row& row) {
    if (row.back) {
        goBack();
        return;
    }
    if (const auto submenu = std::dynamic_pointer_cast<UIMenu>(row.element)) {
        if (_clock) {
            settleOpening();
        }
        const auto source = boundsInView(*row.button, shared_from_this());
        const auto parentMaterial = activeMaterial();
        BackdropInteractionAccess::cancelTouch(*parentMaterial);
        const auto parentForeground = _foreground;
        const auto shift = std::clamp(bounds().maxX() - screenMargin - _restFrame.maxX(), 0.f, submenuStackOffset);
        auto material = makeMenuMaterial(false);
        _parents.push_back({_foreground, _scroll, material, source, row.element});
        _foreground->setUserInteractionEnabled(false);
        const auto parentScroll = _scroll;
        addSubview(material);
        makeContent();
        _path.push_back(submenu);
        rebuild();
        _foreground->setAlpha(0);
        material->setAlpha(0);
        UIView::animate(.24, 0, UIViewAnimationOptions(curveEaseOut | allowUserInteraction),
                        [&] {
            const auto layer = parentMaterial->layer();
            layer->setPosition(layer->position() + NXPoint{shift, 0});
            parentForeground->setTransform(NXAffineTransform::translationBy(shift, 0));
            parentScroll->setAlpha(.48f);
            _foreground->setAlpha(1);
            material->setAlpha(1);
        });
        if (const auto owner = window()) {
            const auto first = std::ranges::find_if(_rows, [](const auto& candidate) {
                return !candidate.back && candidate.button->isEnabled();
            });
            if (!_scroll->initialSelection.expired() || first == _rows.end() || !owner->focusSystem()->requestFocusUpdate(first->button))
                owner->focusSystem()->requestFocusUpdate(_scroll);
        }
        return;
    }
    const auto action = std::dynamic_pointer_cast<UIAction>(row.element);
    if (!action || has(action->attributes(), UIMenuElementAttributes::disabled) ||
        has(action->attributes(), UIMenuElementAttributes::hidden)) return;
    if (_buttonSelection) {
        setSelectedAction(*_path.front(), action);
    } else {
        for (const auto& menu : _path) {
            if (has(menu->options(), UIMenuOptions::singleSelection)) {
                setSelectedAction(*menu, action);
                break;
            }
        }
        if (row.selectionScope) setSelectedAction(*row.selectionScope, action);
    }
    if (_selection) _selection(action);
    if (_closing || superview().expired()) return;
    if (!has(action->attributes(), UIMenuElementAttributes::keepsMenuPresented)) _dismiss(*this, true);
    else updateRows();
}

void MenuPresentation::goBack() {
    if (_closing) return;
    if (_path.size() == 1) {
        _dismiss(*this, true);
        return;
    }
    const auto source = restoreParent();
    if (const auto owner = window()) {
        const auto row = std::ranges::find_if(_rows, [&](const auto& candidate) { return candidate.element == source; });
        if (row == _rows.end() || !owner->focusSystem()->requestFocusUpdate(row->button))
            owner->focusSystem()->requestFocusUpdate(_scroll);
    }
}

std::shared_ptr<UIMenuElement> MenuPresentation::restoreParent() {
    BackdropInteractionAccess::cancelTouch(*activeMaterial());
    _contact.reset();
    auto parent = std::move(_parents.back());
    _parents.pop_back();
    _path.pop_back();
    _foreground->removeFromSuperview();
    parent.material->removeFromSuperview();
    _foreground = std::move(parent.foreground);
    _scroll = std::move(parent.scroll);
    _foreground->setTransform(NXAffineTransform::identity);
    _foreground->setUserInteractionEnabled(true);
    _scroll->setAlpha(1);
    rebuild(false);
    return parent.sourceElement;
}

void MenuPresentation::highlightRow(const std::shared_ptr<UIControl>& row) {
    const auto previous = _highlightedRow.lock();
    if (previous == row) return;
    _highlightedRow = row;
    if (previous) previous->setHighlighted(false);
    if (row) row->setHighlighted(true);
    _scroll->showHighlight(row);
}

void MenuPresentation::trackContact(const std::shared_ptr<UITouch>& touch, UITouchPhase phase, bool fromSource) {
    if (_closing || !touch) return;
    const auto location = touch->locationIn(_scroll);
    const bool inside = _scroll->bounds().contains(location) && _foreground->bounds().contains(touch->locationIn(_foreground));
    if (phase == UITouchPhase::began) {
        if (!_contact.expired()) return;
        _contact = touch;
        _contactBeganOutside = !fromSource && !inside;
        _sourceContactOrigin = fromSource ? std::optional{touch->locationIn(shared_from_this())} : std::nullopt;
        _sourceContactMoved = false;
        if (fromSource) return;
    } else if (_contact.lock() != touch) {
        return;
    }

    if (_contactBeganOutside && (phase == UITouchPhase::moved || phase == UITouchPhase::cancelled)) {
        if (const auto owner = window(); owner && PresentationViewAccess::hasRecognizedPan(*owner, touch)) {
            _dismiss(*this, true);
            return;
        }
    }

    if (_sourceContactOrigin && phase == UITouchPhase::moved) {
        constexpr NXFloat sourceDragDistance = 8;
        _sourceContactMoved |= (touch->locationIn(shared_from_this()) - *_sourceContactOrigin).magnitude() >= sourceDragDistance;
    }
    const bool canSelect = !_contactBeganOutside && (!_sourceContactOrigin || _sourceContactMoved);
    if (_sourceContactOrigin) {
        // Transferred source contacts have no recognizers in the new view.
        // Start their glass press as soon as the drag reaches the menu.
        auto& material = *activeMaterial();
        if (canSelect && inside && phase == UITouchPhase::moved)
            BackdropInteractionAccess::handleTouch(material, UITouchPhase::began, touch);
        BackdropInteractionAccess::handleTouch(material, phase, touch);
    }
    if (phase == UITouchPhase::cancelled) {
        _contact.reset();
        highlightRow(nullptr);
        return;
    }
    const auto row = std::ranges::find_if(_rows, [&](const Row& item) {
        return item.button->isEnabled() && item.button->frame().contains(location);
    });
    const auto overRow = canSelect && inside && row != _rows.end();
    if (phase != UITouchPhase::ended) {
        if (phase == UITouchPhase::moved && overRow && _highlightedRow.lock() != row->button)
            _selectionFeedback->selectionChangedAtLocation(touch->locationIn(shared_from_this()));
        highlightRow(overRow ? row->button : nullptr);
        return;
    }

    _contact.reset();
    highlightRow(nullptr);
    if (overRow) {
        const auto selected = *row;
        select(selected);
    } else if (_contactBeganOutside && !inside) {
        const auto point = touch->locationIn(shared_from_this());
        if (!_parents.empty() && _parents.back().foreground->frame().contains(point)) goBack();
        else _dismiss(*this, true);
    }
}

void MenuPresentation::adoptSourceContact(const std::shared_ptr<UITouch>& touch) {
    if (const auto owner = window(); owner && PresentationViewAccess::transferTouch(*owner, touch, shared_from_this())) {
        trackContact(touch, UITouchPhase::began, true);
    }
}

void MenuPresentation::touchesBegan(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent> event) {
    for (const auto& touch : touches) {
        trackContact(touch, UITouchPhase::began);
        if (_closing || !_contactBeganOutside || _contact.lock() != touch) continue;
        const auto point = touch->locationIn(shared_from_this());
        if (std::ranges::any_of(_parents, [&](const auto& parent) { return parent.foreground->frame().contains(point); }))
            continue;
        if (const auto owner = window())
            PresentationViewAccess::beginPansBehindPresentation(*owner, *this, touch, event);
    }
}

void MenuPresentation::touchesMoved(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent>) {
    for (const auto& touch : touches) trackContact(touch, UITouchPhase::moved);
}

void MenuPresentation::touchesEnded(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent>) {
    for (const auto& touch : touches) trackContact(touch, UITouchPhase::ended);
}

void MenuPresentation::touchesCancelled(std::set<std::shared_ptr<UITouch>> touches, std::shared_ptr<UIEvent>) {
    for (const auto& touch : touches) trackContact(touch, UITouchPhase::cancelled);
}

bool MenuPresentation::canBecomeFocused() {
    return !_closing && (_scroll->alpha() <= .02f ||
        std::ranges::none_of(_rows, [](const auto& row) { return row.button->isEnabled(); }));
}

bool MenuPresentation::shouldUpdateFocusIn(UIFocusUpdateContext context) {
    if (_closing) return true;
    const auto next = std::dynamic_pointer_cast<UIView>(context.nextFocusedItem().lock());
    return next && (next.get() == this || next->isDescendantOf(shared_from_this()));
}

void MenuPresentation::placeMaterial(NXRect frame, NXFloat radius) {
    if (!_parents.empty()) {
        const auto& material = _parents.back().material;
        material->layer()->setFrame(frame);
        material->layer()->setCornerRadius(radius);
        return;
    }
    const auto container = _glassContainer.lock();
    const auto group = container ? container->contentView() : nullptr;
    auto source = _sharedGlass.lock();
    if (!source) source = _sourceVisual.lock();
    // Keep the geometry in the actual glass group and paint the isolated pair
    // in the window overlay, after search and other navigation accessories.
    if (_standaloneGlass) {
        const auto group = _standaloneGlass->contentView();
        if (_material->superview().lock() != group) group->addSubview(_material);
    } else if (group && container->window() == window() && source && source->superview().lock() == group) {
        const auto layer = std::static_pointer_cast<CAGlassContainerLayer>(container->layer());
        if (_material->superview().lock() != group) {
            group->addSubview(_material);
            layer->isolateMaterialPair(source->layer(), _material->layer(), glassPresentationMergeSpacing, true);
        }
        _glassOverlay->setFrame(bounds());
        std::static_pointer_cast<MenuGlassOverlayLayer>(_glassOverlay->layer())->setContainer(
            layer, container->convertToView(container->bounds().origin, shared_from_this()));
        frame.origin = convertToView(frame.origin, group);
    } else if (_material->superview().lock().get() != this) {
        detachGroupedMaterial();
        insertSubviewAt(_material, 0);
    }
    // The effect layer resolves its optical material at the rendered size.
    // A decorative surface can resize without a UIView layout/trait pass.
    _material->layer()->setFrame(frame);
    _material->layer()->setCornerRadius(radius);
}

void MenuPresentation::detachGroupedMaterial() {
    std::static_pointer_cast<MenuGlassOverlayLayer>(_glassOverlay->layer())->setContainer(nullptr);
    if (_material->superview().lock().get() == this) return;
    if (const auto container = _glassContainer.lock()) {
        std::static_pointer_cast<CAGlassContainerLayer>(container->layer())->clearIsolatedMaterialPair(_material->layer());
    }
    _material->removeFromSuperview();
}

void MenuPresentation::prepareStandaloneGlass(const std::shared_ptr<UIView>& anchor) {
    const auto source = std::dynamic_pointer_cast<BackdropEffectView>(anchor);
    const auto effect = source ? source->glassEffect() : std::nullopt;
    if (!effect || _buttonInk.expired()) return;
    UIGlassContainerEffect containerEffect;
    containerEffect.setSpacing(containerEffect.spacing() + glassPresentationMergeSpacing);
    _standaloneGlass = new_shared<MenuMaterialContainer>(containerEffect);
    _standaloneGlass->setFrame(bounds());
    insertSubviewAt(_standaloneGlass, 0);
    _standaloneSource = new_shared<BackdropEffectView>(*effect);
    _standaloneGlass->contentView()->addSubview(_standaloneSource);
    // The overlay owns input now. Let the original release spring keep
    // running while its backdrop is hidden so the icon and glass move together.
    BackdropInteractionAccess::setInputEnabled(*source, false);
    if (const auto material = _sourceContent.lock()) _sourceBackdropOpacity = material->backdropOpacity();
}

void MenuPresentation::updateSourceAppearance(NXRect platter, const GlassPresentationFrame& sample,
                                              NXFloat sharedBlur) {
    const auto movingFrame = sample.presenter;
    // At the round endpoint the menu is transparent. The visible handoff is
    // the stretched menu and the moving presenter, drawn as one glass union.
    _material->layer()->setOpacity(sample.materialOpacity);
    const auto glassOpacity = sample.presenterOpacity;
    const auto inkOpacity = sample.presenterContentOpacity;
    const auto inkBlur = std::hypot(sharedBlur, 4.f * (1 - inkOpacity));

    const auto carrier = _sourceCarrier.lock();
    if (carrier) carrier->layer()->setOpacity(_carrierOpacity * glassOpacity);
    if (_sourceFaded) {
        if (const auto visual = _sourceVisual.lock()) visual->layer()->setOpacity(_sourceOpacity * glassOpacity);
    }

    const auto foreground = _sourceContent.lock();
    if (!foreground || platter.width() <= 0 || platter.height() <= 0) return;
    const auto size = foreground->bounds().size;
    const auto sx = size.width / platter.width();
    const auto sy = size.height / platter.height();
    foreground->syncMorphTint(*std::static_pointer_cast<CABackdropEffectLayer>(_material->layer()),
        ease(sample.progress), _standaloneSource
            ? static_cast<CABackdropEffectLayer*>(_standaloneSource->layer().get()) : nullptr);
    updateGlassPresentationSource(*foreground, platter, sample, inkBlur);

    const auto anchor = _anchor.lock();
    if (!anchor || !_standaloneSource || sx <= 0 || sy <= 0) return;
    // Configured capsules resolve their radius from the current bounds.
    const auto radius = foreground->renderingCornerRadius() / std::max(sx, sy);
    const auto curve = foreground->cornerCurve();
    const auto shape = layerCornerPath(movingFrame.size, radius, curve);
    std::static_pointer_cast<MenuGlassOverlayLayer>(_glassOverlay->layer())->setButtonInkShape(
        shape.makeOffset(movingFrame.minX(), movingFrame.minY()), inkBlur, inkOpacity);
    const bool canJoin = sourceFitsClip(*anchor, movingFrame, shared_from_this());
    foreground->setBackdropOpacity(canJoin ? 0 : _sourceBackdropOpacity);
    std::static_pointer_cast<CABackdropEffectLayer>(_standaloneSource->layer())
        ->setGlassInteraction(foreground->glassInteraction());
    _standaloneSource->layer()->setFrame(movingFrame);
    _standaloneSource->layer()->setCornerRadius(radius);
    _standaloneSource->layer()->setCornerCurve(curve);
    _standaloneSource->layer()->setOpacity(canJoin ? glassOpacity * _sourceOpacity * _sourceBackdropOpacity : 0);
}

void MenuPresentation::restoreSource() {
    if (!_buttonInk.expired()) std::static_pointer_cast<MenuGlassOverlayLayer>(_glassOverlay->layer())->setButtonInk(nullptr);
    if (const auto foreground = _sourceContent.lock()) {
        foreground->clearMorphTint();
        foreground->setSurfaceTransition(std::nullopt);
        if (_standaloneSource) {
            foreground->setBackdropOpacity(_sourceBackdropOpacity);
            if (const auto source = std::dynamic_pointer_cast<BackdropEffectView>(_anchor.lock()))
                BackdropInteractionAccess::setInputEnabled(*source, true);
        }
    }
    _sourceContent.reset();
    if (_sourceFaded) {
        if (const auto view = _sourceVisual.lock()) view->layer()->setOpacity(_sourceOpacity);
        _sourceFaded = false;
    }
    if (const auto carrier = _sourceCarrier.lock()) carrier->layer()->setOpacity(_carrierOpacity);
    _sourceCarrier.reset();
}

void MenuPresentation::finishClosing() {
    const auto owner = window();
    _clock.reset();
    detachGroupedMaterial();
    restoreSource();
    if (owner) PresentationViewAccess::clearTransientFocusRoot(*owner, this);
    removeFromSuperview();
    if (owner) {
        const auto prior = _priorFocus.lock();
        if (!prior || !owner->focusSystem()->requestFocusUpdate(prior)) owner->updateFocus();
    }
}

void MenuPresentation::close(bool animated) {
    if (!_opened) return;
    if (_closing && animated) return;
    BackdropInteractionAccess::cancelTouch(*activeMaterial());
    while (!_parents.empty()) restoreParent();
    highlightRow(nullptr);
    _contact.reset();
    _closing = true;
    _foreground->setUserInteractionEnabled(false);
    if (animated && _hasFrame && !_anchor.expired()) animate(false);
    else finishClosing();
}

void MenuPresentation::settleOpening() {
    _clock.reset();
    const auto radius = panelRadius(_restFrame.size);
    _scroll->setTransform(NXAffineTransform::identity);
    _scroll->setAlpha(1);
    _foreground->setFrame(_restFrame);
    _foreground->layer()->setCornerRadius(radius);
    _foreground->setBlur(0);
    _foreground->setGlassRefraction(0, 0);
    placeMaterial(_restFrame, radius);
    _hasFrame = true;
    _motionProgress = 1;
    _presenterMotionProgress = 1;
    if (const auto anchor = _anchor.lock()) {
        const auto presenter = _buttonInk.expired() ? nullptr : _sourceVisual.lock();
        const auto source = menuSourceGeometry(*anchor, _sourceCarrier.lock(), shared_from_this(), presenter);
        const auto motion = sampleGlassPresentation(source.platter, source.bubble, _restFrame, radius,
                                                    glassPresentationSettleDuration, true);
        updateSourceAppearance(source.platter, motion, 0);
    }
    _visualOpacity = 1;
    _visualBlur = _visualRefraction = _visualLensHeight = 0;
    if (_scroll->isScrollEnabled()) _scroll->flashScrollIndicators();
    if (const auto owner = window()) owner->focusSystem()->requestFocusUpdate(_scroll);
}

void MenuPresentation::animate(bool presenting) {
    const auto anchor = _anchor.lock();
    if (!anchor) {
        if (!presenting) finishClosing();
        return;
    }
    _clock.reset();
    if (presenting) {
        auto carrier = _sharedGlass.lock();
        if (!carrier && !_glassContainer.expired()) carrier = _sourceVisual.lock();
        _sourceCarrier = carrier;
        if (carrier) _carrierOpacity = carrier->layer()->opacity();

        const auto surface = carrier ? carrier : anchor;
        _sourceContent = std::dynamic_pointer_cast<CABackdropEffectLayer>(surface->layer());
        if (!carrier && _glassSource) {
            if (const auto visual = _sourceVisual.lock()) {
                _sourceOpacity = visual->layer()->opacity();
                _sourceFaded = true;
            }
            prepareStandaloneGlass(anchor);
        }
    }

    const auto weak = weak_from_base<MenuPresentation>();
    const auto initialProgress = _motionProgress;
    const auto initialPresenterProgress = _presenterMotionProgress;
    const auto duration = presenting ? glassPresentationSettleDuration
        : glassDismissalTravelDuration * initialProgress + glassDismissalSettleDuration;
    const auto initialOpacity = _visualOpacity;
    const auto initialBlur = _visualBlur;
    const auto initialRefraction = _visualRefraction;
    const auto initialLensHeight = _visualLensHeight;
    _clock = runGlassMorph(duration,
        [weak, duration, initialProgress, initialPresenterProgress, initialOpacity, initialBlur, initialRefraction,
         initialLensHeight, presenting](double time) {
            const auto self = weak.lock();
            if (!self) return;
            const auto owner = self->window();
            const auto anchor = self->_anchor.lock();
            if (!anchor || !owner || anchor->window() != owner) {
                if (!presenting) self->finishClosing();
                return;
            }

            // Read the live anchor so a scroll moves the entire handoff,
            // including the compact end of the returning menu.
            const auto presenter = self->_buttonInk.expired() ? nullptr : self->_sourceVisual.lock();
            const auto geometry = menuSourceGeometry(*anchor, self->_sourceCarrier.lock(), self, presenter);
            const auto elapsed = static_cast<NXFloat>(time) * duration;
            auto sample = sampleGlassPresentation(geometry.platter, geometry.bubble, self->_restFrame,
                panelRadius(self->_restFrame.size), elapsed, presenting, initialProgress, false, initialPresenterProgress);
            // An upward menu pulls away from its button as it expands. Use
            // the sheet morph's join while retaining both glass surfaces.
            if (self->_standaloneSource && self->_restFrame.midY() < geometry.platter.midY()) {
                sample.joinPresenterToPane();
                // UIKit begins revealing the rows as the source contracts.
                // Keep the glyph visible in proportion to the glass carrying
                // it, including when a dismissal reverses the opening.
                if (presenting) sample.contentOpacity = ease(sample.presenterProgress);
                sample.presenterContentOpacity = ease(sample.presenterSizeFraction);
            }
            const auto seconds = presenting ? openingMenuTime(elapsed) : elapsed;
            const auto ink = presenting ? sample.contentOpacity : initialOpacity * sample.contentOpacity;
            const auto lensSize = presenting ? self->_restFrame.size : geometry.platter.size;
            const auto displacementLimit = 75.f * std::clamp(std::min(lensSize.width, lensSize.height) / 250.f, 0.f, 1.f);
            const auto optics = presenting ? menuOpticsAt(openingOptics, seconds) : menuOpticsAt(closingOptics, seconds);
            const auto handoff = presenting ? 0.f : 1 - ease(seconds / .080f);
            const auto refraction = displacementLimit * optics.displacementFraction;
            const auto displacement = refraction + initialRefraction * handoff;
            const auto lensHeight = refraction + 20.f * optics.excessHeightFraction + initialLensHeight * handoff;
            const auto contentBlur = std::hypot(optics.blur, 4 * (1 - ink));
            const auto blur = std::lerp(contentBlur, initialBlur, handoff);
            self->_hasFrame = true;
            self->_motionProgress = sample.progress;
            self->_presenterMotionProgress = sample.presenterProgress;
            self->_visualOpacity = ink;
            self->_visualBlur = blur;
            self->_visualRefraction = displacement;
            self->_visualLensHeight = lensHeight;
            UIView::performWithoutAnimation([&] {
                self->placeMaterial(sample.frame, sample.cornerRadius);
                self->_foreground->layer()->setFrame(sample.frame);
                self->_foreground->layer()->setCornerRadius(sample.cornerRadius);
                self->_foreground->setBlur(blur);
                self->_foreground->setGlassRefraction(displacement, lensHeight);
                const auto scale = std::lerp(.9f, 1.f, ink);
                self->_scroll->setTransform(NXAffineTransform::translationBy(
                    (sample.frame.width() - self->_restFrame.width()) * .38f,
                    (sample.frame.height() - self->_restFrame.height()) * .48f) *
                    NXAffineTransform::scaleBy(scale, scale));
                self->_scroll->setAlpha(ink);
                self->updateSourceAppearance(geometry.platter, sample, optics.blur);
            });
        },
        [weak, presenting] {
            if (const auto self = weak.lock()) {
                if (presenting) self->settleOpening();
                else if (self->window()) self->finishClosing();
            }
        });
}

}
