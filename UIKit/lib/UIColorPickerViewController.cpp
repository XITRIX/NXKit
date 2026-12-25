#include "ColorPicker.hpp"
#include "ColorPickerControls.hpp"
#include "WindowResize.hpp"
#include <DispatchQueue.h>
#include <SDL3/SDL_filesystem.h>
#include <UIBarButtonItem.h>
#include <UIButton.h>
#include <UIColorPickerViewController.h>
#include <UILabel.h>
#include <UILayoutGuide.h>
#include <UIStackView.h>
#include <UIMenu.h>
#include <UINavigationController.h>
#include <UINavigationItem.h>
#include <UIPresentationController.h>
#include <UIScrollView.h>
#include <UISegmentedControl.h>
#include <UISlider.h>
#include <UITextField.h>
#include <UIWindow.h>
#include <cstdio>
#include <fstream>

namespace NXKit {
namespace {
using namespace Internal::Picker;
enum Channel { red, green, blue, alpha, boost, hex };
constexpr unsigned rgbMask = 0xffffff;
constexpr size_t maximumSaved = 120;

std::shared_ptr<UIButton> icon(const std::string &name, std::function<void()> handler) {
  auto config = UIButtonConfiguration::glassButtonConfiguration();
  config.setBaseForegroundColor(UIColor::label);
  config.setContentInsets({0, 0, 0, 0});
  auto symbol = UIImage::systemImageNamed(name);
  config.setImage(symbol);
  config.setPreferredSymbolConfigurationForImage(
      UIImageSymbolConfiguration::configurationWithPointSize(17, UIImageSymbolWeight::medium));
  auto button = UIButton::buttonWithConfiguration(config, UIAction("", std::move(handler)));
  if (!symbol) {
    // A symbol provider is optional on non-Apple platforms.
    auto glyph = artwork([weak = std::weak_ptr(button), name](SkCanvas &c, NXSize size) {
      auto host = weak.lock();
      if (!host)
        return;
      auto pen =
          paint(UIColor::label.resolvedColorWithTraitCollection(host->traitCollection()).raw());
      pen.setStrokeCap(SkPaint::kRound_Cap);
      pen.setStrokeWidth(2);
      SkAutoCanvasRestore save(&c, true);
      c.translate(size.width / 2, size.height / 2);
      if (name == "xmark") {
        c.drawLine(-7, -7, 7, 7, pen);
        c.drawLine(-7, 7, 7, -7, pen);
      } else {
        c.rotate(45);
        c.drawCircle(0, -9, 4, pen);
        c.drawRect(SkRect::MakeLTRB(-4, -9, 4, -3), pen);
        c.drawLine(-6, -3, 6, -3, pen);
        pen.setStyle(SkPaint::kStroke_Style);
        c.drawPath(SkPathBuilder()
                       .moveTo(-2, -3)
                       .lineTo(-2, 8)
                       .lineTo(0, 12)
                       .lineTo(2, 8)
                       .lineTo(2, -3)
                       .detach(),
                   pen);
      }
    });
    glyph->setFrame({0, 0, 44, 44});
    button->addSubview(glyph);
  }
  return button;
}
std::shared_ptr<UILabel> label(std::string text, float size, UIColor color) {
  auto v = new_shared<UILabel>();
  v->setText(text);
  v->setFontSize(size);
  v->setFontWeight(UIFontWeightSemibold);
  v->setTextColor(color);
  return v;
}

struct PickerSection final : UIView {
  std::function<float(float)> height;
  NXSize sizeThatFits(NXSize size) override { return {size.width, height(size.width)}; }

