#include "PortableMenuReference.hpp"

#include <UIKit.h>
#include <DispatchQueue.h>
#include <array>
#include <cstdio>
#include <cstdlib>

namespace NXKit {
namespace {

std::shared_ptr<UIMenu> referenceMenu(std::size_t index) {
    constexpr std::array titles{"Copy", "Share", "Rename", "Duplicate", "Move", "Delete"};
    constexpr std::array symbols{"doc.on.doc", "square.and.arrow.up", "pencil", "plus.square.on.square", "folder", "trash"};
    constexpr std::array<std::size_t, 3> sizes{2, 4, 6};
    UIMenu::Children actions;
    for (std::size_t i = 0; i < sizes[index]; ++i) {
        auto action = std::make_shared<UIAction>(titles[i]);
        action->setImage(UIImage::systemImageNamed(symbols[i]));
        if (i == 5) action->setAttributes(UIMenuElementAttributes::destructive);
        actions.push_back(action);
    }
    auto menu = UIMenu::menuWithChildren(std::move(actions));
    menu->setPreferredElementSize(UIMenuElementSize::large);
    return menu;
}

std::shared_ptr<UIButton> glassButton(std::string title) {
    auto configuration = UIButtonConfiguration::glassButtonConfiguration();
    configuration.setTitle(std::move(title));
    configuration.setIndicator(UIButtonConfigurationIndicator::none);
    return UIButton::buttonWithConfiguration(configuration);
}

class ZoomSurface final : public BackdropEffectView {
public:
    ZoomSurface() : BackdropEffectView(UIGlassEffect()), button(glassButton("Close")) {
        addSubview(button);
    }

    void layoutSubviews() override {
        BackdropEffectView::layoutSubviews();
        const auto size = button->sizeThatFits(bounds().size);
        button->setFrame({bounds().midX() - size.width * .5f, bounds().midY() - size.height * .5f,
                          size.width, size.height});
    }

    std::shared_ptr<UIButton> button;
};

class MenuReferenceView final : public UIView {
public:
    MenuReferenceView() : menu(glassButton("Glass menu")), zoom(glassButton("Glass zoom")) {
        // Match the native iOS 27 reference's resolved light backdrop so
        // both renderers refract the same color during the comparison.
        setBackgroundColor(UIColor(242, 242, 247));
        addSubview(menu);
        addSubview(zoom);
        menu->setMenu(referenceMenu(1));
        menu->setShowsMenuAsPrimaryAction(true);
    }

    void layoutSubviews() override {
        UIView::layoutSubviews();
        const auto menuSize = menu->sizeThatFits(bounds().size);
        const auto zoomSize = zoom->sizeThatFits(bounds().size);
        const auto width = std::max(menuSize.width, zoomSize.width);
        constexpr NXFloat spacing = 16;
        const auto left = bounds().midX() - width * .5f;
        const auto top = bounds().midY() - (menuSize.height + zoomSize.height + spacing) * .5f;
        menu->setFrame({left, top, width, menuSize.height});
        zoom->setFrame({left, top + menuSize.height + spacing, width, zoomSize.height});
    }

    std::shared_ptr<UIButton> menu, zoom;
};

class MenuReferenceController final : public UIViewController {
public:
    void loadView() override {
        setView(new_shared<MenuReferenceView>());
    }

    void viewDidLoad() override {
        UIViewController::viewDidLoad();
        setTitle("Menu comparison");
        constexpr std::array symbols{"ellipsis", "line.3.horizontal.decrease", "slider.horizontal.3"};
        std::vector<std::shared_ptr<UIBarButtonItem>> items;
        for (std::size_t i = 0; i < symbols.size(); ++i) {
            auto item = std::make_shared<UIBarButtonItem>(
                UIImage::systemImageNamed(symbols[i], 20), referenceMenu(i));
            item->setSharesBackground(std::getenv("NXKIT_MENU_SEPARATE") == nullptr);
            item->setIdentifier("menu" + std::to_string(i));
            items.push_back(item);
        }
        navigationItem()->setRightBarButtonItems(std::move(items));
        const auto reference = std::static_pointer_cast<MenuReferenceView>(view());
        reference->zoom->addAction(UIAction("Present zoom", [
            presenter = weak_from_base<MenuReferenceController>(),
            source = std::weak_ptr<UIButton>(reference->zoom)
        ] {
            const auto controller = presenter.lock();
            if (!controller) return;
            auto detail = new_shared<UIViewController>();
            auto surface = new_shared<ZoomSurface>();
            detail->setView(surface);
            detail->setModalPresentationStyle(UIModalPresentationStyle::overFullScreen);
            detail->setPreferredTransition(UIViewController::Transition::zoom(
                [source](const auto&) { return source.lock(); }));
            surface->button->addAction(UIAction("Close", [weak = std::weak_ptr<UIViewController>(detail)] {
                if (const auto presented = weak.lock()) presented->dismiss(true);
            }), UIControlEvent::primaryActionTriggered);
            controller->present(detail, true);
        }), UIControlEvent::primaryActionTriggered);
    }
};

class MenuParityView final : public UIView {
public:
    explicit MenuParityView(bool dark) : result(new_shared<UILabel>()) {
        setBackgroundColor(dark ? UIColor(0, 0, 0) : UIColor(242, 242, 247));
        result->setText("Action: none");
        result->setFontSize(17);
        result->setTextAlignment(NSTextAlignment::center);
        addSubview(result);
    }

