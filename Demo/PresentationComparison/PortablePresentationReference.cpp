#include "PortablePresentationReference.hpp"

#include <UIKit.h>

#include <algorithm>
#include <cstdlib>
#include <string_view>

namespace NXKit {
namespace {

enum class Detents { large, mediumFirst, largeFirst, customFirst };
enum class Behavior { normal, grabber, locked, undimmed, scroll, scrollFixed, anchored };
enum class Motion { coverVertical, flipHorizontal, crossDissolve, partialCurl, zoom };

struct Scenario {
    std::string_view id;
    const char* title;
    UIModalPresentationStyle style;
    Motion motion;
    Detents detents;
    Behavior behavior;
};

constexpr Scenario scenarios[] = {
#define SCENE(id, title, style, transition, detents, behavior) \
    {#id, title, UIModalPresentationStyle::style, Motion::transition, Detents::detents, Behavior::behavior},
#include "PresentationCases.def"
#undef SCENE
};

std::shared_ptr<UIButton> makeButton(const char* title, bool glass = true) {
    auto configuration = glass ? UIButtonConfiguration::glassButtonConfiguration()
                               : UIButtonConfiguration::plainButtonConfiguration();
    configuration.setTitle(title);
    configuration.setIndicator(UIButtonConfigurationIndicator::none);
    return UIButton::buttonWithConfiguration(configuration);
}

class PanelView final : public UIView {
public:
    PanelView(bool transparent, bool scrolls) {
        setBackgroundColor(transparent ? UIColor(255, 255, 255, 189) : UIColor::systemBackground);
        close = makeButton("Close");
        addSubview(close);
        marker = new_shared<UIView>();
        marker->setBackgroundColor(UIColor(227, 69, 125));
        addSubview(marker);
        const auto swatch = std::getenv("NXKIT_PRESENTATION_PALETTE_SWATCH");
        if (swatch && std::string_view(swatch) == "1") {
            paletteSwatch = new_shared<UIView>();
            paletteSwatch->setBackgroundColor(UIColor::systemBackground);
            addSubview(paletteSwatch);
        }
        if (!scrolls) return;
        scroll = new_shared<UIScrollView>();
        scroll->setAlwaysBounceVertical(true);
        scroll->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
        addSubview(scroll);
        auto content = new_shared<UIView>();
        scroll->addSubview(content);
        for (int i = 0; i < 30; ++i) {
            auto row = new_shared<UILabel>();
            row->setText("Item " + std::to_string(i + 1));
            content->addSubview(row);
        }
    }

    void layoutSubviews() override {
        UIView::layoutSubviews();
        const auto area = bounds();
        const auto top = safeAreaInsets().top;
        close->setFrame({area.midX() - 48, top + 24, 96, 44});
        marker->setFrame({area.midX() - 60, top + 84, 120, 10});
        if (paletteSwatch)
            paletteSwatch->setFrame({area.width() * .25f, area.height() * .45f,
                                     area.width() * .50f, area.height() * .44f});
        if (!scroll) return;
        const auto width = std::max(0.f, area.width() - 40);
        scroll->setFrame({20, top + 108, width, std::max(0.f, area.height() - top - 108)});
        const auto content = scroll->subviews().front();
        content->setFrame({0, 0, width, 30 * 40});
        scroll->setContentSize(content->bounds().size);
        NXFloat y = 0;
        for (const auto& row : content->subviews()) {
            row->setFrame({0, y, width, 40});
            y += 40;
        }
    }

    std::shared_ptr<UIButton> close;
    std::shared_ptr<UIView> marker, paletteSwatch;
    std::shared_ptr<UIScrollView> scroll;
};

class ReferenceCard final : public UIPresentationController {
public:
    using UIPresentationController::UIPresentationController;
    NXRect frameOfPresentedViewInContainerView() const override {
        const auto container = containerView();
        if (!container) return {};
        const auto available = container->bounds().insetBy(UIEdgeInsets::zero - container->safeAreaInsets());
        const auto width = std::clamp(available.width() - 32, 0.f, 320.f);
        const auto height = std::clamp(available.height() - 32, 0.f, 280.f);
        return {available.midX() - width / 2, available.midY() - height / 2, width, height};
    }
};

class ReferenceDelegate final : public UIViewControllerTransitioningDelegate,
                                public UIPopoverPresentationControllerDelegate {
public:
    std::shared_ptr<UIPresentationController> presentationControllerForPresented(
        const std::shared_ptr<UIViewController>& presented, const std::shared_ptr<UIViewController>& presenting,
        const std::shared_ptr<UIViewController>&) override {
        return std::make_shared<ReferenceCard>(presented, presenting);
    }
    std::optional<UIModalPresentationStyle> adaptivePresentationStyle(
        UIPresentationController&, const UITraitCollection&) override {
        return UIModalPresentationStyle::none;
    }
};

class StageView final : public UIView {
public:
    StageView() {
        setBackgroundColor(UIColor(38, 64, 110));
        button = makeButton("Present");
        addSubview(button);
    }
    void layoutSubviews() override {
        UIView::layoutSubviews();
        button->setFrame({bounds().midX() - 65, 30, 130, 48});
    }
    std::shared_ptr<UIButton> button;
};

class ReferenceView final : public UIView {
public:
    ReferenceView() {
        setBackgroundColor(UIColor::systemGroupedBackground);
        presets = makeButton("Automatic", false);
        addSubview(presets);
    }
    void layoutSubviews() override {
        UIView::layoutSubviews();
        const auto size = bounds().size;
        const auto top = safeAreaInsets().top;
        const auto width = std::max(0.f, size.width - 32);
        presets->setFrame({16, top + 12, width, 44});
        if (stage)
            stage->setFrame({16, top + 72, width, std::clamp(size.height - top - 88, 0.f, 290.f)});
    }
    std::shared_ptr<UIButton> presets;
    std::shared_ptr<StageView> stage;
};

class ReferenceController final : public UIViewController {
public:
    explicit ReferenceController(std::string_view preset = {}) {
        setTitle("Presentation");
        navigationItem()->setLargeTitleDisplayMode(UINavigationItemLargeTitleDisplayMode::never);
        for (const auto& scenario : scenarios)
            if (scenario.id == preset) _scenario = &scenario;
    }

    void loadView() override { setView(new_shared<ReferenceView>()); }

    void viewDidLoad() override {
        UIViewController::viewDidLoad();
        const auto weak = weak_from_base<ReferenceController>();
        auto layout = std::static_pointer_cast<ReferenceView>(view());
        layout->stage = new_shared<StageView>();
        _context = new_shared<UIViewController>();
        _context->setDefinesPresentationContext(true);
        _context->setView(layout->stage);
        addChild(_context);
        layout->addSubview(layout->stage);
        _context->didMoveToParent(shared_from_this());
        layout->stage->button->addAction(UIAction("Present", [weak] {
            if (const auto controller = weak.lock()) controller->presentScenario(false);
        }), UIControlEvent::primaryActionTriggered);

        _barSource = std::make_shared<UIBarButtonItem>("Present", UIBarButtonItemStyle::plain,
            UIAction("Present", [weak] {
                if (const auto controller = weak.lock()) controller->presentScenario(true);
            }));
        navigationItem()->setRightBarButtonItem(_barSource);

        UIMenu::Children choices;
        for (const auto& scenario : scenarios) {
            auto action = std::make_shared<UIAction>(scenario.title, [weak, scenario = &scenario] {
                if (const auto controller = weak.lock()) controller->select(scenario);
            });
            if (&scenario == _scenario) action->setState(UIMenuElementState::on);
            choices.push_back(std::move(action));
        }
        layout->presets->setMenu(UIMenu::menuWithChildren(std::move(choices)));
        layout->presets->setShowsMenuAsPrimaryAction(true);
        select(_scenario);
    }

private:
    void select(const Scenario* scenario) {
        _scenario = scenario;
        const auto layout = std::static_pointer_cast<ReferenceView>(view());
        auto configuration = layout->presets->configuration();
        configuration->setTitle(scenario->title);
        layout->presets->setConfiguration(configuration);
        const auto& children = layout->presets->menu()->children();
        for (std::size_t index = 0; index < std::size(scenarios); ++index)
            std::static_pointer_cast<UIAction>(children[index])->setState(&scenarios[index] == _scenario ? UIMenuElementState::on : UIMenuElementState::off);
    }

    void presentScenario(bool bar) {
        const auto layout = std::static_pointer_cast<ReferenceView>(view());
        const auto panel = new_shared<UIViewController>();
        const bool contextual = _scenario->style == UIModalPresentationStyle::currentContext ||
                                _scenario->style == UIModalPresentationStyle::overCurrentContext;
        auto surface = new_shared<PanelView>(_scenario->style == UIModalPresentationStyle::overFullScreen ||
                                             _scenario->style == UIModalPresentationStyle::overCurrentContext,
                                             _scenario->behavior == Behavior::scroll || _scenario->behavior == Behavior::scrollFixed);
        surface->close->addAction(UIAction("Close", [weak = std::weak_ptr<UIViewController>(panel)] {
            if (const auto controller = weak.lock()) controller->dismiss(true);
        }), UIControlEvent::primaryActionTriggered);
        panel->setView(surface);
        panel->setPreferredContentSize({320, 280});
        panel->setModalPresentationStyle(_scenario->style);
        panel->setModalInPresentation(_scenario->behavior == Behavior::locked);
        if (_scenario->style == UIModalPresentationStyle::custom) panel->setTransitioningDelegate(_delegate);
        switch (_scenario->motion) {
            case Motion::coverVertical: break;
            case Motion::flipHorizontal: panel->setModalTransitionStyle(UIModalTransitionStyle::flipHorizontal); break;
            case Motion::crossDissolve: panel->setModalTransitionStyle(UIModalTransitionStyle::crossDissolve); break;
            case Motion::partialCurl: panel->setModalTransitionStyle(UIModalTransitionStyle::partialCurl); break;
            case Motion::zoom:
                if (bar)
                    panel->setPreferredTransition(UIViewController::Transition::zoom({},
                        [item = std::weak_ptr<UIBarButtonItem>(_barSource)](const auto&) { return item.lock(); }));
                else
                    panel->setPreferredTransition(UIViewController::Transition::zoom(
                        [button = std::weak_ptr<UIView>(layout->stage->button)](const auto&) { return button.lock(); }));
                break;
        }

        const auto popover = panel->popoverPresentationController();
        if (popover) {
            if (bar) popover->setSourceItem(_barSource);
            else {
                popover->setSourceItem(layout->stage->button);
                popover->setSourceRect(layout->stage->button->bounds());
            }
            if (_scenario->behavior == Behavior::anchored) popover->setDelegate(_delegate);
        }
        const auto sheet = popover ? popover->adaptiveSheetPresentationController() : panel->sheetPresentationController();
        if (sheet && _scenario->detents != Detents::large) {
            using Detent = UISheetPresentationController::Detent;
            if (_scenario->detents == Detents::customFirst) {
                sheet->setDetents({Detent::custom("short", [](const auto& context) {
                    return std::min(240.f, context.maximumDetentValue * 0.6f);
                }), Detent::medium(), Detent::large()});
            } else {
                sheet->setDetents({Detent::medium(), Detent::large()});
                if (_scenario->detents == Detents::largeFirst) sheet->setSelectedDetentIdentifier("large");
            }
            sheet->setPrefersGrabberVisible(true);
            if (_scenario->behavior == Behavior::undimmed) sheet->setLargestUndimmedDetentIdentifier("medium");
            sheet->setPrefersScrollingExpandsWhenScrolledToEdge(_scenario->behavior != Behavior::scrollFixed);
        }
        (contextual ? _context : shared_from_this())->present(panel, true);
    }

    const Scenario* _scenario = &scenarios[0];
    std::shared_ptr<UIViewController> _context;
    std::shared_ptr<UIBarButtonItem> _barSource;
    std::shared_ptr<ReferenceDelegate> _delegate = std::make_shared<ReferenceDelegate>();
};

} // namespace

std::shared_ptr<UIViewController> makePresentationDemo() {
    return new_shared<ReferenceController>();
}

std::shared_ptr<UIViewController> makePresentationComparison() {
    const auto preset = std::getenv("NXKIT_PRESENTATION_CASE");
    return new_shared<UINavigationController>(new_shared<ReferenceController>(preset ? preset : ""));
}

} // namespace NXKit