  // Offset only across the current stack axis. The stack still measures
  // and places each section along its own axis on every rotation frame.
  NXPoint crossOffset{};
  void setFrame(NXRect target) override {
    target.origin = target.origin + crossOffset;
    UIView::setFrame(target);
  }
};

// Use a fixed hit target even while the centered text changes width.
struct Entry final : UIControl {
  std::shared_ptr<UITextField> field = new_shared<UITextField>();
  Entry() {
    setBackgroundColor(UIColor::systemBackground);
    layer()->setCornerRadius(18);
    field->setFont(UIFont::systemFontOfSize(17, UIFontWeightMedium));
    field->setReturnKeyType(UIReturnKeyType::done);
    field->setAutocorrectionType(UITextAutocorrectionType::no);
    field->setSpellCheckingType(UITextSpellCheckingType::no);
    field->setAutocapitalizationType(UITextAutocapitalizationType::allCharacters);
    addSubview(field);
    addAction(UIAction("",
                       [weak = std::weak_ptr(field)] {
                         if (auto f = weak.lock())
                           f->becomeFirstResponder();
                       }),
              UIControlEvent::touchUpInside);
  }
  void layoutSubviews() override {
    UIControl::layoutSubviews();
    float w = std::min(std::max(0.f, bounds().width() - 10),
                       std::max(8.f, field->sizeThatFits({1000, 36}).width + 2));
    field->setFrame({(bounds().width() - w) / 2, 0, w, bounds().height()});
  }
  void display(std::string text) {
    if (field->isEditing() || field->text() == text)
      return;
    field->setText(std::move(text));
    setNeedsLayout();
  }
};

std::string preferencePath() {
  char *path = SDL_GetPrefPath("NXKit", "ColorPicker");
  if (!path)
    return {};
  std::string file = std::string(path) + "palette-v1.txt";
  SDL_free(path);
  return file;
}
struct Palette {
  std::vector<UIColor> colors;
  std::string path = preferencePath();
  int mode = 0;
  bool p3 = false;
  Palette() {
    std::ifstream file(path);
    size_t count;
    int tab;
    bool space;
    if (file >> tab >> space >> count && tab >= 0 && tab <= 2 && count <= maximumSaved) {
      for (size_t i = 0; i < count; i++) {
        unsigned value;
        float exposure;
        if (!(file >> value >> exposure) || !std::isfinite(exposure) || exposure < 1)
          break;
        colors.push_back(UIColor::colorWithLinearExposure(UIColor(int(value)), exposure));
      }
      if (colors.size() == count) {
        mode = tab;
        p3 = space;
        return;
      }
    }
    colors.clear();
    for (unsigned rgb : {0x000000, 0x0161fd, 0x32c759, 0xffcc02, 0xff3a30})
      colors.emplace_back(int(0xff000000 | rgb));
  }
  void save() {
    if (path.empty())
      return;
    std::ofstream file(path);
    file << mode << " " << p3 << " " << colors.size() << '\n';
    for (auto &color : colors)
      file << color.standardDynamicRangeColor().raw() << " " << color.linearExposure() << '\n';
  }
};
} // namespace

struct UIColorPickerViewController::State : std::enable_shared_from_this<State> {
  std::weak_ptr<UIColorPickerViewController> owner;
  std::shared_ptr<UIViewController> content = new_shared<UIViewController>();
  std::shared_ptr<UINavigationController> navigation = new_shared<UINavigationController>(content);
  std::shared_ptr<UIBarButtonItem> close, dropper;
  std::shared_ptr<UIButton> space, add;
  std::shared_ptr<UIScrollView> body = new_shared<UIScrollView>();
  std::shared_ptr<UISegmentedControl> segments =
      new_shared<UISegmentedControl>(std::vector<std::string>{"Grid", "Spectrum", "Sliders"});
  std::shared_ptr<Surface> panel, lens;
  std::shared_ptr<UIView> sample, separator = new_shared<UIView>();
  struct Row {
    std::shared_ptr<UILabel> caption;
    std::shared_ptr<UISlider> track;
    std::shared_ptr<UIView> rail;
    sk_sp<SkImage> gradient;
    float position = 0;
  };
  std::array<Row, 5> rows;
  std::array<std::shared_ptr<Entry>, 6> entries;
  struct Swatch {
    std::shared_ptr<UIButton> button;
    std::shared_ptr<UIView> disk;
  };
  std::vector<Swatch> swatches;
  std::shared_ptr<UIStackView> stack = new_shared<UIStackView>();
  std::shared_ptr<PickerSection> editor = new_shared<PickerSection>();
  std::shared_ptr<PickerSection> accessories = new_shared<PickerSection>();
  std::optional<float> beforeKeyboard;
  std::optional<double> resizeStart;
  float horizontal = 0, sourceHorizontal = 0;
  std::vector<NXPoint> sourceSwatches;
  float editorSourceWidth = 0;
  UIColor sheetBackground = UIColor([](auto traits) {
    return traits && traits->userInterfaceStyle() == UIUserInterfaceStyle::dark
               ? UIColor(22, 22, 23)
               : UIColor(243, 244, 243);
  });
  Palette palette;
  sk_sp<SkImage> spectrumImage;
  std::optional<std::array<float, 2>> point;
  UIColor color, base;
  RGB channels{}, boostBase{};
  float limit = 1;
  bool alphaEnabled = true;