    void addOutsidePanFixture() {
        fixtureScroll = new_shared<UIScrollView>();
        fixtureScroll->setContentSize({340, 900});
        addSubview(fixtureScroll);
        const std::array colors = {UIColor::systemBlue, UIColor::systemGreen, UIColor::systemOrange};
        for (int row = 0; row < 12; ++row) {
            auto stripe = new_shared<UIView>(NXRect{24, row * 74.f + 6, 310, 62});
            stripe->setBackgroundColor(colors[row % colors.size()]);
            stripe->setUserInteractionEnabled(false);
            fixtureScroll->addSubview(stripe);
        }
        auto underneath = new_shared<UIButton>();
        underneath->setText("Underlying");
        underneath->setFrame({32, 90, 112, 52});
        underneath->setBackgroundColor(UIColor::systemGroupedBackground);
        underneath->addAction(UIAction("Underlying", [weak = std::weak_ptr(result)] {
            if (const auto label = weak.lock()) label->setText("Action: Underlying");
        }), UIControlEvent::primaryActionTriggered);
        fixtureScroll->addSubview(underneath);
    }

    void layoutSubviews() override {
        UIView::layoutSubviews();
        result->setFrame({0, bounds().height() - safeAreaInsets().bottom - 41, bounds().width(), 21});
        if (fixtureScroll) {
            const auto top = bounds().midY();
            fixtureScroll->setFrame({0, top, bounds().width(), top - safeAreaInsets().bottom - 40});
        }
    }

    std::shared_ptr<UILabel> result;
private:
    std::shared_ptr<UIScrollView> fixtureScroll;
};

class MenuParityController final : public UIViewController {
public:
    MenuParityController(std::string name, bool dark) : name(std::move(name)), dark(dark) {}

    void loadView() override { setView(new_shared<MenuParityView>(dark)); }

    void viewDidLoad() override {
        UIViewController::viewDidLoad();
        setTitle("Menu comparison");
        if (name == "outside-pan") std::static_pointer_cast<MenuParityView>(view())->addOutsidePanFixture();
        if (name == "long-pull") view()->setBackgroundColor(UIColor(24, 24, 24));
        if (name == "glass-pull") {
            view()->setOverrideUserInterfaceStyle(dark ? UIUserInterfaceStyle::dark : UIUserInterfaceStyle::light);
            view()->setBackgroundColor(UIColor(24, 24, 24));
            UIGlassEffect effect;
            effect.setInteractive(true);
            for (const NXRect frame : {NXRect{146, 340, 110, 82}, NXRect{76, 500, 250, 220}}) {
                auto surface = new_shared<BackdropEffectView>(effect);
                surface->setFrame(frame);
                surface->layer()->setCornerRadius(25);
                surface->layer()->setCornerCurve(CALayerCornerCurve::continuous);
                view()->addSubview(surface);
            }
            auto configuration = UIButtonConfiguration::glassButtonConfiguration();
            configuration.setTitle("Glass menu");
            auto standalone = new_shared<UIButton>(configuration);
            standalone->setFrame({131, 185, 140, 44});
            standalone->setMenu(makeMenu());
            standalone->setShowsMenuAsPrimaryAction(true);
            view()->addSubview(standalone);
        }
        auto source = std::make_shared<UIBarButtonItem>(UIImage::systemImageNamed("ellipsis", 20), makeMenu());
        source->setIdentifier("parityMenu");
        navigationItem()->setRightBarButtonItems({source});
    }

private:
    std::shared_ptr<UIAction> item(std::string title, const char* symbol = nullptr) {
        auto action = std::make_shared<UIAction>(title, title, [weak = weak_from_base<MenuParityController>()](const UIAction& item) {
            if (const auto controller = weak.lock()) {
                std::static_pointer_cast<MenuParityView>(controller->view())->result->setText("Action: " + item.title());
            }
            std::printf("menu-reference action %s\n", item.title().c_str());
        });
        if (symbol) action->setImage(UIImage::systemImageNamed(symbol));
        action->setHighlightStateUpdateHandler([](UIMenuElement& element, bool highlighted) {
            std::printf("menu-reference highlight %s %d\n", element.title().c_str(), highlighted);
        });
        return action;
    }

