#pragma once
#include <CADisplayLink.h>
#include <Timer.h>
#include <UIView.h>
#include <array>

namespace NXKit {
enum class UIActivityIndicatorViewStyle { medium, large };
/** Initial UIKit spinner: medium/large, semantic color and start/stop/hiding.
    Reduced-motion/accessibility announcements remain unimplemented. */
class UIActivityIndicatorView : public UIView {
public:
  static std::shared_ptr<UIView> init() {
    return new_shared<UIActivityIndicatorView>();
  }
  explicit UIActivityIndicatorView(UIActivityIndicatorViewStyle style =
                                       UIActivityIndicatorViewStyle::medium);
  UIActivityIndicatorViewStyle style() const { return _style; }
  void setStyle(UIActivityIndicatorViewStyle);
  bool applyXMLAttribute(const std::string &, const std::string &) override;
  void startAnimating();
  void stopAnimating();
  bool isAnimating() const { return bool(_displayLink); }
  bool hidesWhenStopped() const { return _hidesWhenStopped; }
  void setHidesWhenStopped(bool value) {
    _hidesWhenStopped = value;
    setHidden(value && !isAnimating());
  }
  void setColor(UIColor value) {
    _color = value;
    setNeedsLayout();
  }
  UIColor color() const { return _color; }
  NXSize sizeThatFits(NXSize) override;
  void layoutSubviews() override;

private:
  UIActivityIndicatorViewStyle _style;
  UIColor _color = UIColor::secondaryLabel;
  bool _hidesWhenStopped = true;
  std::array<std::shared_ptr<CALayer>, 12> _segments;
  std::unique_ptr<CADisplayLink> _displayLink;
  Timer _start;
};
} // namespace NXKit