  void setup(const std::shared_ptr<UIColorPickerViewController> &p) {
    owner = p;
    auto weak = weak_from_this();
    auto root = p->view();
    stack->setAxis(UILayoutConstraintAxis::vertical);
    root->setBackgroundColor(sheetBackground);
    body->setAutomaticallyAdjustsScrollIndicatorInsets(false);
    editor->height = [weak](float width) {
      auto s = weak.lock();
      const float reserve = s && s->palette.mode == 2 ? 283.f : (s ? 283.f * s->horizontal : 0.f);
      return std::max(width * 10 / 12, reserve);
    };
    accessories->height = [weak](float width) {
      auto s = weak.lock();
      return s ? s->paletteLayout(width, s->horizontal).height : 0.f;
    };
    stack->addArrangedSubview(editor);
    stack->addArrangedSubview(accessories);
    body->addSubview(stack);
    content->setTitle("Colors");
    auto dismiss = UIAction("", [owner = owner] {
      if (auto p = owner.lock()) {
        p->view()->endEditing(true);
        p->dismiss(true);
        if (auto observer = p->delegate.lock())
          observer->colorPickerViewControllerDidFinish(p);
      }
    });
    close = std::make_shared<UIBarButtonItem>(UIBarButtonSystemItem::close, dismiss);
    auto sampleColor = [weak] {
      if (auto s = weak.lock())
        s->startSampling();
    };
    if (auto image = UIImage::systemImageNamed("eyedropper")) {
      dropper = std::make_shared<UIBarButtonItem>(image, UIBarButtonItemStyle::plain,
                                                  UIAction("", sampleColor));
    } else {
      auto fallback = icon("eyedropper", sampleColor);
      fallback->setFrame({0, 0, 44, 44});
      dropper = std::make_shared<UIBarButtonItem>(fallback);
      dropper->setHidesSharedBackground(true);
    }
    updateBarItems(*p);
    body->setContentInsetAdjustmentBehavior(UIScrollViewContentInsetAdjustmentBehavior::never);
    body->setDelaysContentTouches(false);
    body->setKeyboardDismissMode(UIScrollViewKeyboardDismissMode::onDrag);
    body->setClipsToBounds(true);
    content->view()->addSubview(body);
    content->setContentScrollView(body);
    p->addChild(navigation);
    root->addSubview(navigation->view());
    navigation->view()->setBackgroundColor(UIColor::clear);
    navigation->didMoveToParent(p);
    segments->setSelectedSegmentIndex(palette.mode);
    segments->addAction(UIAction("",
                                 [weak] {
                                   if (auto s = weak.lock()) {
                                     s->body->endEditing(true);
                                     s->palette.mode = s->segments->selectedSegmentIndex();
                                     s->palette.save();
                                     s->refresh();
                                     s->revealMode();
                                   }
                                 }),
                        UIControlEvent::valueChanged);
    body->addSubview(segments);
    panel = new_shared<Surface>(
        [weak](SkCanvas &c, NXSize size) {
          if (auto s = weak.lock()) {
            if (s->palette.mode == 0)
              drawGrid(c, size, s->base.raw() & rgbMask);
            else
              drawSpectrum(c, size, s->spectrumImage, s->point, s->color.raw());
          }
        },
        [weak](NXPoint pos, NXSize size, bool continuous) {
          if (auto s = weak.lock()) {
            s->body->endEditing(true);
            auto x = std::clamp(pos.x / size.width, 0.f, 1.f),
                 y = std::clamp(pos.y / size.height, 0.f, 1.f);
            auto rgb = s->palette.mode == 0 ? gridColor(x, y) : spectrum(x, y);
            s->changeRGB(rgb, continuous);
            if (s->palette.mode == 1)
              s->point = std::array<float, 2>{x, y};
          }
        });
    editor->addSubview(panel);
    const char *names[] = {"RED", "GREEN", "BLUE", "OPACITY", "HDR BOOST"};
    for (int i = 0; i <= hex; i++) {
      auto e = entries[i] = new_shared<Entry>();
      e->field->setKeyboardType(i == hex     ? UIKeyboardType::asciiCapable
                                : i == boost ? UIKeyboardType::numbersAndPunctuation
                                             : UIKeyboardType::numberPad);
      e->field->addAction(UIAction("",
                                   [weak, i] {
                                     if (auto s = weak.lock()) {
                                       if (auto picker = s->owner.lock())
                                         picker->view()->setNeedsLayout();
                                       auto f = s->entries[i]->field;
                                       if (i == alpha || i == boost)
                                         f->setText(std::to_string(s->value(i)));
                                       // Let the text gesture finish placing the insertion point
                                       // first.
                                       DispatchQueue::main()->async([weakField = std::weak_ptr(f)] {
                                         if (auto field = weakField.lock();
                                             field && field->isEditing())
                                           field->selectAll();
                                       });
                                       s->entries[i]->setNeedsLayout();
                                     }
                                   }),
                          UIControlEvent::editingDidBegin);
      e->field->addAction(UIAction("",
                                   [weak, i] {
                                     if (auto s = weak.lock()) {
                                       s->entries[i]->setNeedsLayout();
                                       s->input(i, true);
                                     }
                                   }),
                          UIControlEvent::editingChanged);
      e->field->addAction(UIAction("",
                                   [weak, i] {
                                     if (auto s = weak.lock()) {
                                       s->input(i, false);
                                       if (auto picker = s->owner.lock())
                                         picker->view()->setNeedsLayout();
                                     }
                                   }),
                          UIControlEvent::editingDidEnd);
      auto section = i == alpha || i == boost ? accessories : editor;
      section->addSubview(e);
      if (i == hex)
        break;
      auto &r = rows[i];
      r.caption = label(names[i], 13, UIColor::secondaryLabel);
      r.track = new_shared<UISlider>();
      r.rail = artwork([weak, i](SkCanvas &c, NXSize size) {
        if (auto s = weak.lock()) {
          const auto &row = s->rows[i];
          if (row.gradient)
            drawTrack(c, size, row.gradient, i == alpha);
        }
      });
      r.track->setColorTrack(r.rail);
      r.track->addAction(UIAction("",
                                  [weak] {
                                    if (auto s = weak.lock())
                                      s->body->endEditing(true);
                                  }),
                         UIControlEvent::touchDown);
      r.track->addAction(UIAction("",
                                  [weak, i] {
                                    if (auto s = weak.lock()) {
                                      const auto &slider = s->rows[i].track;
                                      s->move(i, slider->value(), slider->isTracking());
                                    }
                                  }),
                         UIControlEvent::valueChanged | UIControlEvent::touchCancel);
      section->addSubview(r.caption);
      section->addSubview(r.track);
    }
    space = UIButton::buttonWithConfiguration(UIButtonConfiguration::plainButtonConfiguration());
    editor->addSubview(space);
    configureSpace();
    separator->setBackgroundColor(UIColor::separator);
    accessories->addSubview(separator);
    sample = artwork([weak](SkCanvas &c, NXSize size) {
      if (auto s = weak.lock())
        preview(c, size, s->color.raw(), 18);
    });
    accessories->addSubview(sample);
    auto plus = UIButtonConfiguration::plainButtonConfiguration();
    if (auto glyph = UIImage::systemImageNamed("plus"))
      plus.setImage(glyph);
    else
      plus.setTitle("+");
    plus.setBaseForegroundColor(UIColor(78, 78, 80));
    plus.setContentInsets({0, 0, 0, 0});
    plus.setPreferredSymbolConfigurationForImage(
        UIImageSymbolConfiguration::configurationWithPointSize(15, UIImageSymbolWeight::bold));
    add = UIButton::buttonWithConfiguration(plus, UIAction("", [weak] {
                                              if (auto s = weak.lock();
                                                  s && s->palette.colors.size() < maximumSaved) {
                                                s->body->endEditing(true);
                                                s->palette.colors.push_back(s->color);
                                                s->palette.save();
                                                s->rebuildSwatches();
                                              }
                                            }));
    add->setBackgroundColor(UIColor(217, 217, 217));
    accessories->addSubview(add);
    rebuildSwatches();
    refresh();
  }