    std::shared_ptr<UIMenu> makeMenu() {
        if (name == "long-pull") {
            UIMenu::Children actions;
            for (const auto* title : {"Copy", "Share", "Rename", "Duplicate", "Move", "Open", "Print", "Save"}) {
                auto action = item(title);
                action->setAttributes(UIMenuElementAttributes::keepsMenuPresented);
                actions.push_back(action);
            }
            return UIMenu::menuWithChildren(std::move(actions));
        }
        if (name == "text") {
            return UIMenu::menuWithChildren({item("Copy"), item("Share"), item("Rename"), item("Duplicate")});
        }
        if (name == "states") {
            auto selected = item("Selected", "star");
            selected->setState(UIMenuElementState::on);
            selected->setAttributes(UIMenuElementAttributes::keepsMenuPresented);
            auto mixed = item("Mixed");
            mixed->setState(UIMenuElementState::mixed);
            auto disabled = item("Disabled", "lock");
            disabled->setAttributes(UIMenuElementAttributes::disabled);
            auto hidden = item("Hidden", "eye.slash");
            hidden->setAttributes(UIMenuElementAttributes::hidden);
            auto remove = item("Delete", "trash");
            remove->setAttributes(UIMenuElementAttributes::destructive);
            return UIMenu::menuWithChildren({item("Copy", "doc.on.doc"), selected, mixed, disabled, hidden, remove});
        }
        if (name == "nested") {
            auto share = item("Share");
            share->setSubtitle("Send a link");
            auto newest = item("Newest first");
            newest->setState(UIMenuElementState::on);
            auto order = UIMenu::menuWithTitle("Sort by", UIImage::systemImageNamed("list.bullet"), {},
                                               UIMenuOptions::singleSelection, {newest, item("Oldest first")});
            auto tools = UIMenu::menuWithTitle("Tools", nullptr, {}, UIMenuOptions::displayInline,
                                               {item("Duplicate", "plus.square.on.square"), order});
            auto menu = UIMenu::menuWithTitle("Document", {share, tools, item("Move", "folder")});
            menu->setSubtitle("Menu subtitle");
            return menu;
        }
        if (name == "loading") {
            auto deferred = UIDeferredMenuElement::elementWithUncachedProvider([weak = weak_from_base<MenuParityController>()](auto completion) {
                DispatchQueue::main()->asyncAfter(3, [weak, completion = std::move(completion)] {
                    if (const auto controller = weak.lock()) completion({controller->item("Loaded action", "checkmark.circle")});
                    else completion({});
                });
            });
            return UIMenu::menuWithChildren({item("Copy", "doc.on.doc"), deferred, item("Move")});
        }
        if (name == "scroll") {
            UIMenu::Children actions;
            for (int i = 1; i <= 30; ++i) actions.push_back(item(std::string(i < 10 ? "Item 0" : "Item ") + std::to_string(i)));
            return UIMenu::menuWithChildren(std::move(actions));
        }
        auto menu = UIMenu::menuWithChildren({item("Copy", "doc.on.doc"), item("Share", "square.and.arrow.up"),
            item("Rename", "pencil"), item("Duplicate", "plus.square.on.square"), item("Move", "folder")});
        if (name == "small") menu->setPreferredElementSize(UIMenuElementSize::small);
        if (name == "medium") menu->setPreferredElementSize(UIMenuElementSize::medium);
        if (name == "icons") menu->setPreferredElementSize(UIMenuElementSize::large);
        return menu;
    }

    std::string name;
    bool dark;
};
}

std::shared_ptr<UIViewController> makeMenuComparisonController() {
    if (const auto testCase = std::getenv("NXKIT_MENU_CASE")) {
        const auto dark = std::getenv("NXKIT_MENU_DARK") != nullptr;
        auto navigation = new_shared<UINavigationController>(new_shared<MenuParityController>(testCase, dark));
        navigation->view()->setOverrideUserInterfaceStyle(dark ? UIUserInterfaceStyle::dark : UIUserInterfaceStyle::light);
        return navigation;
    }
    auto navigation = new_shared<UINavigationController>(new_shared<MenuReferenceController>());
    navigation->view()->setOverrideUserInterfaceStyle(UIUserInterfaceStyle::light);
    return navigation;
}
}