  void updateBarItems(UIColorPickerViewController &picker) {
    const auto presentation = picker.activePresentationController();
    const bool popover = presentation &&
                         presentation->presentationStyle() == UIModalPresentationStyle::popover;
    const auto item = content->navigationItem();
    const auto left = popover ? nullptr : close;
    const auto right = picker.supportsEyedropper() ? dropper : nullptr;
    if (item->leftBarButtonItem() != left)
      item->setLeftBarButtonItem(left);
    if (item->rightBarButtonItem() != right)
      item->setRightBarButtonItem(right);
  }

  void revealMode() {
    // Animate the changed area only. Opacity, preview and saved colors stay put.
    auto fade = [](const std::shared_ptr<UIView> &v) {
      if (v->isHidden())
        return;
      UIView::performWithoutAnimation([v] { v->setAlpha(0); });
      UIView::animate(.18, [v] { v->setAlpha(1); });
    };
    fade(panel);
    for (int i = red; i <= blue; ++i) {
      fade(rows[i].caption);
      fade(rows[i].track);
      fade(entries[i]);
    }
    fade(space);
    fade(entries[hex]);
  }

  void configureSpace() {
    auto config = UIButtonConfiguration::plainButtonConfiguration();
    config.setIndicator(UIButtonConfigurationIndicator::none);
    config.setTitle(palette.p3 ? "Display P3 Hex Color #" : "sRGB Hex Color #");
    config.setContentInsets({0, 0, 0, 0});
    space->setConfiguration(config);
    space->setShowsMenuAsPrimaryAction(true);
    UIMenu::Children actions;
    for (bool p3 : {false, true}) {
      auto action =
          std::make_shared<UIAction>(p3 ? "Display P3" : "sRGB", [weak = weak_from_this(), p3] {
            if (auto s = weak.lock()) {
              s->body->endEditing(true);
              s->palette.p3 = p3;
              s->palette.save();
              s->configureSpace();
              s->refresh();
            }
          });
      action->setState(p3 == palette.p3 ? UIMenuElementState::on : UIMenuElementState::off);
      actions.push_back(action);
    }
    space->setMenu(std::make_shared<UIMenu>("Color Space", actions));
  }

  void rebuildSwatches() {
    for (auto &v : swatches)
      v.button->removeFromSuperview();
    swatches.clear();
    auto weak = weak_from_this();
    for (size_t i = 0; i < palette.colors.size(); ++i) {
      auto saved = palette.colors[i];
      auto config = UIButtonConfiguration::plainButtonConfiguration();
      config.setIndicator(UIButtonConfigurationIndicator::none);
      auto button = UIButton::buttonWithConfiguration(config, UIAction("", [weak, saved] {
                                                        if (auto s = weak.lock())
                                                          if (auto p = s->owner.lock()) {
                                                            s->body->endEditing(true);
                                                            p->select(saved, false);
                                                          }
                                                      }));
      auto disk = artwork([weak, saved](SkCanvas &c, NXSize size) {
        preview(c, size, saved.raw(), size.width / 2);
        if (auto s = weak.lock(); s && s->color == saved)
          outline(
              c, SkRect::MakeWH(size.width, size.height).makeInset(3, 3), size.width / 2 - 3, 2);
      });
      button->addSubview(disk);
      auto remove = std::make_shared<UIAction>("Delete", [weak, i] {
        if (auto s = weak.lock(); s && i < s->palette.colors.size()) {
          s->palette.colors.erase(s->palette.colors.begin() + i);
          s->palette.save();
          s->rebuildSwatches();
        }
      });
      remove->setAttributes(UIMenuElementAttributes::destructive);
      button->setMenu(UIMenu::menuWithChildren({remove}));
      swatches.push_back({button, disk});
      accessories->addSubview(button);
    }
    add->setHidden(palette.colors.size() >= maximumSaved);
    if (auto p = owner.lock())
      p->view()->setNeedsLayout();
  }

  void changeRGB(unsigned rgb, bool continuous, float exposure = 1) {
    if (auto p = owner.lock()) {
      auto c = UIColor(int((base.raw() & ~rgbMask) | rgb));
      p->select(UIColor::colorWithLinearExposure(c, exposure), continuous);
    }
  }
  void move(int i, float t, bool continuous) {
    if (i == alpha) {
      if (auto p = owner.lock())
        p->select(UIColor::colorWithLinearExposure(UIColor(base.r(), base.g(), base.b(), byte(t)),
                                                   color.linearExposure()),
                  continuous);
    } else if (i == boost) {
      auto rgb = boostBase;
      for (auto &channel : rgb)
        channel = int(std::round(channel * std::min(t * 2, 1.f)));
      changeRGB(packed(rgb), continuous, 1 + std::max(0.f, t * 2 - 1) * (limit - 1));
    } else {
      auto rgb = channels;
      rgb[i] = byte(t);
      changeRGB(packed(palette.p3 ? convert(rgb, false) : rgb), continuous, color.linearExposure());
    }
  }
  int value(int i) const {
    if (i == alpha)
      return int(std::round(base.a() * 100.f / 255));
    if (i == boost)
      return int(std::round(rows[boost].position * 200 - 100));
    return channels[i];
  }
  void input(int i, bool continuous) {
    const auto text = entries[i]->field->text();
    if (i == hex) {
      if (auto rgb = parseHex(text); rgb && (!continuous || text.size() >= 6)) {
        changeRGB(palette.p3 ? packed(convert(components(*rgb), false)) : *rgb,
                  continuous,
                  color.linearExposure());
        return;
      }
    } else {
      int n = 0;
      auto result = std::from_chars(text.data(), text.data() + text.size(), n);
      if (result.ec == std::errc{} && result.ptr == text.data() + text.size()) {
        float t = i == boost ? (n + 100.f) / 200 : n / (i == alpha ? 100.f : 255.f);
        move(i, std::clamp(t, 0.f, 1.f), continuous);
        return;
      }
    }
    if (!continuous)
      if (auto p = owner.lock())
        p->select(color, false);
  }
  void refresh(bool layout = true) {
    auto p = owner.lock();
    if (!p)
      return;
    limit = p->maximumLinearExposure();
    alphaEnabled = p->supportsAlpha();
    color = p->selectedColor().resolvedColorWithTraitCollection(p->traitCollection());
    base = color.standardDynamicRangeColor();
    auto rgb = components(base.raw());
    channels = palette.p3 ? convert(rgb, true) : rgb;
    int peak = *std::max_element(rgb.begin(), rgb.end());
    if (peak) {
      boostBase = rgb;
      for (auto &c : boostBase)
        c = int(std::round(c * 255.f / peak));
    } else if (boostBase == RGB{})
      boostBase = {255, 255, 255};
    point = spectrumPoint(base.raw() & rgbMask);
    bool sliders = palette.mode == 2;
    updateBarItems(*p);

    panel->setHidden(sliders);
    panel->invalidate();
    sample->layer()->setNeedsDisplay();
    for (auto &swatch : swatches)
      swatch.disk->layer()->setNeedsDisplay();
    for (int i = 0; i < hex; ++i) {
      auto &row = rows[i];
      auto hidden = i == alpha ? !alphaEnabled : i == boost ? limit <= 1 : !sliders;
      row.track->setHidden(hidden);
      row.caption->setHidden(hidden);
      entries[i]->setHidden(hidden);
      if (hidden)
        continue;
      row.position = i == alpha   ? base.a() / 255.f
                     : i == boost ? (color.linearExposure() > 1
                                         ? .5f + .5f * (color.linearExposure() - 1) / (limit - 1)
                                         : peak / 510.f)
                                  : channels[i] / 255.f;
      row.gradient = gradient([&](unsigned x) {
        if (i == alpha)
          return (base.raw() & rgbMask) | (x << 24);
        auto c = channels;
        if (i == boost) {
          c = boostBase;
          for (auto &v : c)
            v = int(std::round(v * std::min(1.f, x / 127.5f)));
          return UIColor::colorWithLinearExposure(UIColor(int(0xff000000 | packed(c))),
                                                  1 + std::max(0.f, x / 127.5f - 1) * (limit - 1))
              .raw();
        }
        c[i] = x;
        return 0xff000000 | packed(palette.p3 ? convert(c, false) : c);
      });
      // Do not feed quantized channel values back into the slider while
      // tracking. This would interrupt the velocity-driven release phase.
      if (!row.track->isTracking())
        row.track->setValue(row.position);
      row.rail->layer()->setNeedsDisplay();
      entries[i]->display(std::to_string(value(i)) + (i >= alpha ? " %" : ""));
    }
    char text[7];
    std::snprintf(text, sizeof(text), "%06X", packed(channels));
    entries[hex]->display(text);
    entries[hex]->setHidden(!sliders);
    space->setHidden(!sliders);
    if (layout)
      p->view()->setNeedsLayout();
  }

  struct PaletteLayout {
    float preview, diameter, step, top, height;
    int columns;
  };

  PaletteLayout paletteLayout(float width, float fraction) const {
    const float preview = std::min(std::lerp(78.f, 72.f, fraction), width * .29f);
    const float diameter = std::lerp(30.f, 28.f, fraction);
    const float step = std::lerp(48.f, 44.f, fraction);
    const int columns = std::max(1, int((width - preview) / step));
    float top = 24;
    if (limit > 1)
      top += 82;
    if (alphaEnabled)
      top += std::lerp(78.f, 80.f, fraction);
    const int last = std::max(0, int(swatches.size()) - int(add->isHidden()));
    return {preview, diameter, step, top, top + std::max(preview, diameter + step * (last / columns)),
            columns};
  }

  static NXPoint swatchPosition(size_t i, const PaletteLayout &m, float width) {
    const float group = (m.columns - 1) * m.step + m.diameter;
    const float start = m.preview + 16 + std::max(0.f, width - m.preview - 16 - group) / 2;
    return {start + m.step * (i % m.columns), m.top + m.step * (i / m.columns)};
  }

  void layout(const std::shared_ptr<UIView> &root) {
    if (auto p = owner.lock())
      updateBarItems(*p);
    const auto safe = root->safeAreaInsets();
    const auto bounds = root->bounds();
    const float width = std::max(0.f, bounds.width() - safe.left - safe.right);
    // Keep room for twelve usable color cells in each editor row. Keyboard
    // occlusion changes the viewport, never the orientation of the stack.
    constexpr float minimumWidth = 2 * (20 + 12 * 22) + 18;
    const auto resize = Internal::WindowResize::current();
    const auto window = root->window();
    float targetColumn = 0, targetHorizontal = 0;
    if (resize && window && bounds.width() == window->bounds().width() &&
        editor->bounds().width() > 0) {
      if (resizeStart != resize->start) {
        resizeStart = resize->start;
        sourceHorizontal = horizontal;
        editorSourceWidth = editor->bounds().width();
        sourceSwatches.clear();
        for (const auto &swatch : swatches)
          sourceSwatches.push_back(swatch.button->frame().origin);
        sourceSwatches.push_back(add->frame().origin);
      }
      const auto target = resize->destination;
      const float available = target.width - resize->horizontalInsets;
      const bool landscape = target.width > target.height && available >= minimumWidth;
      targetHorizontal = float(landscape);
      targetColumn = landscape ? (available - 2 * 20 - 18) / 2 : available - 2 * 16;
      horizontal = std::lerp(sourceHorizontal, targetHorizontal, resize->progress);
    } else {
      resizeStart.reset();
      sourceSwatches.clear();
      horizontal = bounds.width() > bounds.height() && width >= minimumWidth ? 1 : 0;
    }
    const bool wide = horizontal >= .5f;
    auto metric = [this](float portrait, float landscape) {
      return std::lerp(portrait, landscape, horizontal);
    };
    const float margin = std::min(metric(16, 20), width / 10);
    // The portrait sheet reserves space above the controls. The landscape
    // navigation bar already accounts for the window corners.
    navigation->setAdditionalSafeAreaInsets({metric(20, 0), 0, 0, 0});
    navigation->view()->setFrame(bounds);
    navigation->view()->layoutIfNeeded();
    body->setFrame({safe.left, 0, width, bounds.height()});
    const float contentWidth = width - 2 * margin;
    segments->setFrame({margin, 0, contentWidth, 32});
    const auto axis = wide ? UILayoutConstraintAxis::horizontal : UILayoutConstraintAxis::vertical;
    stack->setAxis(axis);
    auto surface = [&](const UIColor &portrait, const UIColor &landscape) {
      if (horizontal == 0 || horizontal == 1)
        return wide ? landscape : portrait;
      const auto traits = root->traitCollection();
      return portrait.resolvedColorWithTraitCollection(traits).interpolationTo(
          landscape.resolvedColorWithTraitCollection(traits), horizontal);
    };
    root->setBackgroundColor(surface(sheetBackground, UIColor::systemBackground));
    const auto fieldColor = surface(UIColor::systemBackground, UIColor::secondarySystemBackground);
    for (const auto &entry : entries)
      entry->setBackgroundColor(fieldColor);
    stack->setDistribution(wide ? UIStackViewDistribution::fillEqually : UIStackViewDistribution::fill);
    const float gap = metric(20, 18);
    stack->setSpacing(gap);

    // Slide the palette around the editor's lower trailing corner. Both
    // stack axes produce the same two section origins at the crossover.
    // Reversing the rotation retraces this path without overlapping controls.
    const float across = std::min(1.f, 2 * horizontal);
    const float below = std::min(1.f, 2 * (1 - horizontal));
    const float column = std::max(0.f, (contentWidth - gap * across) / (1 + across));
    const float stackWidth = wide ? contentWidth : column;
    accessories->crossOffset = wide ? NXPoint{0, below * (editor->height(column) + gap)}
                                    : NXPoint{contentWidth - column, 0};
    auto size = stack->sizeThatFits({stackWidth, body->bounds().height()});
    stack->setFrame({margin, 51, stackWidth, size.height});
    stack->setNeedsLayout();
    stack->layoutIfNeeded();

    const float w = editor->bounds().width();
    panel->setFrame({0, 0, w, w * 10 / 12});
    auto place = [&](int i, float y) {
      auto &row = rows[i];
      const float field = std::min(metric(76, 70), w * .32f);
      const float captionHeight = metric(16, 56.f / 3);
      const float fieldTop = y + captionHeight + metric(i <= blue ? 8 : 6, 5);
      row.caption->setFrame({0, y, w, captionHeight});
      row.track->setFrame({0, fieldTop + 1, std::max(0.f, w - field - 16), 34});
      entries[i]->setFrame({w - field, fieldTop, field, 36});
    };
    for (int i = 0; i < 3; i++)
      place(i, metric(78, 233.f / 3) * i);
    const float hexWidth = std::min(100.f, w * .36f);
    const float labelWidth =
        std::min(space->sizeThatFits({w, 36}).width, std::max(0.f, w - hexWidth - 16));
    space->setFrame({w - hexWidth - 16 - labelWidth, 247, labelWidth, 36});
    entries[hex]->setFrame({w - hexWidth, 247, hexWidth, 36});
    if (limit > 1)
      place(boost, 0);
    if (alphaEnabled)
      place(alpha, limit > 1 ? 82 : 0);

    const auto m = paletteLayout(w, horizontal);
    const auto destination = paletteLayout(targetColumn, targetHorizontal);
    const auto traits = root->traitCollection();
    const float line = traits ? 1 / std::max(1.f, traits->displayScale()) : 1;
    separator->setFrame({0, m.top - 23, w, line});
    sample->setFrame({0, m.top, m.preview, m.preview});
    for (size_t i = 0; i <= swatches.size(); i++) {
      auto button = i == swatches.size() ? add : swatches[i].button;
      auto position = swatchPosition(i, m, w);
      if (resize && i < sourceSwatches.size() && targetColumn > 0) {
        // Keep each swatch on a continuous path even when a temporary
        // narrow column would have wrapped it through several rows.
        const auto from = sourceSwatches[i];
        const auto to = swatchPosition(i, destination, targetColumn);
        position = from + (to - from) * resize->progress;
        const float span = std::lerp(editorSourceWidth, targetColumn, resize->progress);
        const float left = m.preview + 16;
        position.x = left + (position.x - left) * std::max(0.f, w - left) / std::max(1.f, span - left);
      }
      button->setFrame({position, {m.diameter, m.diameter}});
      if (i < swatches.size())
        swatches[i].disk->setFrame(button->bounds());
    }
    add->layer()->setCornerRadius(m.diameter / 2);
    const float bottom = std::max(editor->height(w), accessories->frame().minY() + m.height);
    body->setContentSize({width, stack->frame().minY() + bottom + 20});
    adjustForKeyboard(root);
    if (lens && lens->window() && lens->bounds().size != lens->window()->bounds().size)
      stopSampling();
  }

  void adjustForKeyboard(const std::shared_ptr<UIView> &root) {
    const float safeBottom = root->safeAreaInsets().bottom;
    const float bottom = root->keyboardLayoutGuide()->layoutFrame().height();
    // Express scroll positions relative to the resting top inset so that
    // changing bar heights never get mistaken for a user scroll.
    const float barBottom = content->view()->safeAreaInsets().top;
    const float height = std::max(0.f, body->bounds().height() - barBottom);
    const float visible = std::max(0.f, height - bottom);
    const float maxOffset = std::max(0.f, body->contentSize().height - visible);
    float offset = body->contentOffset().y + body->contentInset().top;
    const auto focused = std::find_if(entries.begin(), entries.end(), [](const auto &entry) {
      return !entry->isHidden() && entry->field->isEditing();
    });
    const bool editing = focused != entries.end();
    // Rotation can temporarily retract the keyboard while the same field
    // remains first responder. Keep its original offset across that handoff.
    if (!beforeKeyboard && (editing || bottom > safeBottom))
      beforeKeyboard = offset;
    if (beforeKeyboard && (editing || bottom <= safeBottom)) {
      const float restingLimit = std::max(0.f, body->contentSize().height - height + safeBottom);
      offset = std::clamp(*beforeKeyboard, 0.f, restingLimit);
      if (!editing && bottom <= safeBottom)
        beforeKeyboard.reset();
    }
    body->setContentInset({barBottom, 0, bottom, 0});
    body->setVerticalScrollIndicatorInsets(body->contentInset());
    body->setScrollEnabled(maxOffset > 0);
    if (body->isDragging() || body->isDecelerating())
      return;
    if (editing) {
      const auto &entry = *focused;
      const auto top = entry->convertToView({}, body).y;
      offset = std::min(top, std::max(offset, top + entry->bounds().height() - visible));
    }
    offset = std::clamp(offset, 0.f, maxOffset) - barBottom;
    if (offset != body->contentOffset().y)
      body->setContentOffset({0, offset}, false);
  }
  void stopSampling() {
    if (auto overlay = std::exchange(lens, nullptr))
      overlay->removeFromSuperview();
  }
  void startSampling() {
    auto p = owner.lock();
    if (!p || lens || !p->supportsEyedropper())
      return;
    auto window = p->view()->window();
    auto presenter = p->presentingViewController();
    if (!presenter || !window)
      return;
    p->view()->endEditing(true);
    auto image = std::make_shared<SampleImage>();
    if (!image->capture(presenter->view(), std::max(1.f, p->traitCollection()->displayScale())))
      return;
    auto bounds = window->bounds();
    image->sample({bounds.midX(), bounds.midY()}, bounds.size);
    auto weak = weak_from_this();
    lens = new_shared<Surface>([image](SkCanvas &c, NXSize size) { image->draw(c, size); },
                               [weak, image](NXPoint pos, NXSize size, bool continuous) {
                                 if (auto s = weak.lock(); s && s->lens) {
                                   auto rgb = image->sample(pos, size);
                                   if (continuous)
                                     s->lens->invalidate();
                                   else {
                                     s->stopSampling();
                                     if (auto p = s->owner.lock())
                                       p->select(UIColor(int(rgb | 0xff000000)), false);
                                   }
                                 }
                               });
    auto cancel = [weak] {
      if (auto s = weak.lock())
        s->stopSampling();
    };
    lens->onCancel = cancel;
    auto x = icon("xmark", cancel);
    x->setFrame({20, window->safeAreaInsets().top + 20, 44, 44});
    lens->setFrame(bounds);
    lens->addSubview(x);
    window->addSubview(lens);
  }
};

void UIColorPickerViewController::refresh() {
  if (_state)
    _state->refresh();
}
void UIColorPickerViewController::setSelectedColor(UIColor color) {
  _color = color.linearExposure() > _maximumLinearExposure
               ? UIColor::colorWithLinearExposure(color, _maximumLinearExposure)
               : color;
  if (_state)
    _state->refresh(false);
}
void UIColorPickerViewController::setSupportsAlpha(bool value) {
  _supportsAlpha = value;
  refresh();
}
void UIColorPickerViewController::setSupportsEyedropper(bool value) {
  _supportsEyedropper = value;
  if (!value && _state)
    _state->stopSampling();
  refresh();
}
void UIColorPickerViewController::setMaximumLinearExposure(NXFloat value) {
  _maximumLinearExposure = std::isfinite(value) ? std::max(1.f, value) : 1;
  setSelectedColor(_color);
  if (viewIsLoaded())
    view()->setNeedsLayout();
}
void UIColorPickerViewController::select(UIColor color, bool continuous) {
  if (!_supportsAlpha)
    color = color.withAlphaComponent(1).resolvedColorWithTraitCollection(traitCollection());
  if (continuous && _color == color)
    return;
  setSelectedColor(color);
  if (auto observer = delegate.lock())
    observer->colorPickerViewControllerDidSelectColor(
        shared_from_base<UIColorPickerViewController>(), _color, continuous);
}
void UIColorPickerViewController::viewDidLoad() {
  UIViewController::viewDidLoad();
  _state = std::make_shared<State>();
  _state->setup(shared_from_base<UIColorPickerViewController>());
}
void UIColorPickerViewController::viewDidLayoutSubviews() {
  UIViewController::viewDidLayoutSubviews();
  if (_state && _state->panel)
    _state->layout(view());
}
void UIColorPickerViewController::viewWillDisappear(bool animated) {
  UIViewController::viewWillDisappear(animated);
  if (_state) {
    _state->stopSampling();
    view()->endEditing(true);
  }
}
void UIColorPickerViewController::traitCollectionDidChange(
    std::shared_ptr<UITraitCollection> previous) {
  UIViewController::traitCollectionDidChange(previous);
  refresh();
}
} // namespace NXKit
